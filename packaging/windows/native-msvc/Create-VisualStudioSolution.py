#!/usr/bin/env python3
"""Expose the existing native CMake/MSBuild graph as a repository-root .sln.

Export only the production dependency closure as Release x64.
The original CMake solution and regression targets remain available separately.
Do not copy .vcxproj files or invent project GUIDs/link settings.
"""
import argparse
import os
from pathlib import Path
import uuid
import xml.etree.ElementTree as ET

CPP = "{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}"
FOLDER = "{66A26720-8FB5-11D2-AA7E-00C04F688DDE}"
FOLDER_NAMESPACE = uuid.UUID("01ab8c76-80e4-4bd0-9f21-5a6cbfa91f1e")
CONFIG = "Release|x64"
NS = {"m": "http://schemas.microsoft.com/developer/msbuild/2003"}


def guid(value):
    return "{" + str(uuid.UUID(value.strip())).upper() + "}"


def local_path(base, value):
    if not value or '$(' in value or '%(' in value:
        raise ValueError(f"Unsupported generated project path: {value!r}")
    return (base / value.replace('\\', '/')).resolve()


def presentation(path, build):
    """Presentation only: never rename CMake targets, files or project GUIDs."""
    name = path.stem
    relative = path.relative_to(build).parts
    if name == 'nephalem-launcher':
        return 'Application', 'Launcher'
    if name == 'nephalem-runtime':
        return 'Application', 'NephalemRuntime'
    if name == 'nephalemgpu':
        return 'Engine', 'NephalemGPU'
    if name in {'ALL_BUILD', 'INSTALL', 'RUN_TESTS', 'ZERO_CHECK',
                'nephalem-native-stage', 'nephalem-native-renderer', 'host_shaders',
                'shader_sources_hash', 'nephalem-renderer-font', 'nephalem-prepare-fsr-native'}:
        return 'Build Utilities', {'nephalem-native-stage': 'Publish Runtime',
                                   'nephalem-native-renderer': 'Renderer Aggregate'}.get(name, name)
    if name.startswith('nephalem-native-'):
        return 'Engine', 'Native ' + name.removeprefix('nephalem-native-').replace('-', ' ').title()
    if name.startswith('ffx_') or name in {'miniz', 'sirit'} or 'third_party' in relative:
        return 'Dependencies', name
    if name.startswith('msvc-') or name.endswith('-test'):
        return 'Development Tests', name
    # Unknown production dependencies remain visible; never filter by name.
    return 'Other Projects', name


def export_solution(root, build):
    root, build = root.resolve(), build.resolve()
    if not build.is_relative_to(root):
        raise ValueError("Build directory must be inside repository")
    # Use only the top-level solution that actually contains the production project.
    matches = []
    for slnx in build.glob('*.slnx'):
        xml = ET.parse(slnx).getroot()
        projects = list(xml.iter('Project'))
        if any(local_path(build, p.get('Path')).name.lower() == 'nephalem-runtime.vcxproj' for p in projects):
            matches.append((slnx, projects))
    if len(matches) != 1:
        raise ValueError('Expected exactly one top-level VS2026 .slnx containing nephalem-runtime')
    _, entries = matches[0]
    projects = {}
    for entry in entries:
        path = local_path(build, entry.get('Path'))
        if path.suffix.lower() != '.vcxproj' or not path.is_relative_to(build) or not path.is_file():
            raise ValueError(f'Unsupported or missing native project: {path}')
        if path in projects:
            raise ValueError(f'Duplicate project: {path}')
        xml = ET.parse(path).getroot()
        project_guid = guid(xml.findtext('.//m:ProjectGuid', namespaces=NS))
        if entry.get('Id') and guid(entry.get('Id')) != project_guid:
            raise ValueError(f'GUID mismatch: {path}')
        if not any(c.get('Include') == CONFIG for c in xml.findall('.//m:ProjectConfiguration', NS)):
            raise ValueError(f'No {CONFIG} configuration in {path}')
        dependencies = {local_path(build, d.get('Project')) for d in entry.findall('BuildDependency')}
        dependencies.update(local_path(path.parent, d.get('Include')) for d in xml.findall('.//m:ItemGroup/m:ProjectReference[@Include]', NS))
        projects[path] = (project_guid, dependencies)
    if len({v[0] for v in projects.values()}) != len(projects):
        raise ValueError('Duplicate project GUID')
    for path, (_, deps) in projects.items():
        if deps - projects.keys():
            raise ValueError(f'Unresolved project references in {path}: {deps - projects.keys()}')
    probe = build / 'nephalem-runtime.vcxproj'
    stage = build / 'nephalem-native-stage.vcxproj'
    launcher = build / 'nephalem-launcher.vcxproj'
    if not {probe, stage, launcher} <= projects.keys():
        raise ValueError('Production executable, launcher or runtime staging project missing')
    # Include the complete transitive production dependency graph. Do not
    # filter by project name, directory, or guessed test/utility classification.
    def closure(roots):
        enabled = set()
        pending = list(roots)
        while pending:
            path = pending.pop()
            if path not in enabled:
                enabled.add(path)
                pending.extend(projects[path][1])
        return enabled

    if probe not in closure([launcher]):
        raise ValueError('Launcher does not depend on the current runtime; regenerate native projects')
    if not {probe, launcher} <= closure([stage]):
        raise ValueError('Runtime staging is missing production dependencies')
    enabled = closure([stage, probe, launcher])
    if not any(p.name.lower() == 'nephalemgpu.vcxproj' for p in enabled):
        raise ValueError('Production renderer missing from default build graph')
    ordered = [launcher, probe] + sorted(enabled - {launcher, probe}, key=lambda p: str(p).lower())
    lines = ['Microsoft Visual Studio Solution File, Format Version 12.00',
             '# Visual Studio Version 18', 'VisualStudioVersion = 18.0.0.0',
             'MinimumVisualStudioVersion = 10.0.40219.1']
    labels = {path: presentation(path, build) for path in ordered}
    folders = {name: guid(str(uuid.uuid5(FOLDER_NAMESPACE, name)))
               for name in sorted({group for group, _ in labels.values()})}
    if set(folders.values()) & {value[0] for value in projects.values()}:
        raise ValueError('Solution folder GUID collides with project GUID')
    for name, ident in folders.items():
        lines += [f'Project("{FOLDER}") = "{name}", "{name}", "{ident}"', 'EndProject']
    for path in ordered:
        ident, deps = projects[path]
        relative = os.path.relpath(path, root).replace('/', '\\')
        lines.append(f'Project("{CPP}") = "{labels[path][1]}", "{relative}", "{ident}"')
        if deps:
            lines.append('\tProjectSection(ProjectDependencies) = postProject')
            for dep in sorted(deps, key=str):
                d = projects[dep][0]
                lines.append(f'\t\t{d} = {d}')
            lines.append('\tEndProjectSection')
        lines.append('EndProject')
    lines += ['Global', '\tGlobalSection(SolutionConfigurationPlatforms) = preSolution',
              f'\t\t{CONFIG} = {CONFIG}', '\tEndGlobalSection',
              '\tGlobalSection(ProjectConfigurationPlatforms) = postSolution']
    for path in ordered:
        ident = projects[path][0]
        lines.append(f'\t\t{ident}.{CONFIG}.ActiveCfg = {CONFIG}')
        lines.append(f'\t\t{ident}.{CONFIG}.Build.0 = {CONFIG}')
    lines += ['\tEndGlobalSection', '\tGlobalSection(NestedProjects) = preSolution']
    for path in ordered:
        lines.append(f'\t\t{projects[path][0]} = {folders[labels[path][0]]}')
    lines += ['\tEndGlobalSection', '\tGlobalSection(SolutionProperties) = preSolution',
              '\t\tHideSolutionNode = FALSE', '\tEndGlobalSection', 'EndGlobal', '']
    return '\r\n'.join(lines), probe


def write_solution(root, build, replace=False):
    content, probe = export_solution(root, build)
    dest = root / 'Nephalem.sln'
    if dest.exists() and not replace:
        if dest.read_bytes() != content.encode('utf-8-sig'):
            raise ValueError('Nephalem.sln already exists; use --replace after backing it up')
    else:
        temp = dest.with_suffix('.sln.tmp')
        temp.write_bytes(content.encode('utf-8-sig'))
        temp.replace(dest)
    # Leave existing user debugging settings untouched. Initial F5 is a safe
    # native Vulkan test; the game still needs run.py content/ISA preparation.
    user = probe.with_suffix('.vcxproj.user')
    if not user.exists():
        user.write_text('''<?xml version="1.0" encoding="utf-8"?>
<Project ToolsVersion="Current" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <PropertyGroup Condition="'$(Configuration)|$(Platform)'=='Release|x64'">
    <LocalDebuggerCommand>$(TargetPath)</LocalDebuggerCommand>
    <LocalDebuggerCommandArguments>--vulkan-only</LocalDebuggerCommandArguments>
    <LocalDebuggerWorkingDirectory>$(TargetDir)</LocalDebuggerWorkingDirectory>
    <DebuggerFlavor>WindowsLocalDebugger</DebuggerFlavor>
  </PropertyGroup>
</Project>
''', encoding='utf-8')
    # Debug the published launcher, not the internal build directory. Build the
    # whole solution before F5 so that the staging target is also executed.
    launcher_user = build / 'nephalem-launcher.vcxproj.user'
    if not launcher_user.exists():
        launcher_user.write_text('''<?xml version="1.0" encoding="utf-8"?>
<Project ToolsVersion="Current" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <PropertyGroup Condition="'$(Configuration)|$(Platform)'=='Release|x64'">
    <LocalDebuggerCommand>$(SolutionDir)x64\\Release\\Launcher.exe</LocalDebuggerCommand>
    <LocalDebuggerWorkingDirectory>$(SolutionDir)x64\\Release</LocalDebuggerWorkingDirectory>
    <DebuggerFlavor>WindowsLocalDebugger</DebuggerFlavor>
  </PropertyGroup>
</Project>
''', encoding='utf-8')
    return dest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--replace', action='store_true')
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[3]
    print(write_solution(root, root / 'out' / 'msvc-game', args.replace))


if __name__ == '__main__':
    main()

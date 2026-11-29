import importlib.util
from pathlib import Path
import tempfile
import unittest
import uuid

MODULE = Path(__file__).resolve().parents[1] / 'packaging/windows/native-msvc/Create-VisualStudioSolution.py'
spec = importlib.util.spec_from_file_location('solution', MODULE)
solution = importlib.util.module_from_spec(spec)
spec.loader.exec_module(solution)


class SolutionTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.build = self.root / 'out/msvc-game'
        self.build.mkdir(parents=True)
        self.ids = {}
        names = ['nephalem-runtime', 'nephalem-native-stage', 'nephalem-launcher', 'ALL_BUILD', 'renderer/nephalemgpu', 'regression-test', 'excluded']
        for name in names:
            path = self.build / (name + '.vcxproj')
            path.parent.mkdir(parents=True, exist_ok=True)
            ident = str(uuid.uuid4())
            self.ids[name] = ident.upper()
            refs = '<ProjectReference Include="renderer\\nephalemgpu.vcxproj"/>' if name == 'nephalem-runtime' else ''
            path.write_text(f'<Project xmlns="http://schemas.microsoft.com/developer/msbuild/2003"><PropertyGroup><ProjectGuid>{{{ident}}}</ProjectGuid></PropertyGroup><ItemGroup><ProjectConfiguration Include="Release|x64"/>{refs}</ItemGroup></Project>')
        entries = []
        for name in names:
            deps = '<BuildDependency Project="nephalem-runtime.vcxproj"/>' if name in ('nephalem-native-stage', 'nephalem-launcher') else ''
            if name == 'nephalem-native-stage':
                deps += '<BuildDependency Project="nephalem-launcher.vcxproj"/>'
            if name == 'ALL_BUILD':
                deps = '<BuildDependency Project="regression-test.vcxproj"/>'
            entries.append(f'<Project Path="{name}.vcxproj" Id="{self.ids[name]}">{deps}</Project>')
        (self.build / 'native.slnx').write_text('<Solution>' + ''.join(entries) + '</Solution>')

    def test_export(self):
        output, _ = solution.export_solution(self.root, self.build)
        self.assertIn('out\\msvc-game\\renderer\\nephalemgpu.vcxproj', output)
        self.assertIn(f'{{{self.ids["renderer/nephalemgpu"]}}}.Release|x64.Build.0', output)
        self.assertNotIn(f'{{{self.ids["excluded"]}}}.Release|x64.Build.0', output)
        self.assertIn(f'{{{self.ids["nephalem-native-stage"]}}}.Release|x64.Build.0', output)
        self.assertNotIn('Debug|x64', output)

    def test_production_only_configuration(self):
        output, _ = solution.export_solution(self.root, self.build)
        self.assertNotIn('Release Full', output)
        for name in ('ALL_BUILD', 'regression-test', 'excluded'):
            self.assertNotIn(self.ids[name], output)
            self.assertNotIn(name + '.vcxproj', output)
            self.assertTrue((self.build / (name + '.vcxproj')).is_file())
        for name in ('nephalem-launcher', 'nephalem-runtime', 'nephalem-native-stage', 'renderer/nephalemgpu'):
            self.assertIn(f'{{{self.ids[name]}}}.Release|x64.Build.0 = Release|x64', output)
        self.assertEqual(output.count('.Build.0 = '), 4)
        self.assertEqual(output.count('.ActiveCfg = '), 4)

    def test_transitive_dependencies_retained_regardless_of_name(self):
        # Even a target with a test-like name must be preserved if production
        # depends on it. Exercise both SLNX and VCXPROJ dependency edges.
        renderer = self.build / 'renderer/nephalemgpu.vcxproj'
        renderer.write_text(renderer.read_text().replace('</ItemGroup>',
            '<ProjectReference Include="../regression-test.vcxproj"/></ItemGroup>'))
        slnx = self.build / 'native.slnx'
        old = f'<Project Path="regression-test.vcxproj" Id="{self.ids["regression-test"]}"></Project>'
        text = slnx.read_text()
        self.assertIn(old, text)
        slnx.write_text(text.replace(old, old.replace('</Project>',
            '<BuildDependency Project="excluded.vcxproj"/></Project>')))
        output, _ = solution.export_solution(self.root, self.build)
        for name in ('regression-test', 'excluded'):
            self.assertIn(f'{{{self.ids[name]}}}.Release|x64.Build.0 = Release|x64', output)
        self.assertNotIn(self.ids['ALL_BUILD'], output)
        self.assertEqual(output.count('.Build.0 = '), 6)

    def test_missing_production_reference_fails_closed(self):
        renderer = self.build / 'renderer/nephalemgpu.vcxproj'
        renderer.write_text(renderer.read_text().replace('</ItemGroup>',
            '<ProjectReference Include="../missing.vcxproj"/></ItemGroup>'))
        with self.assertRaisesRegex(ValueError, 'Unresolved project references'):
            solution.export_solution(self.root, self.build)

    def test_solution_folders_and_aliases(self):
        output, _ = solution.export_solution(self.root, self.build)
        import re
        folders = dict(re.findall(r'Project\("' + re.escape(solution.FOLDER) + r'"\) = "([^"]+)", "[^"]+", "(\{[^}]+\})"', output))
        self.assertIn('Application', folders)
        self.assertIn('Engine', folders)
        self.assertNotIn('Development Tests', folders)
        self.assertIn('Build Utilities', folders)
        self.assertNotIn('Other Projects', folders)
        self.assertIn('"NephalemGPU", "out\\msvc-game\\renderer\\nephalemgpu.vcxproj"', output)
        self.assertIn('"NephalemRuntime", "out\\msvc-game\\nephalem-runtime.vcxproj"', output)
        for project, group in [('nephalem-launcher', 'Application'), ('nephalem-runtime', 'Application'),
                               ('renderer/nephalemgpu', 'Engine'),
                               ('nephalem-native-stage', 'Build Utilities')]:
            self.assertIn(f'{{{self.ids[project]}}} = {folders[group]}', output)
        self.assertEqual(output, solution.export_solution(self.root, self.build)[0])
        for folder_id in folders.values():
            self.assertNotIn(folder_id + '.Release|x64', output)

    def test_production_library_inside_preflight_is_not_a_test(self):
        self.assertEqual(solution.presentation(self.build / 'preflight/nephalem-native-win-core.vcxproj', self.build),
                         ('Engine', 'Native Win Core'))
        self.assertEqual(solution.presentation(self.build / 'renderer/third_party/miniz/miniz.vcxproj', self.build),
                         ('Dependencies', 'miniz'))

    def test_missing_launcher_runtime_dependency(self):
        slnx = self.build / 'native.slnx'
        text = slnx.read_text()
        old = f'<Project Path="nephalem-launcher.vcxproj" Id="{self.ids["nephalem-launcher"]}"><BuildDependency Project="nephalem-runtime.vcxproj"/></Project>'
        self.assertIn(old, text)
        slnx.write_text(text.replace(old, old.replace('<BuildDependency Project="nephalem-runtime.vcxproj"/>', '')))
        with self.assertRaisesRegex(ValueError, 'Launcher does not depend'):
            solution.export_solution(self.root, self.build)

    def test_legacy_solution_is_not_selected(self):
        current = self.build / 'native.slnx'
        legacy = self.build / 'SanctuaryPortNativeMigration.slnx'
        legacy.write_text(current.read_text().replace('nephalem-runtime', 'sanctuary-probe'))
        output, _ = solution.export_solution(self.root, self.build)
        self.assertNotIn('sanctuary-probe', output)
        current.unlink()
        with self.assertRaisesRegex(ValueError, 'containing nephalem-runtime'):
            solution.export_solution(self.root, self.build)

    def test_missing_project(self):
        (self.build / 'renderer/nephalemgpu.vcxproj').unlink()
        with self.assertRaises(ValueError):
            solution.export_solution(self.root, self.build)

    def test_user_settings_preserved(self):
        user = self.build / 'nephalem-runtime.vcxproj.user'
        user.write_text('personal settings')
        dest = solution.write_solution(self.root, self.build)
        self.assertTrue(dest.is_file())
        self.assertEqual(user.read_text(), 'personal settings')
        dest.write_text('manual solution')
        with self.assertRaises(ValueError):
            solution.write_solution(self.root, self.build)
        self.assertEqual(dest.read_text(), 'manual solution')

    def test_shared_compiler_budget(self):
        import xml.etree.ElementTree as ET
        props = MODULE.parents[3] / 'Directory.Build.props'
        root = ET.parse(props).getroot()
        limits = root.findall('.//NephalemCompilerLimit')
        self.assertEqual([limit.text for limit in limits], ['16'])
        self.assertEqual(limits[0].get('Condition'), "'$(NephalemCompilerLimit)' == ''")
        self.assertNotIn('NUMBER_OF_PROCESSORS', props.read_text())
        for name in ('MultiProcMaxCount', 'CL_MPCount'):
            self.assertEqual(root.findtext('.//' + name), '$(NephalemCompilerLimit)')
        self.assertEqual(root.findtext('.//UseMultiToolTask'), 'true')
        self.assertEqual(root.findtext('.//EnforceProcessCountAcrossBuilds'), 'true')
        self.assertEqual(root.findtext('.//CL_MP'), 'true')
        self.assertEqual(root.findtext('.//MultiProcessorCompilation'), 'true')

    def test_full_rebuild_entrypoint(self):
        script = (MODULE.parents[3] / 'Rebuild-Nephalem.ps1').read_text()
        for argument in ("[int]$CompilerLimit = 16", "'/m:1'", "'/t:Rebuild'",
                         "'/p:Configuration=Release'", "'/p:Platform=x64'",
                         "'/p:PreferredToolArchitecture=x64'", "'/nr:false'",
                         '"/p:NephalemCompilerLimit=$CompilerLimit"',
                         'MSBuild\\Current\\Bin\\amd64\\MSBuild.exe',
                         '$LASTEXITCODE', 'BuildErrors.log'):
            self.assertIn(argument, script)
        self.assertNotIn("'/t:Build'", script)
        self.assertNotIn('$env:Path =', script)

    def test_default_profile(self):
        solution.write_solution(self.root, self.build)
        self.assertIn('--vulkan-only', (self.build / 'nephalem-runtime.vcxproj.user').read_text())
        self.assertIn(r'x64\Release\Launcher.exe', (self.build / 'nephalem-launcher.vcxproj.user').read_text())
        self.assertTrue((self.root / 'Nephalem.sln').is_file())

if __name__ == '__main__':
    unittest.main()

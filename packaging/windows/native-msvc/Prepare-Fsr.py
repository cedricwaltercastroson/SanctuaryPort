# SPDX-License-Identifier: GPL-2.0-only
"""Prepare the pinned FSR tree without Bash, preserving its real index/worktree."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile
import zipfile


def prepare(root: Path, out: Path) -> Path:
    root, out = root.resolve(), out.resolve()
    rel = 'gpu/third_party/fsr-vulkan'
    fsr = root / rel
    out.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    # Do not accidentally use a parent process's temporary index or Git worktree.
    for key in ('GIT_INDEX_FILE', 'GIT_DIR', 'GIT_WORK_TREE', 'GIT_COMMON_DIR'):
        env.pop(key, None)

    def git(cwd, *args, scratch_env=None):
        return subprocess.check_output(['git', '-C', str(cwd), *map(str, args)], env=scratch_env or env).decode('ascii').strip()

    pinned = git(root, 'rev-parse', f':{rel}')
    if git(fsr, 'rev-parse', 'HEAD') != pinned:
        raise RuntimeError('FSR submodule HEAD does not match the pinned gitlink')
    patches = sorted((root / 'gpu/patches/fsr-vulkan').glob('*.patch'))
    if not patches:
        raise RuntimeError('Missing upstream FSR patches')
    with tempfile.TemporaryDirectory(prefix='.fsr-index-', dir=out) as temp:
        scratch = Path(temp)
        isolated = dict(env, GIT_INDEX_FILE=str(scratch / 'index'))
        git(fsr, 'read-tree', pinned, scratch_env=isolated)
        for patch in patches:
            git(fsr, 'apply', '--cached', '--check', patch, scratch_env=isolated)
            git(fsr, 'apply', '--cached', patch, scratch_env=isolated)
        tree = git(fsr, 'write-tree', scratch_env=isolated)
        dest = out / f'fsr-{tree[:12]}'
        if dest.exists():
            if not (dest / 'CMakeLists.txt').is_file() or not (dest / '.sanctuary-tree').is_file() or (dest / '.sanctuary-tree').read_text().strip() != tree:
                raise RuntimeError(f'Existing generated FSR cache does not match {tree}')
            return dest
        source = scratch / 'source'
        source.mkdir()
        archive = scratch / 'tree.zip'
        git(fsr, 'archive', '--format=zip', f'--output={archive}', tree, scratch_env=isolated)
        with zipfile.ZipFile(archive) as z:
            # Git trees are pinned, but still reject traversal/symlinks explicitly.
            for entry in z.infolist():
                name = entry.filename
                path = Path(name)
                if path.is_absolute() or '..' in path.parts or '\\' in name or ':' in name or (entry.external_attr >> 16) & 0o170000 == 0o120000:
                    raise RuntimeError(f'Unsafe FSR archive path: {name}')
            z.extractall(source)
        if not (source / 'CMakeLists.txt').is_file():
            raise RuntimeError('Incomplete FSR export')
        (source / '.sanctuary-tree').write_text(tree + '\n', encoding='ascii')
        source.rename(dest)
        return dest


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    print(prepare(args.root, args.output))

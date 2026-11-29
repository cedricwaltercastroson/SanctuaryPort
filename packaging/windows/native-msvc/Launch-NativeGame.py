#!/usr/bin/env python3
"""Development launcher for a user's own owned PS4 PKGs or extracted plaintext dump."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
from NativePkgFolder import import_folder

ROOT = Path(__file__).resolve().parents[3]
TITLE = 'CUSA00242'
VERSION = '01.47'
KEYBOARD_PRESET = ('cross=Mouse Left|Space,square=Mouse Right|E,triangle=1|Q,'
                   'circle=2|Left Shift,r1=3,r2=4,l1=R,l2=Left Ctrl,options=Escape|Return')


def has_game(folder):
    return folder.is_dir() and ((folder / 'eboot.bin').is_file() or
                                any(p.is_file() and p.suffix.lower() == '.pkg' for p in folder.iterdir()))


def detect_game(probe, root):
    for folder in (probe.parent / TITLE, probe.parent, root / TITLE, root.parent / TITLE):
        if has_game(folder):
            return folder
    return None



def check_dump(base, update, read_sfo):
    base = Path(base).resolve(strict=True)
    update = Path(update).resolve(strict=True) if update else None
    for folder in (base, update) if update else (base,):
        if not folder.is_dir():
            raise ValueError(f'Not a game folder: {folder}')
        if read_sfo(folder / 'sce_sys/param.sfo').get('TITLE_ID') != TITLE:
            raise ValueError(f'Expected {TITLE} in {folder}/sce_sys/param.sfo')
        eboot = folder / 'eboot.bin'
        if not eboot.is_file() or eboot.stat().st_size == 0:
            raise ValueError(f'Missing or empty {eboot}')
    if update and (base == update or base in update.parents or update in base.parents):
        raise ValueError('Base game and update must be separate folders')
    effective = update or base
    if read_sfo(effective / 'sce_sys/param.sfo').get('APP_VER') != VERSION:
        raise ValueError(f'Expected PS4 update {VERSION} in {effective}')
    # run.py's link_libc requires this exact relative path. Combined update view
    # resolves the effective module from either layer, without changing the dumps.
    libc = next((p for p in (effective / 'sce_module/libc.prx', base / 'sce_module/libc.prx')
                 if p.exists()), None)
    if libc is None or not libc.is_file() or not libc.stat().st_size:
        raise ValueError('Missing or empty sce_module/libc.prx')
    return base, update


def launch_environment(base, update, probe, root, inherited):
    # Do not inherit an earlier launch's derived graphics/mount/profile overrides.
    env = {k: v for k, v in inherited.items() if not k.upper().startswith('SANCTUARY_')}
    env.update(SANCTUARY_NATIVE_MSVC='1', SANCTUARY_PROBE=str(probe),
               SANCTUARY_GAME_DIR=str(base), SANCTUARY_DATA_DIR=str(root),
               SANCTUARY_CONFIG=str(root / 'sanctuary.ini'),
               SANCTUARY_USER_DIR=str(root / 'out/msvc-game/test-user'),
               SANCTUARY_MODS_ENABLED='0')
    if update:
        env.update(SANCTUARY_PATCH_DIR=str(update), SANCTUARY_UPDATE_VIEW='1')
    return env


def apply_input_options(env, args):
    if args.keyboard_preset:
        env['SANCTUARY_KEY_MAP'] = KEYBOARD_PRESET
    if args.key_map is not None:
        if not args.key_map or len(args.key_map) >= 4096:
            raise ValueError('Invalid custom keyboard map length')
        env['SANCTUARY_KEY_MAP'] = args.key_map
    if args.disable_controller and args.controller_only:
        raise ValueError('At least one input device must remain enabled')
    if args.disable_controller:
        env['SANCTUARY_DISABLE_GAMEPAD'] = '1'
    if args.controller_only:
        env['SANCTUARY_DISABLE_KEYBOARD'] = '1'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game', nargs='?', help='Folder containing PKGs or an extracted game')
    parser.add_argument('--update', type=Path, help='Optional separate extracted 01.47 update')
    parser.add_argument('--probe', type=Path, required=True)
    parser.add_argument('--check', action='store_true', help='Inspect package metadata or validate extracted layout without launching')
    parser.add_argument('--noninteractive', action='store_true')
    parser.add_argument('--keyboard-preset', action='store_true')
    parser.add_argument('--key-map')
    parser.add_argument('--disable-controller', action='store_true')
    parser.add_argument('--controller-only', action='store_true')
    parser.add_argument('--display-size', help='Primary desktop dimensions in physical pixels, WxH')
    args = parser.parse_args()
    try:
        sys.path.insert(0, str(ROOT / 'scripts'))
        from prepare import load_sfo
        probe = args.probe.resolve(strict=True)
        default = detect_game(probe, ROOT) if not args.game else None
        raw = args.game.strip().strip('"') if args.game else (str(default) if default else None)
        if not raw and not args.noninteractive:
            raw = input('Diablo III package or extracted folder: ').strip().strip('"')
        if not raw:
            raise ValueError('No game found: put CUSA00242 beside Launcher.exe, or specify its path.')
        folder = Path(raw).resolve(strict=True)
        if not probe.is_file() or not (probe.parent / 'SDL3.dll').is_file():
            raise ValueError('Build the complete Release solution to stage native DLLs first')
        dlc = None
        if folder.is_dir() and any(p.suffix.lower() == '.pkg' for p in folder.iterdir()):
            if args.update or (folder / 'eboot.bin').exists():
                raise ValueError('Keep packages and extracted files separate; no --update for a PKG folder')
            def validate(base, update):
                check_dump(base, update, load_sfo)
                from prepare import parse_self, read_self
                for image in (base / 'eboot.bin', update / 'eboot.bin'):
                    parse_self(read_self(image))
            helper = probe.parent / 'NephalemImporter.exe'
            result = import_folder(folder, ROOT, validate, args.check, helper=helper if helper.is_file() else None)
            if args.check:
                return 0
            base, update, dlc = result
        else:
            base, update = check_dump(folder, args.update, load_sfo)
        print(f'Dump layout: {TITLE} PS4 {VERSION} ({update or base})', flush=True)
        if args.check:
            return 0
        env = launch_environment(base, update, probe, ROOT, os.environ)
        apply_input_options(env, args)
        if args.display_size:
            env['SANCTUARY_NEPHALEM_DISPLAY_SIZE'] = args.display_size
            env['SANCTUARY_NEPHALEM_PRIMARY_DISPLAY'] = '1'
        if dlc is not None:
            # Only the selected imported title's DLC, not unrelated home-folder add-ons.
            env['SANCTUARY_ADDCONT_DIR'] = str(dlc)
        print(f'Test saves: {env["SANCTUARY_USER_DIR"]}', flush=True)
        return subprocess.call([sys.executable, '-u', str(ROOT / 'run.py')], cwd=ROOT, env=env,
                               stdout=sys.stdout, stderr=sys.stderr,
                               creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0) if args.noninteractive else 0)
    except (OSError, ValueError, EOFError, subprocess.CalledProcessError) as error:
        print(f'Native launch: {error}', file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit(main())

"""Per-game settings, by title id in sce_sys/param.sfo (after bc160201983's MediEvil port).

modules: bundled PRX files linked into the image (link_modules.py), in order; each is looked up in
         sce_module/, then at the root of the game folder (module_path).
env: default environment for the run (run.py); a value already set wins.
"""
from pathlib import Path

# Diablo III: Reaper of Souls - Ultimate Evil Edition.
# Deferred image readbacks hide the 3D scenes (hero creation renders black or blown out):
# the engine reads render targets back on the CPU in the same frame.
# Its updates (1.47) ship the game's own PSN toolkit (libSceNpToolkit2.prx, as WipEout), linked
# when present: without it the 1.47 eboot stops at its first toolkit call (GitHub issues #1, #3).
# Every release (any region or title ID) gets this profile: see is_diablo3.
# Some 1.00 eboots (CUSA00433, GitHub #28) import the game's DLC loader, /app0/dlcldr.prx, and
# stop at its first call when it is not linked.
DIABLO3 = {'name': 'Diablo III', 'modules': ('libc.prx', 'libSceFios2.prx', 'libSceNpToolkit2.prx',
                                                   'dlcldr.prx'),
                  # The draw-preparation workers (4096 | 8192) read resource descriptors before the
                  # game has written them, as in Knack: the world rendered as a flat grey screen.
                  'env': {'SANCTUARY_DEFERRED_READBACK': '0', 'SANCTUARY_STALE_READBACK': '0',
                          'SANCTUARY_DISABLED_OPTIMIZATIONS': str(4096 | 8192),
                          # The engine waits for GPU idle after every frame (sceGnmSubmitDone); with
                          # a FIFO swapchain that wait includes the display's vsync and three
                          # vblanks pass per frame (19.8 FPS). Mailbox presents keep it at 60.
                          'SANCTUARY_VSYNC': '0',
                          # Built-in render sizes in the Diablo III patch catalog.
                          'SANCTUARY_ALLOWED_RESOLUTIONS': 'native;480p;720p;900p;1440p;1800p;4K;'
                                                           '2560x1080;3440x1440;3840x1600;5120x1440;'
                                                           '1280x800;1920x1200;2560x1600'}}
# Diablo III releases seen so far: US, Brazil, Poland/Russia, Europe. Only hints (the add-on folder
# search tries them): any release is recognised by its param.sfo (is_diablo3), whatever its ID.
DIABLO3_TITLES = ('CUSA00242', 'CUSA00243', 'CUSA00434', 'CUSA00433')
# The content ID's label is the same in every region (UP0002-CUSA00243_00-D3ULTIMATEEVIL00); it
# still recognises a release whose title is localised in another script.
DIABLO3_LABELS = ('D3ULTIMATEEVIL', 'DIABLO3')
DEFAULT = {'name': None, 'modules': ('libc.prx', 'libSceFios2.prx')}


def sfo_values(game):
    """The values of a game folder's param.sfo ({} when it cannot be read)."""
    try:
        from prepare import sfo
        return sfo((Path(game) / 'sce_sys' / 'param.sfo').read_bytes())
    except (OSError, ValueError, ImportError, TypeError):
        return {}


def title_id(game):
    """TITLE_ID of a game folder, or None."""
    return sfo_values(game).get('TITLE_ID')


def is_diablo3_sfo(values):
    """Whether param.sfo values are Diablo III's, in any region: by title or content ID label."""
    title = str(values.get('TITLE') or '').replace('®', '').replace('™', '')
    content = str(values.get('CONTENT_ID') or '').upper()
    return (values.get('TITLE_ID') in DIABLO3_TITLES or 'diablo iii' in title.casefold()
            or any(label in content for label in DIABLO3_LABELS))


def is_diablo3(game):
    """Whether a game folder holds Diablo III (any region or title ID)."""
    return is_diablo3_sfo(sfo_values(game))


def inline_addons(game):
    """Whether a dump keeps its add-ons inside the game folder: one folder per entitlement label
    (16 characters, as `runtime_content.c` lists them), each with its own sce_sys."""
    folders = [p for p in Path(game).iterdir() if p.is_dir()]
    return any(len(p.name) == 16 and (p / 'sce_sys').is_dir() for p in folders)


def module_path(game, name):
    """Where a bundled module is: sce_module/, or the folder's root (/app0/dlcldr.prx), or None."""
    for path in (Path(game) / 'sce_module' / name, Path(game) / name):
        if path.is_file():
            return path
    return None


def profile(game):
    """The profile of a game folder (DEFAULT for unknown games)."""
    values = sfo_values(game)
    found = DIABLO3 if is_diablo3_sfo(values) else DEFAULT
    # Only modules the dump actually ships are linked.
    modules = tuple(m for m in found['modules'] if module_path(game, m))
    return {**found, 'modules': modules}

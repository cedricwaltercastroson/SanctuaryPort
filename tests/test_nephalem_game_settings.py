from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
NATIVE = ROOT / 'packaging/windows/native-msvc'


class NativeGameSettingsTest(unittest.TestCase):
    def test_launcher_owns_all_previously_visible_settings(self):
        overlay = (ROOT / 'gpu/shim/sanctuary_overlay.cpp').read_text()
        hidden = {'vsync', 'fps_limit', 'engine_fps', 'stale_readback', 'deferred_readback', 'render_resolution'}
        keys = {'display_mode','temporal_aa','fxaa','gtao','fsr1','rcas','rcas_strength','anisotropy','colour_brightness','colour_gamma','colour_saturation',
                'frames_queued','async_shaders','vibration','mouse_lock','wheel_turn_speed','show_fps',
                'overlay_scale','overlay_corner','overlay_opacity','overlay_layout',
                'mod_movement_speed','mod_auto_pickup','mod_cube_materials','mod_unlock_difficulties','mod_god_mode','mod_unlimited_resources','mod_free_kadala','xp_multiplier','gold_multiplier','damage_multiplier','legendary_multiplier','set_multiplier','ancient_multiplier','primal_multiplier'}
        keys |= {'overlay_' + x for x in ('fps', 'frametime', 'upscaler', 'gpu', 'cpu', 'ram', 'vram')}
        schema = (NATIVE / 'NephalemGameSettings.h').read_text()
        exposed = set(re.findall(r'\{"(\w+)",L"[^"\n]+",[3456],', schema))
        self.assertEqual(len(exposed), 49)
        self.assertFalse(keys - exposed, keys - exposed)
        self.assertFalse(hidden & exposed)
        self.assertTrue({'frame_rate', 'vertical_sync', 'pc_camera_zoom', 'dynamic_resolution'} <= exposed)
        self.assertFalse({'restart_unconfirmed', 'menu_tab', 'match_display'} & exposed)

    def test_native_launcher_does_not_write_during_game_session(self):
        source = (NATIVE / 'NephalemLauncher.cpp').read_text()
        self.assertIn('if(job) throw std::runtime_error("Close the game before changing its settings.', source)
        self.assertIn('saveGameSettings();\n        auto py=python();', source)
        self.assertIn('NephalemGame::merge(original,changes)', source)
        self.assertIn('try { loadGameSettings(); }', source)
        self.assertIn('restart_unconfirmed', source)
        self.assertIn('L"Graphics",L"Performance",L"Overlay"', source)
        self.assertIn('Automatic primary display aspect matching: always on', source)

    def test_native_sliders_apply_and_reset(self):
        source = (NATIVE / 'NephalemLauncher.cpp').read_text()
        for token in ('TRACKBAR_CLASSW', 'TBM_SETRANGEMIN', 'TBM_SETRANGEMAX', 'TBM_GETPOS', 'WM_HSCROLL',
                      'ICC_BAR_CLASSES', 'resetAllGameId', 'gameDefaultsStaged.insert(opt.key)',
                      'gameDefaultsStaged.count(opt.key)', 'L"Apply settings"', 'L"Revert unsaved"'):
            self.assertIn(token, source)
        overlay = (ROOT / 'gpu/shim/sanctuary_overlay.cpp').read_text()
        for token in ('void Menu()', 'menu_open', 'SDLK_INSERT', 'SANCTUARY_OPEN_MENU_AFTER',
                      'runtime_restart()', 'void UpdateTextInput('):
            self.assertNotIn(token, overlay)
        self.assertIn('TextEntryBox();', overlay)
        self.assertIn('ChoiceBox();', overlay)
        self.assertIn('HandleChoiceEvent(event)', overlay)

    def test_native_presenter_hud_is_independent(self):
        overlay = (ROOT / 'gpu/shim/sanctuary_overlay.cpp').read_text()
        presenter = (ROOT / 'gpu/shadps4/video_core/renderer_vulkan/vk_presenter.cpp').read_text()
        launcher = (NATIVE / 'NephalemLauncher.cpp').read_text()
        settings = (ROOT / 'gpu/shim/sanctuary_settings.cpp').read_text()
        self.assertIn('SanctuaryOverlay::RecordPresent(presented);', presenter)
        self.assertIn('choice_retiring || PerformanceHudVisible() || NoticeActive()', overlay)
        self.assertIn('PerformanceHudVisible() && !loading', overlay)
        self.assertIn('key_legend_open = !key_legend_open.load()', overlay)
        self.assertIn('if (!LauncherOwnsHud())', settings)
        self.assertIn('SetTimer(wnd,gameRefreshId,1000,nullptr)', launcher)
        self.assertIn('gameDefaultsStaged.count(opt.key) || getGameOption(i)!=gameLoaded.at(opt.key)', launcher)
        self.assertIn('Game settings write verification failed', launcher)

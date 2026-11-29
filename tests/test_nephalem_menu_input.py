"""Production input contract: a single resolved map, no experimental context."""
from pathlib import Path
import unittest
ROOT = Path(__file__).resolve().parents[1]
PAD = (ROOT / 'src/runtime_pad.c').read_text()
OVERLAY = (ROOT / 'gpu/shim/sanctuary_overlay.cpp').read_text()
WINDOW = (ROOT / 'gpu/shim/window.cpp').read_text()
NATIVE = ROOT / 'packaging/windows/native-msvc'

class MenuInputTest(unittest.TestCase):
    def test_single_map(self):
        sample = PAD.split('static void sample_host(PadData *d) {', 1)[1].split('/* A neutral, connected pad state.', 1)[0]
        for token in ('read_gamepad(g,d);', 'source_down(key_map.entries[i].source', 'key_sticks(d,held);', 'd->buttons|=held & ~STICK_KEYS;'):
            self.assertIn(token, sample)
        self.assertNotIn('menu_keys', PAD)
        self.assertNotIn('contextual_input', PAD)
    def test_legend_reads_resolved_mapping(self):
        publish = PAD.split('static void publish_key_legend(void)', 1)[1].split('static void load_button_maps', 1)[0]
        self.assertIn('key_map.entries[j].source', publish)
        self.assertIn('SDL_GetScancodeName', publish)
        self.assertIn('SDL_SetAtomicInt(&legend_ready,1)', publish)
        self.assertIn('nephalem_key_legend_row(i)', OVERLAY)
        self.assertIn('ImGuiWindowFlags_NoInputs', OVERLAY)
        self.assertIn('SDLK_F8', OVERLAY)
    def test_retired_controls_absent(self):
        active = PAD + WINDOW + OVERLAY + (NATIVE/'NephalemLauncher.cpp').read_text() + (NATIVE/'Launch-NativeGame.py').read_text()
        for token in ('SANCTUARY_MOUSE_WALK','SANCTUARY_CONTEXT_INPUT','nephalem_mouse_walk','nephalem_context_','SDL_SCANCODE_F10','SDL_SCANCODE_F7','--mouse-walk','--context-input','Mouse only','Nephalem-ui-trace.log'):
            self.assertNotIn(token, active)
    def test_original_aim_and_pause(self):
        self.assertIn('apply_mouse_aim(d);\n    note_pause_key(d,host_keyboard_buttons);', PAD)
        self.assertIn('SDL_SetWindowRelativeMouseMode(window, lock)', WINDOW)
        self.assertIn('sanctuarygpu_overlay_captures_input()', PAD)
    def test_native_scalar_bridge(self):
        abi = (ROOT/'src/abi/pad_exports.inc').read_text()
        self.assertIn('SANC_SCALAR_BRIDGE sanc_guest_pad_pad_read_state, sanc_host_pad_pad_read_state, 2', abi)
        self.assertIn('SANC_SCALAR_BRIDGE sanc_guest_pad_pad_read, sanc_host_pad_pad_read, 3', abi)
        self.assertNotIn('_trace', abi)

if __name__ == '__main__':
    unittest.main()

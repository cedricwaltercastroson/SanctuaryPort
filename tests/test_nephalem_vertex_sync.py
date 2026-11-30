"""Source-level guard for the conservative vertex binding path (not a GPU test)."""
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'gpu/shadps4/video_core/renderer_vulkan/vk_rasterizer.cpp'


class VertexSyncTest(unittest.TestCase):
    def test_full_vertex_range(self):
        source = SRC.read_text()
        body = source.split('void Rasterizer::ResolveVertexBuffers(', 1)[1].split(
            'void Rasterizer::BindIndexBuffer(', 1)[0]
        self.assertIn('memory->ClampRangeSize(range.base_address, range.GetSize())', body)
        self.assertIn('buffer_cache.ObtainBuffer(range.base_address, size, false)', body)
        self.assertIn('runtime.IsBufferAccessed(range.buffer, range.offset, size)', body)
        for token in ('ObtainVertexBuffer(', 'VertexFetchBytes(', 'ResolveIndexBuffer('):
            self.assertNotIn(token, body)

    def test_normal_index_path(self):
        source = SRC.read_text()
        body = source.split('void Rasterizer::ResolveIndexBuffer(', 1)[1].split(
            'void Rasterizer::ResetBindings(', 1)[0]
        self.assertIn('buffer_cache.ObtainBuffer(index_address, index_buffer_size, false)', body)
        self.assertNotIn('ObtainIndexBuffer(', body)
        self.assertNotIn('index_resolved', source)
        self.assertIn('if (is_indexed) {\n            ResolveIndexBuffer(index_offset);', source)
        self.assertIn('if (draw_inputs.is_indexed) {\n                ResolveIndexBuffer(draw_inputs.index_offset);', source)


if __name__ == '__main__':
    unittest.main()

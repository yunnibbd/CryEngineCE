import json
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "CryVersionSelector"))
from web_shader_compile import compile_shaders, prepare_source


class ShaderPreparationTests(unittest.TestCase):
    def test_gbuffer_depth_field_requires_a_shader_write(self):
        prototype = """
struct pixout_gbuffer {
    float4 color : SV_Target0;
    float fDepth : SV_DepthGreaterEqual;
};
pixout_gbuffer Common_ZPassPS(float4 position : SV_Position) {
    pixout_gbuffer output = (pixout_gbuffer)0;
    output.color = 1.0;
    DEPTH_WRITE
    return output;
}
"""
        variant = {"stage": "fragment", "entry": "Common_ZPassPS"}
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "cryfx.hlsl"
            for depth_write in ("", "output.fDepth = position.z;"):
                with self.subTest(depth_write=depth_write):
                    source.write_text(prototype.replace("DEPTH_WRITE", depth_write), encoding="utf-8")
                    adapted = prepare_source(source, variant, root, variant["entry"]).read_text(encoding="utf-8")
                    self.assertIn("float4 color : SV_Target0;", adapted)
                    if depth_write:
                        self.assertIn("float fDepth : SV_Depth;", adapted)
                        self.assertIn(depth_write, adapted)
                    else:
                        self.assertNotIn("SV_Depth", adapted)


class ShaderIncrementalTests(unittest.TestCase):
    def test_rebuilds_only_affected_variants(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            output = root / "library"
            dxc, tint = root / "dxc", root / "tint"
            for tool in (dxc, tint):
                tool.write_text(tool.name)
            include = root / "common value.hlsl"
            include.write_text("first")
            (root / "a.hlsl").write_text('#include "common value.hlsl"')
            (root / "b.hlsl").write_text("independent")
            manifest = root / "variants.json"
            manifest.write_text(json.dumps({"version": 1, "shaders": [
                {"name": name, "source": name + ".hlsl", "stage": "compute", "entry": "main"}
                for name in ("a", "b")
            ]}))

            def compiler(tool, arguments, shader):
                if tool == tint:
                    Path(arguments[arguments.index("-o") + 1]).write_text(shader)
                    return "Entry Point = main"
                source = Path(arguments[-1])
                invoked.append(source.stem)
                Path(arguments[arguments.index("-Fo") + 1]).write_bytes(struct.pack("<5I", 0x07230203, 0, 0, 1, 0))
                return f"; Opening file [{include}], stack top [0]" if source.stem == "a" else ""

            def cook(expected):
                invoked.clear()
                compile_shaders(manifest, output, dxc, tint)
                self.assertEqual(invoked, expected)

            invoked = []
            with patch("web_shader_compile.run_compiler", side_effect=compiler):
                cook(["a", "b"])
                cook([])
                include.write_text("second")
                cook(["a"])
                index = json.loads((output / "shaders.json").read_bytes())
                (output / index["shaders"]["b"]["file"]).unlink()
                cook(["b"])
                dxc.write_text("updated compiler")
                cook(["a", "b"])

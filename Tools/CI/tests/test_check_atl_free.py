import contextlib
import io
import sys
import tempfile
import unittest
from pathlib import Path


CI_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(CI_DIR))
import check_atl_free  # noqa: E402


class AtlFreeCheckTests(unittest.TestCase):
    def test_detects_headers_types_wtl_and_build_paths(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "Source"
            source.mkdir()
            (source / "Legacy.cpp").write_text(
                '#include <atlbase.h>\nCComPtr<IUnknown> value;\n'
                'class View : public CWindowImpl<View> {};\n',
                encoding="utf-8",
            )
            (source / "build.py").write_text(
                "path = r'VC/ATLMFC/Include'\n", encoding="utf-8"
            )

            result = check_atl_free.scan_paths([Path("Source")], cwd=root)

            self.assertEqual(
                {finding.rule_id for finding in result.findings},
                {"atl-header", "atl-type", "wtl-windowing", "atl-build"},
            )
            self.assertFalse(result.errors)

    def test_ignores_comments_and_audio_translation_layer_names(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "Clean.cpp"
            source.write_text(
                '// #include <atlwin.h>\n'
                'class CATLControlsPanel {};\n'
                'const char* text = "ATL is an audio translation layer";\n',
                encoding="utf-8",
            )

            result = check_atl_free.scan_paths([source], cwd=root)

            self.assertFalse(result.findings)
            self.assertFalse(result.errors)

    def test_main_returns_failure_for_dependency(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "Legacy.h"
            source.write_text("#define CRY_USE_ATL\n", encoding="utf-8")
            with contextlib.redirect_stdout(io.StringIO()):
                return_code = check_atl_free.main([str(source)])
            self.assertEqual(return_code, 1)


if __name__ == "__main__":
    unittest.main()

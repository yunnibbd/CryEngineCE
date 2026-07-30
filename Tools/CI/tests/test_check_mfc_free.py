import contextlib
import io
import sys
import tempfile
import unittest
from pathlib import Path


CI_DIRECTORY = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(CI_DIRECTORY))

import check_mfc_free  # noqa: E402


class MfcFreeCheckTests(unittest.TestCase):
    def _write(self, root: Path, relative_path: str, contents: str) -> Path:
        path = root / relative_path
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(contents, encoding="utf-8", newline="\n")
        return path

    def test_detects_source_and_build_dependencies_with_line_numbers(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            self._write(
                root,
                "Source/Bad.cpp",
                "// UTF-8: 中文\n"
                "#include <afxwin.h>\n"
                "#define CRY_USE_XT\n"
                "DECLARE_DYNCREATE(CLegacyPane)\n"
                "CWnd* parent = nullptr;\n"
                "CString title;\n"
                "BEGIN_MESSAGE_MAP(CLegacyPane, CWnd)\n"
                "afx_msg void OnClose();\n"
                "AfxGetMainWnd();\n"
                "CXTPFrameWnd* frame = nullptr;\n",
            )
            self._write(
                root,
                "Source/CMakeLists.txt",
                "target_link_libraries(MyPane PRIVATE MFCToolsPlugin mfcs140)\n",
            )
            self._write(root, "Source/Bridge.cpp", "CPropertyCtrl* variables;\n")

            result = check_mfc_free.scan_paths([Path("Source")], cwd=root)

            self.assertFalse(result.errors)
            self.assertEqual(result.scanned_files, 3)
            findings = {(item.rule_id, item.line_number) for item in result.findings}
            self.assertIn(("mfc-header", 2), findings)
            self.assertIn(("cry-mfc-switch", 3), findings)
            self.assertIn(("mfc-rtti", 4), findings)
            self.assertIn(("mfc-type", 5), findings)
            self.assertIn(("mfc-type", 6), findings)
            self.assertIn(("mfc-message-map", 7), findings)
            self.assertIn(("mfc-runtime-api", 8), findings)
            self.assertIn(("mfc-runtime-api", 9), findings)
            self.assertIn(("toolkitpro-api", 10), findings)
            self.assertIn(("mfc-build-link", 1), findings)
            self.assertTrue(
                any(
                    item.rule_id == "editor-mfc-bridge"
                    and item.display_path == "Source/Bridge.cpp"
                    and item.line_number == 1
                    for item in result.findings
                )
            )
            self.assertTrue(all(item.display_path.startswith("Source/") for item in result.findings))

    def test_comments_vendor_directories_and_explicit_allows_are_ignored(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            self._write(
                root,
                "Module/Clean.cpp",
                "// CRY_USE_MFC\n/* #include <afxwin.h> */\nCry::UDR::CString text;\n",
            )
            self._write(root, "Module/vendor/Bad.cpp", "#include <afxwin.h>\n")
            self._write(root, "Module/Legacy.cpp", "AfxGetApp();\n#define CRY_USE_MFC\n")
            allows = check_mfc_free.parse_allow_patterns(
                [
                    "**/Legacy.cpp::mfc-runtime-api",
                    "**/Legacy.cpp::cry-mfc-switch",
                ]
            )

            result = check_mfc_free.scan_paths(
                [Path("Module")], cwd=root, allow_patterns=allows
            )

            self.assertFalse(result.errors)
            self.assertFalse(result.findings)
            self.assertEqual(result.scanned_files, 2)
            self.assertEqual(result.suppressed_findings, 2)

    def test_custom_exclusion_and_non_source_files(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            self._write(root, "Module/generated/Bad.cpp", "#include <afxwin.h>\n")
            self._write(root, "Module/notes.txt", "CRY_USE_MFC\n")
            self._write(root, "Module/Good.hpp", "struct Good {};\n")

            result = check_mfc_free.scan_paths(
                [Path("Module")], cwd=root, exclude_patterns=("generated",)
            )

            self.assertFalse(result.errors)
            self.assertFalse(result.findings)
            self.assertEqual(result.scanned_files, 1)

    def test_cli_returns_nonzero_and_prints_file_line(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            bad_file = self._write(root, "Bad.rc", '#include "afxres.h"\n')
            output = io.StringIO()

            with contextlib.redirect_stdout(output):
                return_code = check_mfc_free.main([str(bad_file)])

            self.assertEqual(return_code, 1)
            self.assertRegex(output.getvalue(), r"Bad\.rc:1: mfc-header:")

    def test_missing_input_is_an_error(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            result = check_mfc_free.scan_paths([Path("missing")], cwd=root)

            self.assertEqual(result.scanned_files, 0)
            self.assertEqual(len(result.errors), 1)


if __name__ == "__main__":
    unittest.main()

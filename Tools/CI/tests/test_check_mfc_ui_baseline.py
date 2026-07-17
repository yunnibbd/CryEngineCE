import contextlib
import io
import os
import sys
import tempfile
import unittest
from pathlib import Path


CI_DIRECTORY = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(CI_DIRECTORY))

import check_mfc_ui_baseline  # noqa: E402


class MfcUiBaselineTests(unittest.TestCase):
    def _write(self, root: Path, relative_path: str, contents: str) -> Path:
        path = root / relative_path
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(contents, encoding="utf-8", newline="\n")
        return path

    def test_detects_ui_classes_message_maps_and_dialog_resources(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            self._write(
                root,
                "Editor/Legacy.h",
                "class EDITOR_API CLegacyDialog final\n    : public CDialogEx\n{};\n",
            )
            self._write(
                root,
                "Editor/Legacy.cpp",
                "BEGIN_MESSAGE_MAP(CLegacyDialog, CDialogEx)\nEND_MESSAGE_MAP()\n",
            )
            self._write(root, "Editor/Editor.rc", "IDD_LEGACY DIALOGEX 0, 0, 10, 10\n")

            result = check_mfc_ui_baseline.scan_paths([Path("Editor")], cwd=root)

            self.assertFalse(result.errors)
            serialized = {item.serialize() for item in result.fingerprints}
            self.assertIn("ui-class\tEditor/Legacy.h\tCLegacyDialog\tCDialogEx", serialized)
            self.assertIn("message-map\tEditor/Legacy.cpp\tCLegacyDialog\tCDialogEx", serialized)
            self.assertIn("dialog-resource\tEditor/Editor.rc\tIDD_LEGACY", serialized)

    def test_comments_are_ignored(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            self._write(
                root,
                "Editor/Clean.cpp",
                "// class CComment : public CDialog {};\n"
                "/* BEGIN_MESSAGE_MAP(CComment, CDialog) */\n",
            )

            result = check_mfc_ui_baseline.scan_paths([Path("Editor")], cwd=root)

            self.assertFalse(result.fingerprints)

    def test_baseline_allows_existing_and_reports_removed_entries(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            self._write(root, "Editor/Legacy.h", "class CLegacy : public CDialog {};\n")
            result = check_mfc_ui_baseline.scan_paths([Path("Editor")], cwd=root)
            baseline_path = self._write(
                root,
                "baseline.txt",
                check_mfc_ui_baseline.format_baseline(
                    result.fingerprints
                    | {
                        check_mfc_ui_baseline.Fingerprint(
                            "dialog-resource", "Editor/Removed.rc", "IDD_REMOVED"
                        )
                    }
                ),
            )
            output = io.StringIO()
            previous_directory = Path.cwd()
            try:
                os.chdir(root)
                with contextlib.redirect_stdout(output):
                    return_code = check_mfc_ui_baseline.main(
                        ["--baseline", str(baseline_path), "Editor"]
                    )
            finally:
                os.chdir(previous_directory)

            self.assertEqual(return_code, 0)
            self.assertIn("1 removed", output.getvalue())

    def test_new_fingerprint_fails(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            self._write(root, "Editor/New.h", "class CNewDialog : public CDialog {};\n")
            baseline_path = self._write(root, "baseline.txt", "# Empty legacy baseline.\n")
            output = io.StringIO()
            previous_directory = Path.cwd()
            try:
                os.chdir(root)
                with contextlib.redirect_stdout(output):
                    return_code = check_mfc_ui_baseline.main(
                        ["--baseline", str(baseline_path), "Editor"]
                    )
            finally:
                os.chdir(previous_directory)

            self.assertEqual(return_code, 1)
            self.assertIn("new MFC UI: ui-class", output.getvalue())

    def test_malformed_baseline_is_an_error(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            editor = root / "Editor"
            editor.mkdir()
            baseline_path = self._write(root, "baseline.txt", "bad-entry\n")
            errors = io.StringIO()

            with contextlib.redirect_stderr(errors):
                return_code = check_mfc_ui_baseline.main(
                    ["--baseline", str(baseline_path), str(editor)]
                )

            self.assertEqual(return_code, 2)
            self.assertIn("expected KIND", errors.getvalue())


if __name__ == "__main__":
    unittest.main()

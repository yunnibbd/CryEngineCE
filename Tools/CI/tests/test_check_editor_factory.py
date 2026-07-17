import contextlib
import io
import sys
import tempfile
import unittest
from pathlib import Path


CI_DIRECTORY = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(CI_DIRECTORY))

import check_editor_factory  # noqa: E402


class EditorFactoryCheckTests(unittest.TestCase):
    def _write(self, root: Path, relative_path: str, contents: str) -> Path:
        path = root / relative_path
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(contents, encoding="utf-8", newline="\n")
        return path

    def test_detects_direct_descriptor_and_runtime_creation(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            self._write(
                root,
                "Editor/Legacy.cpp",
                "class LegacyDesc : public CObjectClassDesc {};\n"
                "auto* object = runtimeClass->CreateObject();\n",
            )

            result = check_editor_factory.scan_paths([Path("Editor")], cwd=root)

            self.assertFalse(result.errors)
            self.assertEqual(
                [(finding.rule_id, finding.line_number) for finding in result.findings],
                [
                    ("legacy-object-descriptor", 1),
                    ("legacy-runtime-create", 2),
                ],
            )

    def test_compatibility_marker_suppresses_only_the_next_line(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            self._write(
                root,
                "Editor/Bridge.cpp",
                "// MFC-COMPAT: third-party bridge.\n"
                "class BridgeDesc : public CObjectClassDesc {};\n"
                "// MFC-COMPAT: legacy runtime class.\n"
                "auto* bridge = runtimeClass->CreateObject();\n"
                "auto* regression = anotherClass->CreateObject();\n",
            )

            result = check_editor_factory.scan_paths([Path("Editor")], cwd=root)

            self.assertEqual(result.suppressed_findings, 2)
            self.assertEqual(len(result.findings), 1)
            self.assertEqual(result.findings[0].line_number, 5)

    def test_comments_and_argument_taking_factories_are_ignored(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            self._write(
                root,
                "Editor/Clean.cpp",
                "// class OldDesc : public CObjectClassDesc {};\n"
                "/* runtimeClass->CreateObject(); */\n"
                "audioSystem->CreateObject(objectData);\n",
            )

            result = check_editor_factory.scan_paths([Path("Editor")], cwd=root)

            self.assertFalse(result.findings)
            self.assertFalse(result.errors)

    def test_mfc_type_check_is_rejected_in_migrated_domains(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            self._write(
                root,
                "Code/Sandbox/EditorQt/Objects/Regression.cpp",
                "bool value = object->IsKindOf(RUNTIME_CLASS(CEntityObject));\n",
            )
            self._write(
                root,
                "Code/Sandbox/EditorQt/LegacyPane.cpp",
                "bool value = pane->IsKindOf(RUNTIME_CLASS(CLegacyPane));\n",
            )

            result = check_editor_factory.scan_paths([Path("Code")], cwd=root)

            self.assertEqual(len(result.findings), 1)
            self.assertEqual(result.findings[0].rule_id, "legacy-mfc-type-check")
            self.assertIn("EditorQt/Objects/Regression.cpp", result.findings[0].display_path)

    def test_editor_object_type_check_is_rejected_throughout_editorqt(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            self._write(
                root,
                "Code/Sandbox/EditorQt/Export/Regression.cpp",
                "bool entity = object->IsKindOf(RUNTIME_CLASS(CEntityObject));\n"
                "bool group = object->IsKindOf(RUNTIME_CLASS(CGroup));\n"
                "bool tool = tool->IsKindOf(RUNTIME_CLASS(CObjectMode));\n",
            )

            result = check_editor_factory.scan_paths([Path("Code")], cwd=root)

            self.assertEqual(
                [finding.rule_id for finding in result.findings],
                [
                    "legacy-mfc-object-type-check",
                    "legacy-mfc-object-type-check",
                    "legacy-edit-tool-mfc-type-check",
                ],
            )
            self.assertEqual(
                [finding.line_number for finding in result.findings],
                [1, 2, 3],
            )

    def test_object_mfc_metadata_and_downcast_are_rejected(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            self._write(
                root,
                "Code/Sandbox/Plugin/Regression.cpp",
                "class CBaseObject : public CObject {};\n"
                "DECLARE_DYNCREATE(CEntityObject)\n"
                "auto* entity = DYNAMIC_DOWNCAST(CEntityObject, object);\n"
                "CRuntimeClass* GetRuntimeClass() { return RUNTIME_CLASS(CEntityObject); }\n",
            )

            result = check_editor_factory.scan_paths([Path("Code")], cwd=root)

            self.assertEqual(
                [finding.rule_id for finding in result.findings],
                [
                    "legacy-base-object-cobject",
                    "legacy-object-mfc-macro",
                    "legacy-object-dynamic-downcast",
                    "legacy-object-runtime-class",
                ],
            )

    def test_edit_tool_mfc_dependencies_are_rejected(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            self._write(
                root,
                "Code/Sandbox/Plugin/Regression.cpp",
                "class CEditTool : public CObject {};\n"
                "DECLARE_DYNCREATE(CObjectCreateTool)\n"
                "bool active = tool->IsKindOf(RUNTIME_CLASS(CObjectMode));\n"
                "auto* createTool = DYNAMIC_DOWNCAST(CObjectCreateTool, tool);\n"
                "CRuntimeClass* GetRuntimeClass() { return RUNTIME_CLASS(CObjectCreateTool); }\n",
            )

            result = check_editor_factory.scan_paths([Path("Code")], cwd=root)

            self.assertEqual(
                [finding.rule_id for finding in result.findings],
                [
                    "legacy-base-edit-tool-cobject",
                    "legacy-edit-tool-mfc-macro",
                    "legacy-edit-tool-mfc-type-check",
                    "legacy-edit-tool-dynamic-downcast",
                    "legacy-edit-tool-runtime-class",
                ],
            )

    def test_cli_returns_nonzero_and_prints_file_line(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            bad_file = self._write(
                root,
                "Legacy.h",
                "class LegacyDesc : public CObjectClassDesc {};\n",
            )
            output = io.StringIO()

            with contextlib.redirect_stdout(output):
                return_code = check_editor_factory.main([str(bad_file)])

            self.assertEqual(return_code, 1)
            self.assertRegex(output.getvalue(), r"Legacy\.h:1: legacy-object-descriptor:")

    def test_missing_input_is_an_error(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            result = check_editor_factory.scan_paths([Path("missing")], cwd=root)

            self.assertEqual(result.scanned_files, 0)
            self.assertEqual(len(result.errors), 1)


if __name__ == "__main__":
    unittest.main()

import json
import os
import shutil
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "CryVersionSelector"))
import cryrun


class BlankWebPresetTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.project = Path(temp.name) / "Blank QA"
        self.code = self.project / "Code"
        template = Path(__file__).resolve().parents[3] / "Templates/cpp/Blank"
        shutil.copytree(template / "Code", self.code)
        shutil.copyfile(template / "WebPackage.json", self.project / "WebPackage.json")
        descriptor = self.project / "Game.cryproject"
        data = json.loads((template / descriptor.name).read_bytes())
        data["info"]["name"] = self.project.name
        descriptor.write_text(json.dumps(data), encoding="utf-8")
        self.args = SimpleNamespace(project_file=str(descriptor))
        tools = Path(temp.name) / "CMake Tools"
        tools.mkdir()
        self.cmake = tools / "cmake.exe"
        self.cmake_gui = tools / "cmake-gui.exe"
        self.cmake_gui.touch()
        env = patch.dict(os.environ, {"CRY_WEB_COOKED_RESOURCES": ""})
        env.start()
        self.addCleanup(env.stop)
        os.environ.pop("CRY_WEB_COOKED_RESOURCES", None)

    def test_new_blank_opens_presets_without_a_native_solution(self):
        with patch.object(cryrun, "get_solution_cmake", return_value=str(self.cmake)), \
             patch.object(cryrun.subprocess, "Popen") as gui, patch.object(cryrun, "cmd_projgen") as native:
            cryrun.cmd_cmake_gui(self.args)

        native.assert_not_called()
        self.assertTrue((self.code / "CMakeLists.txt").is_file())
        self.assertEqual(gui.call_args.args[0], [str(self.cmake_gui), "-S", str(self.code)])
        environment = gui.call_args.kwargs["env"]
        self.assertEqual(environment["CRYENGINE_DIR"], Path(cryrun.crypath.get_engine_path()).as_posix())
        self.assertEqual(environment["CRY_WEB_COOKED_RESOURCES"], (self.project / "Blank QA_package").as_posix())
        preset, = json.loads((self.code / "CMakePresets.json").read_bytes())["configurePresets"]
        self.assertEqual(preset["displayName"], "Blank Web")
        self.assertEqual(preset["binaryDir"], "${sourceDir}/../Builds/WebBuild")

    def test_previous_web_resource_export_is_detected_with_a_native_solution(self):
        resources = self.project / "Builds/WebCooked"
        resources.mkdir(parents=True)
        (resources / "config.pak").touch()
        solution = self.project / cryrun.VS2026_SOLUTION_DIR
        solution.mkdir(parents=True)
        (solution / "CMakeCache.txt").write_text(
            f"CMAKE_GENERATOR:INTERNAL={cryrun.VS2026_GENERATOR}\n", encoding="utf-8")

        with patch.object(cryrun, "open_cmake_gui") as gui:
            cryrun.cmd_cmake_gui(self.args)

        source_path, build_path = gui.call_args.args
        self.assertEqual(Path(source_path), self.code)
        self.assertEqual(Path(build_path), solution)
        self.assertEqual(gui.call_args.kwargs["environment"]["CRY_WEB_COOKED_RESOURCES"], resources.as_posix())


if __name__ == "__main__":
    unittest.main()

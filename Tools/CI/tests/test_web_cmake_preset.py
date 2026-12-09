import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "CryVersionSelector"))
import cryrun


class ProjectWebPresetTests(unittest.TestCase):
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
        env = patch.dict(os.environ, {})
        env.start()
        self.addCleanup(env.stop)
        for name in ("CRY_WEB_COOKED_RESOURCES", "CRY_EMSCRIPTEN_ROOT", "EMSDK", "EM_CONFIG"):
            os.environ.pop(name, None)

    def test_new_blank_opens_presets_without_a_native_solution(self):
        with patch.object(cryrun, "get_solution_cmake", return_value=str(self.cmake)), \
             patch.object(cryrun.subprocess, "Popen") as gui, patch.object(cryrun, "cmd_projgen") as native, \
             patch.object(cryrun, "find_emsdk_root", return_value=None):
            cryrun.cmd_cmake_gui(self.args)

        native.assert_not_called()
        self.assertTrue((self.code / "CMakeLists.txt").is_file())
        self.assertEqual(gui.call_args.args[0], [str(self.cmake_gui), "-S", str(self.code)])
        environment = gui.call_args.kwargs["env"]
        self.assertEqual(environment["CRYENGINE_DIR"], Path(cryrun.crypath.get_engine_path()).as_posix())
        self.assertEqual(environment["CRY_WEB_COOKED_RESOURCES"], (self.project / "Blank QA_package").as_posix())
        preset, = json.loads((self.code / "CMakePresets.json").read_bytes())["configurePresets"]
        self.assertEqual(preset["name"], "web-wasm64")
        self.assertEqual(preset["displayName"], "Web Wasm64 (Emscripten)")
        self.assertEqual(preset["binaryDir"], "${sourceDir}/../Builds/WebBuild")

    def test_project_without_presets_derives_the_generic_web_preset(self):
        preset_path = self.code / "CMakePresets.json"
        template_presets = json.loads(preset_path.read_bytes())
        preset_path.unlink()

        with patch.object(cryrun, "open_cmake_gui") as gui, patch.object(cryrun, "find_emsdk_root", return_value=None):
            cryrun.cmd_cmake_gui(self.args)

        gui.assert_called_once()
        self.assertEqual(json.loads(preset_path.read_bytes()), template_presets)

    def test_previous_web_resource_export_is_detected_with_a_native_solution(self):
        resources = self.project / "Builds/WebCooked"
        resources.mkdir(parents=True)
        (resources / "config.pak").touch()
        solution = self.project / cryrun.VS2026_SOLUTION_DIR
        solution.mkdir(parents=True)
        (solution / "CMakeCache.txt").write_text(
            f"CMAKE_GENERATOR:INTERNAL={cryrun.VS2026_GENERATOR}\n", encoding="utf-8")

        with patch.object(cryrun, "open_cmake_gui") as gui, patch.object(cryrun, "find_emsdk_root", return_value=None):
            cryrun.cmd_cmake_gui(self.args)

        source_path, build_path = gui.call_args.args
        self.assertEqual(Path(source_path), self.code)
        self.assertEqual(Path(build_path), solution)
        self.assertEqual(gui.call_args.kwargs["environment"]["CRY_WEB_COOKED_RESOURCES"], resources.as_posix())

    def test_opening_an_older_blank_with_user_presets_updates_its_generated_preamble(self):
        user_presets = (self.code / "CMakePresets.json").rename(self.code / "CMakeUserPresets.json")
        generic_label = b'"Web Wasm64 (Emscripten)"'
        legacy_preset = user_presets.read_bytes().replace(b'"web-wasm64"', b'"blank-web"').replace(generic_label, b'"Blank Web"')
        user_presets.write_bytes(legacy_preset)
        cmakelists = self.code / "CMakeLists.txt"
        minimum = b'cmake_minimum_required (VERSION 3.14)\r\n'
        original_body = (
            b'set(CRYENGINE_DIR "D:/engine" CACHE STRING "CRYENGINE root directory.")\r\n'
            b'set(TOOLS_CMAKE_DIR "${CRYENGINE_DIR}/Tools/CMake")\r\n'
            b'\r\n#BEGIN-CUSTOM\r\nset(MY_SETTING ON)\r\n#END-CUSTOM\r\n'
        )
        cmakelists.write_bytes(minimum + original_body)

        with patch.object(cryrun, "open_cmake_gui") as gui, patch.object(cryrun, "find_emsdk_root", return_value=None):
            cryrun.cmd_cmake_gui(self.args)
            cryrun.cmd_cmake_gui(self.args)

        self.assertEqual(gui.call_count, 2)
        self.assertEqual(cmakelists.read_bytes(),
                         minimum + b'project(Project LANGUAGES C CXX)\r\n\r\n' + original_body)
        self.assertEqual(user_presets.read_bytes(), legacy_preset.replace(b'"Blank Web"', generic_label))

    @unittest.skipUnless(sys.platform == "win32", "CryRun loads the Windows emsdk environment")
    def test_web_gui_activates_the_installed_sdk_then_loads_its_environment(self):
        engine = self.project.parent / "CryEngineCE"
        engine.mkdir()
        shutil.copyfile(Path(cryrun.crypath.get_engine_path()) / "CMakePresets.json", engine / "CMakePresets.json")
        sdk = engine.with_name("emsdk")
        compiler = sdk / "upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake"
        compiler.parent.mkdir(parents=True)
        compiler.touch()
        version = "releases-0123456789012345678901234567890123456789-64bit"
        (sdk / "upstream/.emsdk_version").write_text(version, encoding="ascii")
        (sdk / "emsdk.bat").write_text(
            f'@if not "%1 %2"=="activate sdk-{version}" exit /b 1\n'
            '@type nul >.emscripten\n@call .\\emsdk_env.bat\n', encoding="ascii")
        (sdk / "emsdk_env.bat").write_text(
            '@set "EMSDK=%CD%"\n@set "EMSDK_PYTHON=%CD%\\python.exe"\n', encoding="ascii")
        config = sdk / ".emscripten"
        stale_config = self.project / "missing.emscripten"
        os.environ["EM_CONFIG"] = str(stale_config)

        with patch.object(cryrun.crypath, "get_engine_path", return_value=str(engine)), \
             patch.object(cryrun, "open_cmake_gui") as gui:
            cryrun.cmd_cmake_gui(self.args)
            self.assertTrue(config.is_file())
            config.write_text("preserved", encoding="ascii")
            cryrun.cmd_cmake_gui(self.args)

        self.assertEqual(config.read_text(encoding="ascii"), "preserved")
        self.assertEqual(gui.call_count, 2)
        for launch in gui.call_args_list:
            environment = launch.kwargs["environment"]
            self.assertEqual(Path(environment["EMSDK"]), sdk)
            self.assertEqual(Path(environment["EMSDK_PYTHON"]), sdk / "python.exe")
            self.assertEqual(Path(environment["EM_CONFIG"]), config)
            self.assertEqual(environment["CRYENGINE_DIR"], engine.as_posix())
        self.assertNotIn("EMSDK", os.environ)
        self.assertEqual(os.environ["EM_CONFIG"], str(stale_config))


@unittest.skipUnless(sys.platform == "win32", "The Web toolchain activates Windows emsdk")
class WebEmsdkToolchainTests(unittest.TestCase):
    def test_configure_activates_emsdk_before_loading_the_compiler(self):
        cmake = shutil.which("cmake")
        if not cmake:
            self.skipTest("CMake is required to run the Web toolchain")

        with tempfile.TemporaryDirectory() as temp:
            qa = Path(temp)
            sdk = qa / "Test SDK"
            compiler = sdk / "upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake"
            compiler.parent.mkdir(parents=True)
            config = sdk / ".emscripten"
            compiler.write_text(
                f'if(NOT "$ENV{{EM_CONFIG}}" STREQUAL "{config.as_posix()}" OR NOT EXISTS "$ENV{{EM_CONFIG}}")\n'
                '    message(FATAL_ERROR "The emsdk configuration was not loaded")\n'
                'endif()\n', encoding="utf-8")
            version = "releases-0123456789012345678901234567890123456789-64bit"
            (sdk / "upstream/.emsdk_version").write_text(version + "\n", encoding="ascii")
            (sdk / "emsdk.bat").write_text(
                f'@if not "%1 %2"=="activate sdk-{version}" exit /b 1\n'
                '@type nul >.emscripten\n', encoding="ascii")

            engine = Path(cryrun.crypath.get_engine_path())
            toolchain = engine / "Tools/CMake/toolchain/web/Web-Emscripten.cmake"
            script = qa / "configure.cmake"
            script.write_text(
                f'set(CRY_EMSCRIPTEN_ROOT "{(sdk / "upstream/emscripten").as_posix()}")\n'
                f'include("{toolchain.as_posix()}")\n', encoding="utf-8")
            environment = os.environ.copy()
            environment["EM_CONFIG"] = str(qa / "missing.emscripten")

            # SDK activation is tested in script mode, which cannot set compiler or linker options.
            result = subprocess.run([cmake, "-DCRY_WEB_PHYSICS_THREAD=OFF", "-P", str(script)],
                                    env=environment, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT, universal_newlines=True, timeout=30)
            self.assertEqual(result.returncode, 0, result.stdout)
            self.assertTrue(config.is_file())


if __name__ == "__main__":
    unittest.main()

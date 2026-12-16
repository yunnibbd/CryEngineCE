"""Exercise the native DX11 package checks without requiring a GPU or FXC."""
import json
import sys
import tempfile
import unittest
from pathlib import Path
from zipfile import ZipFile
from zlib import crc32

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "CryVersionSelector"))
import build_gameui_shader_pak as lookup
import cryproject
import d3d11_shader_cache as cache
import release_project as release


class ShaderCacheTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.pak = self.root / "cook.pak"

    def write_fixture(self, placement_count=4):
        # Only the CPCK directories and CryFX checksums are used by the installer.
        entries = {}
        programs = {}
        for name in cache.DDGI_PROGRAMS:
            count = placement_count if "probeplacement" in name else 4
            offset = cache.PROGRAM_HEADER.size
            programs[name] = cache.PROGRAM_HEADER.pack(b"CPCK", 1, count, offset) + bytes(count * 16)
            key = crc32(name.encode("ascii"))
            entries[key] = (key, count, offset, 17, 0, 0)
        header = b"CPCK" + bytes(lookup.HEADER_SIZE - 4)
        with ZipFile(self.pak, "w") as out:
            out.writestr(cache.PREFIX + "lookupdata.bin",
                         header + lookup.encode_table(entries, lookup.SHADER_LOOKUP) + lookup.COUNT.pack(0))
            out.writestr(cache.PREFIX + "deferredshading.cfxb",
                         cache.EFFECT_HEADER.pack(b"FXB0", 17, 0, 0, 0, 0, 0, 23))
            for name, data in programs.items():
                out.writestr(name, data)
            out.writestr(cache.MANIFEST, json.dumps(dict(version=1, inputs="test", programs=len(entries),
                                                         variants=sum(row[1] for row in entries.values()))))

    def test_ddgi_requests_include_capture_and_display_paths(self):
        requests = cache.read_requests()
        for program in cache.DDGI_PROGRAMS:
            name = program.rsplit("/", 1)[1]
            flags = {("%_RT_SAMPLE3" in line, "%_RT_DECAL_TEXGEN_2D" in line)
                     for line in requests if line.lower().startswith("<2>" + name + "(")}
            self.assertEqual(flags, {(False, False), (False, True), (True, False), (True, True)}, name)

    def test_water_transition_includes_both_shader_stages(self):
        # A missing vertex shader also hides requests for the pixel shader on first load.
        requests = set(cache.read_requests())
        for program in ("WaterFogVolume@OceanOutofPS", "WaterFogVolume@WaterVolumeOutofPS"):
            self.assertIn("<2>" + program + "()(%_RT_FOG)(0)(0)(0)(0)(PS)", requests)
        self.assertIn("<2>WaterFogVolume@WaterVolumeOutofVS()()(0)(0)(0)(0)(VS)", requests)
        self.assertIn("<2>PostEffects@UnderwaterGodRaysVS()(%_RT_REVERSE_DEPTH)(0)(0)(0)(0)(VS)", requests)
        for program in ("UnderwaterGodRaysPS", "UnderwaterGodRaysFinalPS"):
            self.assertIn("<2>PostEffects@" + program + "()()(0)(0)(0)(0)(PS)", requests)

    def test_rejects_stale_inputs_and_incomplete_placement_program(self):
        self.write_fixture()
        self.assertEqual(cache.validate_cache(self.pak, "test", {"deferredshading.cfx": 23}), 16)
        with self.assertRaisesRegex(ValueError, "different shader inputs"):
            cache.validate_cache(self.pak, "old")
        with self.assertRaisesRegex(ValueError, "source checksum"):
            cache.validate_cache(self.pak, "test", {"deferredshading.cfx": 24})
        self.write_fixture(3)
        with self.assertRaisesRegex(ValueError, "Missing D3D11 DDGI variants"):
            cache.validate_cache(self.pak, "test")

    def test_install_preserves_other_backends_and_removes_shadowed_entries(self):
        self.write_fixture()
        for name in cache.SHADER_PAKS:
            with ZipFile(self.root / name, "w") as out:
                out.writestr("Shaders/Cache/D3D11/old", b"old")
                out.writestr("Shaders/Cache/Vulkan/keep", b"keep")
        cache.install_cache(self.root, self.pak, release.read_cry_pak_entry)
        for name in cache.SHADER_PAKS:
            with ZipFile(self.root / name) as pak:
                self.assertEqual(pak.read("Shaders/Cache/Vulkan/keep"), b"keep")
                self.assertNotIn("Shaders/Cache/D3D11/old", pak.namelist())
                self.assertEqual(cache.MANIFEST in pak.namelist(), name == "ShaderCache.pak")

    def test_only_windows_d3d11_gamesdk_builds_opt_in(self):
        project = cryproject.CryProject()
        shared = {"any": "CryGameSDK", "win_x64": ""}
        project.data["content"] = {"libs": [{"shared": shared}]}
        (self.root / "bin").mkdir()
        (self.root / "bin/CryRenderD3D11.dll").touch()
        for driver in ("DX11", "auto", "DX12", "VK", "WebGPU", "Metal"):
            project.data["console_variables"] = {"r_Driver": driver}
            self.assertEqual(release.uses_d3d11_game_sdk(project, self.root, "bin", "win_x64:Release"),
                             driver in ("DX11", "auto"), driver)
        project.data["console_variables"] = {}
        self.assertFalse(release.uses_d3d11_game_sdk(project, self.root, "bin", "linux_x64_gcc:Release"))
        shared["win_x64"] = "AnotherGame"
        self.assertFalse(release.uses_d3d11_game_sdk(project, self.root, "bin", "win_x64:Profile"))


if __name__ == "__main__":
    unittest.main()

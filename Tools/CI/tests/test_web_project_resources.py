import json
import hashlib
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from zipfile import ZIP_STORED, ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "CryVersionSelector"))
from web_package import configure_project_pak, filter_platform_shader_cache, prepare_standalone_resources, write_shader_pak
from web_project_resources import ProjectResources, filter_preload, limit_dds_mips, subset_chinese_font


class WebProjectResourcesTests(unittest.TestCase):
    def test_complete_cubemap_mips_are_kept_in_face_order(self):
        header = bytearray(148)
        header[:8] = b"DDS |\0\0\0"
        header[84:88] = b"DX10"
        header[124:128] = b"FYRC"
        struct.pack_into("<5I", header, 12, 16, 16, 0, 0, 3)
        struct.pack_into("<5I", header, 128, 71, 3, 4, 6, 0)
        faces = [bytes([face]) * 128 + bytes([face + 10]) * 32 + bytes([face + 20]) * 8 for face in range(6)]
        data = bytes(header) + b"".join(faces) + b"CExtCEnd"
        smaller = limit_dds_mips(data, 8)
        self.assertEqual(struct.unpack_from("<5I", smaller, 12), (8, 8, 0, 0, 2))
        self.assertEqual(smaller[116], 2)
        self.assertEqual(smaller[148:], b"".join(face[128:] for face in faces) + b"CExtCEnd")
        struct.pack_into("<I", header, 36, 0x200000)
        split = bytes(header) + b"".join(faces)
        self.assertEqual(limit_dds_mips(split, 8), split)

    def test_rc_split_cubemap_cap_keeps_the_selected_mips_and_discards_sidecars(self):
        texture = "engineassets/shading/probe_cm.dds"
        header = bytearray(148)
        header[:8] = b"DDS |\0\0\0"
        header[84:88] = b"DX10"
        header[124:128] = b"FYRC"
        struct.pack_into("<5I", header, 12, 32, 32, 0, 0, 5)
        struct.pack_into("<I", header, 36, 0x200011)
        struct.pack_into("<5I", header, 128, 71, 3, 4, 6, 0)
        retained = [bytes([face + 1]) * 128 for face in range(6)]
        persistent = [bytes([face + 7]) * 48 for face in range(6)]
        base = bytes(header) + b"".join(persistent) + b"CExtCEnd"
        self.assertEqual(limit_dds_mips(base, 16, lambda _: None), base)
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            paths = {"engine/engine.pak": root / "source.pak"}
            with ZipFile(paths["engine/engine.pak"], "w") as pak:
                pak.writestr(texture, base)
                pak.writestr(texture + ".1", b"".join(retained))
                pak.writestr(texture + ".2", b"\0" * (512 * 6))
            rules = ProjectResources({"enabledEffects": [], "engineTextureMaxDimension": {texture: 16}}, ())
            prepare_standalone_resources(paths, {}, root, False, {"engine/engine.pak"}, rules)
            with ZipFile(paths["engine/engine.pak"]) as pak:
                self.assertEqual(pak.namelist(), [texture])
                data = pak.read(texture)
        self.assertEqual(struct.unpack_from("<5I", data, 12), (16, 16, 0, 0, 4))
        self.assertEqual(struct.unpack_from("<I", data, 36)[0], 0x11)
        self.assertEqual(data[116], 4)
        self.assertEqual(data[148:], b"".join(a + b for a, b in zip(retained, persistent)) + b"CExtCEnd")

    def test_project_references_override_optional_texture_families(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            with ZipFile(root / "source.pak", "w") as pak:
                pak.writestr("EngineAssets/Materials/Shared.mtl",
                             '<Material Shader="Vegetation"><Texture File="%ENGINE%/EngineAssets/Textures/Rain/Used.tif"/></Material>')
                for texture in ("Rain/Used.dds", "Rain/Used.dds.3a", "Rain/Unused.dds", "Frozen/Frost.dds", "screenfrost_ddn.dds"):
                    pak.writestr("EngineAssets/Textures/" + texture, b"dds")
                pak.writestr("EngineAssets/defaulttextures.xml",
                             '<textures><entry nomips="1">%ENGINE%/EngineAssets/Textures/Rain/Used.dds</entry>'
                             '<entry>%ENGINE%/EngineAssets/Textures/Rain/Unused.dds</entry></textures>')
                pak.writestr("GameUI/GameSDKArt/Icon.dds", b"icon")
                pak.writestr("GameUI/GameSDKArt/Other.dds", b"other")
            rules = ProjectResources({"enabledEffects": ["snow"], "keepEngineAssets": ["GameUI/GameSDKArt/Icon.dds"]},
                                     {"%engine%/engineassets/materials/shared.mtl"})
            paths = {"engine/engine.pak": root / "source.pak"}
            prepare_standalone_resources(paths, {}, root, False, {"engine/engine.pak"}, rules)
            with ZipFile(paths["engine/engine.pak"]) as pak:
                self.assertEqual(set(pak.namelist()), {
                    "engineassets/materials/shared.mtl", "engineassets/textures/rain/used.dds",
                    "engineassets/textures/rain/used.dds.3a", "engineassets/textures/frozen/frost.dds",
                    "engineassets/defaulttextures.xml", "gameui/gamesdkart/icon.dds"})
                self.assertEqual(pak.getinfo("engineassets/textures/rain/used.dds.3a").compress_type, ZIP_STORED)
                preload = pak.read("engineassets/defaulttextures.xml")
                self.assertIn(b'nomips="1"', preload)
                self.assertNotIn(b"Unused", preload)
            self.assertNotIn("vegetation", rules.unused_shaders)
            self.assertIn("humanskin", rules.unused_shaders)
            self.assertNotIn("r_Snow", rules.cvars)
            self.assertEqual(rules.cvars["r_Rain"], "0")

    def test_film_grain_and_rc_texture_selection(self):
        grain = "engineassets/screenspace/film_grain.dds"
        compiling = "engineassets/texturemsg/texturecompiling_cm.dds"
        missing = "engineassets/texturemsg/notfound_cm.dds"
        options = {"enabledEffects": []}
        with tempfile.TemporaryFile() as archive, ZipFile(archive, "w") as pak:
            for name in (grain, compiling, compiling + ".4", missing):
                pak.writestr(name, b"dds")
            legacy = ProjectResources(options, ())
            self.assertNotIn("r_WebFilmGrain", legacy.cvars)
            self.assertEqual(legacy.omitted_textures(pak), set())

            options["filmGrain"] = False
            options["omitEngineTextures"] = ["engineassets/texturemsg/texturecompiling*.dds"]
            disabled = ProjectResources(options, ())
            self.assertEqual(disabled.cvars["r_WebFilmGrain"], "0")
            self.assertEqual(disabled.omitted_textures(pak), {grain, compiling})
            self.assertEqual(ProjectResources(options, (grain, compiling)).omitted_textures(pak), set())

            options["filmGrain"] = True
            enabled = ProjectResources(options, ())
            self.assertEqual(enabled.cvars["r_WebFilmGrain"], "1")
            self.assertEqual(enabled.omitted_textures(pak), {compiling})
            with self.assertRaisesRegex(ValueError, "filmGrain must be a boolean"):
                ProjectResources(dict(options, filmGrain="off"), ())

    def test_optional_light_patterns_and_screen_droplets(self):
        textures = "engineassets/textures/"
        area = textures + "lights/white_disk_areatex.dds"
        used = textures + "lights/used.dds"
        unused = textures + "lights/unused.dds"
        drops = textures + "water_droplets.dds"
        snow = textures + "perlinnoisederivatives.dds"
        options = {"enabledEffects": []}
        with tempfile.TemporaryFile() as archive, ZipFile(archive, "w") as pak:
            for name in (used, used + ".5a", area, unused, drops, snow, snow + ".4"):
                pak.writestr(name, b"texture")
            self.assertEqual(ProjectResources(options, ()).omitted_textures(pak), {snow})

            options["disabledEffects"] = ["lightPatterns", "screenDroplets"]
            project = ProjectResources(options, ())
            project.inspect("level.xml", b'<Light ProjectorTexture="Textures/lights/used.tif"/>')
            self.assertEqual(project.omitted_textures(pak), {unused, drops, snow})
            self.assertEqual(project.cvars["r_WebScreenDroplets"], "0")
            self.assertNotIn("r_WebWater", project.cvars)

    def test_project_shader_variants_preserve_unrestricted_families(self):
        lit = "Illum/BasePS/(rt0)"
        additional = "Illum/BasePS/(rt1)"
        common = "Common/BaseVS/(rt0)"
        droplets = "PostEffectsGame/WaterDropletsPS/(rt0)"
        water = "Water/WaterPS/(rt0)"
        options = {"enabledEffects": [], "disabledEffects": ["screenDroplets", "water"],
                   "shaderVariants": {"Illum": [lit.lower()]}}
        project = ProjectResources(options, ("%ENGINE%/shaders/hwscripts/cryfx/water.cfx",))
        library = dict.fromkeys((lit, additional, common, droplets, water))
        self.assertEqual(set(project.select_shaders(library)), {lit, common})
        self.assertEqual(project.cvars["r_WebWater"], "0")
        self.assertEqual(project.cvars["e_WaterOceanBottom"], "0")
        del library[lit]
        with self.assertRaisesRegex(ValueError, "Uncooked WebGPU shader variants"):
            project.select_shaders(library)

    def test_display_upscale_survives_project_shader_filter(self):
        suffix = "/(rt0)(md0)(mdv0)(gl0)(pss0)"
        resolve, vertex, upscale, other = ["PostAA/" + name + suffix for name in
                                           ("PostAA_PS", "BaseVS", "UpscaleImagePS", "DebugPS")]
        project = ProjectResources({"enabledEffects": [], "shaderVariants": {"PostAA": [resolve]}}, ())
        library = dict.fromkeys((resolve, vertex, upscale, other))
        self.assertEqual(set(project.select_shaders(library)), {resolve, vertex, upscale})

    def test_binary_texture_preload_reuses_original_entries_and_attributes(self):
        strings = b"textures\0entry\0drop.dds\0keep.dds\0nomips\0" + b"1\0"
        def node(tag, text, attrs, children, parent, attr, first):
            return struct.pack("<IIHHIII4x", tag, text, attrs, children, parent, attr, first)
        nodes = node(0, 8, 0, 2, 0xffffffff, 0, 0) + node(9, 15, 0, 0, 0, 0, 2) + node(9, 24, 1, 0, 0, 0, 2)
        children = struct.pack("<II", 1, 2)
        attrs = struct.pack("<II", strings.index(b"nomips"), strings.index(b"1"))
        start = 44 + len(nodes)
        pool = start + len(children) + len(attrs)
        header = struct.pack("<8s9I", b"CryXmlB\0", pool + len(strings), 44, 3, start + len(children), 1,
                             start, 2, pool, len(strings))
        data = header + nodes + children + attrs + strings
        result = filter_preload(data, {"drop.dds"})
        self.assertEqual(struct.unpack_from("<H", result, 44 + 10)[0], 1)
        self.assertEqual(struct.unpack_from("<I", result, start)[0], 2)
        self.assertEqual(result[start + len(children):], data[start + len(children):])
        with self.assertRaisesRegex(ValueError, "Invalid CryXmlB"):
            filter_preload(data[:-3], {"drop.dds"})

    def test_platform_cache_preserves_unknown_and_web_entries(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            cache = "Engine/ShadersBin.pak"
            for mixed in (False, True):
                with ZipFile(root / "source.pak", "w") as pak:
                    pak.writestr("Shaders/Cache/D3D11/test.cfxb", b"desktop")
                    if mixed:
                        pak.writestr("Shaders/Cache/WebGPU/test.cfxb", b"web")
                        pak.writestr("other.bin", b"unknown")
                paths = {cache: root / "source.pak"}
                groups = {"menu": {"assets": [cache]}, "level": {"assets": [cache, "level.pak"]}}
                stored = {cache}
                filter_platform_shader_cache(paths, groups, stored, root)
                if mixed:
                    with ZipFile(paths[cache]) as pak:
                        self.assertEqual(set(pak.namelist()), {"shaders/cache/webgpu/test.cfxb", "other.bin"})
                else:
                    self.assertFalse(paths)
                    self.assertFalse(stored)
                    self.assertEqual(groups["menu"]["assets"], [])
                    self.assertEqual(groups["level"]["assets"], ["level.pak"])

    def test_localized_characters_and_project_configuration(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            with ZipFile(root / "cn.pak", "w") as pak:
                pak.writestr("messages.json", '{"play":"\\u73a9"}')
                pak.writestr("screen.uicanvas", '<Canvas text="&#x6e38;"/>')
            rules = ProjectResources({"enabledEffects": [], "fontCharacters": "戏"}, [])
            rules.inspect_project({"assets/localization/chinese.pak": root / "cn.pak"})
            self.assertTrue(set("玩游戏").issubset(rules.characters))
            with ZipFile(root / "config.pak", "w") as pak:
                pak.writestr("game.cryproject", json.dumps({"console_variables": {"r_rain": "2", "other": "3"}}))
            configure_project_pak(root / "config.pak", root / "release.pak", {}, rules.cvars)
            with ZipFile(root / "release.pak") as pak:
                cvars = json.loads(pak.read("game.cryproject"))["console_variables"]
                self.assertEqual(cvars["other"], "3")
                self.assertEqual(cvars["r_rain"], "0")
                self.assertNotIn("r_Rain", cvars)
            with self.assertRaisesRegex(ValueError, "Unknown Web effects"):
                ProjectResources({"enabledEffects": ["snwo"]}, [])

    def test_shader_selection_keeps_shared_interfaces(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            def blob(data, suffix):
                name = hashlib.sha256(data).hexdigest() + suffix
                (root / name).write_bytes(data)
                return name
            interface = blob(b"common interface", ".sif")
            shaders = {name: {"file": blob(name.encode(), ".wgsl"), "interface": interface,
                              "stage": "fragment", "entry": "main"} for name in ("Illum/main", "Eye/main")}
            (root / "shaders.json").write_text(json.dumps({"version": 1, "effects": "webshaders.pak", "shaders": shaders}))
            with ZipFile(root / "webshaders.pak", "w") as pak:
                pak.writestr("shaders/cache/webgpu/illum.cfxb", b"effect")
            write_shader_pak(root, root / "webshaders.pak", root / "lib.pak", ProjectResources({"enabledEffects": []}, []))
            with ZipFile(root / "lib.pak") as pak:
                index = json.loads(pak.read("shaders/webgpu/shaders.json"))
                self.assertEqual(set(index["shaders"]), {"Illum/main"})
                self.assertEqual(set(pak.namelist()), {"shaders/webgpu/" + n for n in
                                 ("shaders.json", interface, shaders["Illum/main"]["file"])})

    def test_subset_font_preserves_project_glyphs(self):
        try:
            from fontTools.ttLib import TTFont
        except ImportError:
            self.skipTest("project-text requires fontTools")
        source = Path(__file__).resolve().parents[3] / "Engine/Fonts/NotoSansSC-Regular.ttf"
        with tempfile.TemporaryDirectory() as directory:
            dest = Path(directory) / "subset.ttf"
            subset_chinese_font(source, dest, set("游戏"))
            with TTFont(dest) as font:
                self.assertTrue(set(map(ord, "游戏")).issubset(font.getBestCmap()))
                self.assertNotIn(ord("雪"), font.getBestCmap())
            self.assertLess(dest.stat().st_size, source.stat().st_size)
            with self.assertRaisesRegex(ValueError, "No Chinese text"):
                subset_chinese_font(source, dest, set("Play"))

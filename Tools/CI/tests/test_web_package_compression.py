import gzip
import hashlib
from io import BytesIO
import json
import re
import sys
import tempfile
import unittest
import zlib
from pathlib import Path
from unittest.mock import patch
from zipfile import ZIP_DEFLATED, ZIP_STORED, ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "CryVersionSelector"))
from metal_shader_compile import write_metal_shader_cache
from release_project import copy_engine_assets
from web_package import (add_cooked_gamesdk_files, prepare_sandbox_dependencies, publish_web, write_launcher,
                         write_deployment_config)
from web_shader_compile import write_shader_cache


def shader_fixture(root, permutations=("first", "second")):
    library = root / "shaders"
    library.mkdir()
    wgsl, sif = b"@compute @workgroup_size(1) fn main() {}", bytes.fromhex("03022307") + bytes(16)
    shader = {"entry": "main", "stage": "compute"}
    for field, ext, payload in (("file", "wgsl", wgsl), ("interface", "sif", sif)):
        filename = hashlib.sha256(payload).hexdigest() + "." + ext
        (library / filename).write_bytes(payload)
        shader[field] = filename
    (library / "shaders.json").write_text(json.dumps({"version": 1, "effects": "webshaders.pak",
        "shaders": dict.fromkeys(permutations, shader)}), encoding="utf-8")
    with ZipFile(library / "webshaders.pak", "w") as pak:
        pak.writestr("shaders/cache/webgpu/test.cfxb", b"FXB0" + bytes(8) + b"\x1c\0\0\0" * 2 + bytes(8))
    return library


class WebCompressionTests(unittest.TestCase):
    def test_sandbox_installs_missing_brotli_with_packaging_python(self):
        for compression in ("brotli", "brotli-11"):
            with self.subTest(compression=compression), \
                 patch("web_package.import_module", side_effect=ModuleNotFoundError(name="brotli")), \
                 patch("web_package.subprocess.run") as pip:
                prepare_sandbox_dependencies(compression, "auto", {})
                pip.assert_called_once_with([sys.executable, "-m", "pip", "install", "--no-input", "Brotli"], check=True)

    def test_sandbox_skips_install_for_builtin_compression_or_existing_brotli(self):
        with patch("web_package.import_module") as load, patch("web_package.subprocess.run") as pip:
            prepare_sandbox_dependencies("none", "auto", {})
            prepare_sandbox_dependencies("gzip", "auto", {})
            load.assert_not_called()
            prepare_sandbox_dependencies("brotli", "auto", {})
            load.assert_called_once_with("brotli")
            pip.assert_not_called()

    def test_sandbox_installs_fonttools_for_declared_fonts_and_legacy_subsets(self):
        for profile, layout in (("full", {"fontResources": [{"path": "fonts/full.ttf"}]}), ("project-text", {})):
            with self.subTest(profile=profile), \
                 patch("web_package.import_module", side_effect=ModuleNotFoundError(name="fontTools")), \
                 patch("web_package.subprocess.run") as pip:
                prepare_sandbox_dependencies("gzip", profile, layout)
                pip.assert_called_once_with([sys.executable, "-m", "pip", "install", "--no-input", "fonttools"], check=True)

    def test_sandbox_checks_fonttools_only_when_processing_fonts(self):
        with patch("web_package.import_module") as load, patch("web_package.subprocess.run") as pip:
            prepare_sandbox_dependencies("none", "standalone-on-demand", {})
            prepare_sandbox_dependencies("none", "project-text", {"fontResources": []})
            load.assert_not_called()
            prepare_sandbox_dependencies("none", "auto", {"fontResources": [{"path": "fonts/full.ttf"}]})
            load.assert_called_once_with("fontTools")
            pip.assert_not_called()

    def test_project_report_and_lossless_shader_repacking(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            engine = root / "cooked/engine"
            engine.mkdir(parents=True)
            launcher = root / "GameLauncher.html"
            for name in (launcher.name, "GameLauncher.wasm", "GameLauncher.js", "AssetWorker.js"):
                (root / name).write_bytes(name.encode())
            texture = "engineassets/textures/lights/unused.dds"
            with ZipFile(engine / "engine.pak", "w") as pak:
                pak.writestr(texture, b"light pixels")
            with ZipFile(engine / "Shaders.pak", "w", ZIP_DEFLATED) as pak:
                pak.writestr("Shaders/Test.cfx", b"CryFX source" * 250)
            with ZipFile(engine.parent / "config.pak", "w") as pak:
                pak.writestr("game.cryproject", "{}")
            library = shader_fixture(root)
            effects = library / "webshaders.pak"
            token_name = "shaders/cache/webgpu/test.cfxb"
            with ZipFile(effects) as pak:
                token = pak.read(token_name)
            with ZipFile(effects, "w", ZIP_DEFLATED) as pak:
                pak.writestr(token_name, token)
            layout = root / "layout.json"
            layout.write_text(json.dumps({"version": 1, "startup": "boot", "projectType": "standalone",
                "groups": {"boot": {"assets": ["config.pak", "engine/engine.pak", "engine/Shaders.pak"]}},
                "projectResources": {"enabledEffects": [], "disabledEffects": ["lightPatterns"]}}))
            site = root / "WebPackage"
            publish_web(launcher, engine.parent, layout, site, 1048576, library,
                        compression="gzip", resource_profile="project")
            report = json.loads((root / "WebPackage.resources.json").read_bytes())
            self.assertEqual(report["engineTextures"][0], {
                "path": texture, "cookedBytes": 12, "packagedBytes": 0, "reason": "disabled effect (lightPatterns)"})
            manifest_bytes = gzip.decompress((site / "packages.json.gz").read_bytes())
            self.assertEqual(report["manifestSha256"], hashlib.sha256(manifest_bytes).hexdigest())
            files = json.loads(manifest_bytes)["files"]
            for archive, member, original in (("engine/Shaders.pak", "shaders/test.cfx", b"CryFX source" * 250),
                                              ("Engine/webshaders.pak", token_name, token)):
                piece = files[archive]["chunks"][0]
                compressed = "httpBytes" in piece
                encoded = (site / "assets" / (piece["sha256"] + (".gz" if compressed else ""))).read_bytes()
                self.assertEqual(report["files"][archive]["transferBytes"], len(encoded))
                with ZipFile(BytesIO(gzip.decompress(encoded) if compressed else encoded)) as pak:
                    self.assertEqual(pak.getinfo(member).compress_type, ZIP_STORED)
                    self.assertEqual(pak.read(member), original)

    def test_manifest_update_keeps_unchanged_runtime_urls(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            launcher = root / "GameLauncher.html"
            launcher.write_text('<meta name=cry-web-package content=1>'
                                '<script>var Module={};</script><script async src=GameLauncher.js></script>', encoding="utf-8")
            (root / "GameLauncher.js").write_bytes(b"javascript")
            (root / "GameLauncher.wasm").write_bytes(b"wasm")
            (root / "AssetWorker.js").write_bytes(b"worker")
            packages = []
            for index in range(2):
                out = root / f"site{index}"
                out.mkdir()
                manifest = json.dumps({"version": 1, "build": index}).encode()
                write_launcher(launcher, out, ".gz", gzip.compress, manifest)
                write_deployment_config(out, ".gz")
                html = (out / "index.html").read_text(encoding="utf-8")
                references = set(re.findall(r"assets/[0-9a-f]{64}\.(?:js|wasm|json)\b", html))
                self.assertEqual(len(references), 4)
                self.assertEqual(gzip.decompress((out / "packages.json.gz").read_bytes()), manifest)
                for name in references:
                    body = gzip.decompress((out / (name + ".gz")).read_bytes())
                    self.assertEqual(Path(name).stem, hashlib.sha256(body).hexdigest())
                config = (out / ".htaccess").read_text(encoding="ascii")
                self.assertIn('max-age=31536000, immutable', config)
                self.assertIn('Cache-Control "no-cache"', config)
                packages.append(references)
            self.assertEqual(len(packages[0] & packages[1]), 3)

    def test_versioned_package_shares_manifest_and_keeps_runtime_pairs(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            launcher = root / "GameLauncher.html"
            launcher.write_text('<meta name=cry-web-package content=1>'
                                '<script>var Module={};</script><script async src=GameLauncher.js></script>', encoding="utf-8")
            fallback = root / "GameLauncher-wasm32.html"
            fallback.touch()
            files = {
                "GameLauncher.js": b"wasm64 javascript",
                "GameLauncher.wasm": b"wasm64 binary",
                "GameLauncher-wasm32.js": b"wasm32 javascript",
                "GameLauncher-wasm32.wasm": b"wasm32 binary",
                "AssetWorker.js": b"shared worker",
            }
            for name, data in files.items():
                (root / name).write_bytes(data)
            output = root / "site"
            output.mkdir()
            manifest = b'{"version":1}'
            write_launcher(launcher, output, ".gz", gzip.compress, manifest, fallback)
            html = (output / "index.html").read_text(encoding="utf-8")
            self.assertNotIn("<script async src=", html)
            runtimes = json.loads(re.search(r"\}\)\((\{[^\n]+\})\);</script>", html)[1])
            for runtime, stem in (("wasm64", launcher.stem), ("wasm32", fallback.stem)):
                self.assertEqual(runtimes[runtime]["wasmName"], stem + ".wasm")
                for field, extension in (("script", ".js"), ("wasm", ".wasm")):
                    asset = output / (runtimes[runtime][field] + ".gz")
                    self.assertEqual(gzip.decompress(asset.read_bytes()), files[stem + extension])
            shared = [
                gzip.decompress(path.read_bytes()) for path in (output / "assets").iterdir()
                if path.name.endswith(".json.gz") or path.stem.endswith(".js")
            ]
            self.assertEqual(shared.count(manifest), 1)
            self.assertEqual(shared.count(files["AssetWorker.js"]), 1)

    def check_package(self, mode, suffix, decode):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            launcher = root / "GameLauncher.html"
            launcher.write_bytes(b"<html></html>")
            for name in ("GameLauncher.js", "GameLauncher.wasm", "AssetWorker.js"):
                (root / name).write_bytes(name.encode() * 128)
            resources = root / "resources"
            resources.mkdir()
            block = b"shared startup resource" * 2048
            for name, data in (("first.pak", block), ("second.pak", block), ("small.pak", b"x")):
                (resources / name).write_bytes(data)
            layout = root / "layout.json"
            layout.write_text(json.dumps({"version": 1, "startup": "boot", "groups": {
                "boot": {"assets": ["first.pak", "second.pak", "small.pak"]}
            }}), encoding="utf-8")
            output = root / "site"
            library = shader_fixture(root)
            with patch("web_package.ENGINE_SHADER_LIBRARY", root / "missing"), self.assertRaisesRegex(ValueError, "cooked shader index"):
                publish_web(launcher, resources, layout, output, 1024 * 1024, compression=mode)
            if mode == "none":
                cooked = resources / "Engine" / "Shaders" / "WebGPU"
                cooked.parent.mkdir(parents=True)
                library.rename(cooked)
                library = None
            publish_web(launcher, resources, layout, output, 1024 * 1024, library, compression=mode)

            self.assertEqual((output / "index.html").read_bytes(), launcher.read_bytes())
            for name in ("GameLauncher.js", "GameLauncher.wasm", "AssetWorker.js"):
                self.assertEqual(decode((output / (name + suffix)).read_bytes()), (root / name).read_bytes())
                if suffix:
                    self.assertFalse((output / name).exists())
            manifest = json.loads(decode((output / ("packages.json" + suffix)).read_bytes()))
            self.assertEqual(manifest["residentBudget"], 512 * 1024 * 1024)
            shader_bytes = sum(manifest["files"][name]["bytes"] for name in ("Engine/webgpulibrary.pak", "Engine/webshaders.pak"))
            self.assertEqual(manifest["startupBytes"], 2 * len(block) + 1 + shader_bytes)
            assets = output / "assets"
            self.assertEqual(len(list(assets.iterdir())), 4)
            self.assertEqual(manifest["startupTransferBytes"], sum(f.stat().st_size for f in assets.iterdir()))
            chunk, = manifest["files"]["first.pak"]["chunks"]
            payload = (assets / (chunk["sha256"] + suffix)).read_bytes()
            # The worker hashes what fetch delivers, before any legacy Deflate decoding.
            delivered = decode(payload)
            self.assertEqual(hashlib.sha256(delivered).hexdigest(), chunk["sha256"])
            if suffix:
                self.assertNotIn("codec", chunk)
                self.assertNotIn("transferBytes", chunk)
                self.assertEqual(chunk["httpBytes"], len(payload))
                self.assertEqual(delivered, block)
            else:
                self.assertEqual(chunk["codec"], "deflate")
                self.assertEqual(zlib.decompress(delivered), block)
            small, = manifest["files"]["small.pak"]["chunks"]
            self.assertEqual((assets / small["sha256"]).read_bytes(), b"x")

    def test_original_worker_format(self):
        self.check_package("none", "", lambda data: data)

    def test_gzip_http_format(self):
        self.check_package("gzip", ".gz", gzip.decompress)

    def test_brotli_http_format(self):
        try:
            import brotli
        except ImportError:
            self.skipTest("Brotli encoder is optional")
        self.check_package("brotli", ".br", brotli.decompress)
        self.check_package("brotli-11", ".br", brotli.decompress)

    def test_shader_library_integrity_and_deduplication(self):
        from web_package import write_shader_pak
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            library = shader_fixture(root)
            dest = root / "modules.pak"
            write_shader_pak(library, library / "webshaders.pak", dest)
            with ZipFile(dest) as pak:
                self.assertEqual(len(pak.namelist()), 3)
            module, = library.glob("*.wgsl")
            module.write_bytes(b"changed")
            with self.assertRaisesRegex(ValueError, "Corrupt"):
                write_shader_pak(library, library / "webshaders.pak", dest)
            (library / "shaders.json").write_text('{"version":1,"effects":"webshaders.pak","shaders":{}}')
            with self.assertRaisesRegex(ValueError, "Empty"):
                write_shader_pak(library, library / "webshaders.pak", dest)

    def test_blank_inherits_cooked_paks_and_engine_shaders(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            cooked = root / "cooked"
            launcher = root / "GameLauncher.html"
            for name in (launcher.name, "GameLauncher.js", "GameLauncher.wasm", "AssetWorker.js"):
                (root / name).write_bytes(name.encode())
            pak_entries = {
                "config.pak": {"game.cryproject": '{"require":{"plugins":[{"path":"bin/win_x64/Game.dll"}]}}'},
                "engine/engine.pak": {"default.xml": "engine resource"},
                "engine/Shaders.pak": {"Shaders/Illum.ext": "shader source"},
                "assets/Data.pak": {"scripts/test.lua": "project resource"},
                "assets/levels/example/level.pak": {"LevelInfo.xml": "<level/>"},
            }
            for name, entries in pak_entries.items():
                path = cooked / name
                path.parent.mkdir(parents=True, exist_ok=True)
                with ZipFile(path, "w") as pak:
                    for member, content in entries.items():
                        pak.writestr(member, content)

            library = shader_fixture(root, ("GpuParticles/UpdateCS/(rt0)(md0)(mdv0)(gl0)(pss0)",))
            engine_library = root / "WebGPU/ShaderCache.pak"
            write_shader_cache(library, engine_library)
            with ZipFile(engine_library) as cache:
                self.assertIn("shaders/cache/webgpu/cgcshaders/GpuParticles@UpdateCS.wgsl", cache.namelist())
                self.assertIn("shaders/cache/webgpu/cgcshaders/GpuParticles@UpdateCS.sif", cache.namelist())
            template = Path(__file__).resolve().parents[3] / "Templates/cpp/Blank/WebPackage.json"
            layout = json.loads(template.read_bytes())
            layout.pop("fontResources")
            layout_file = root / "WebPackage.json"
            site = root / "site"

            def published_pak(manifest, name):
                data = bytearray()
                for chunk in manifest["files"][name]["chunks"]:
                    payload = (site / "assets" / chunk["sha256"]).read_bytes()
                    data.extend(zlib.decompress(payload) if chunk.get("codec") == "deflate" else payload)
                return ZipFile(BytesIO(data))

            for legacy in (False, True):
                with self.subTest(legacy=legacy), patch("web_package.ENGINE_SHADER_LIBRARY", engine_library):
                    if legacy:
                        startup = layout["groups"]["startup"]
                        startup.pop("pakDirectories")
                        startup["assets"] += ["engine/shadersbin.pak", "assets/example.pak"]
                        example = layout["groups"]["example"]
                        example["assets"] += example.pop("optionalAssets")
                    layout_file.write_text(json.dumps(layout), encoding="utf-8")
                    publish_web(launcher, cooked, layout_file, site, 1048576,
                                linked_modules=["CryDefaultEntities", "CrySchematyc", "Game"])
                    manifest = json.loads((site / "packages.json").read_bytes())
                    self.assertIn("assets/Data.pak", manifest["groups"]["startup"]["assets"])
                    self.assertEqual(manifest["groups"]["example"]["assets"], ["assets/levels/example/level.pak"])
                    with published_pak(manifest, "config.pak") as pak:
                        config = json.loads(pak.read("game.cryproject"))
                        self.assertEqual(config["require"]["plugins"], [{"path": "Blank"}])
                    with published_pak(manifest, "Engine/webgpulibrary.pak") as pak:
                        index = json.loads(pak.read("shaders/webgpu/shaders.json"))
                        self.assertNotIn("sourceFiles", index)
                        shader = next(iter(index["shaders"].values()))
                        self.assertIn("shaders/webgpu/" + shader["file"], pak.namelist())

    def test_metal_shader_cache_preserves_named_modules_and_tokens(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            index = root / "shaders.json"
            shader = {"file": "AuxGeomVS.metallib", "interface": "AuxGeomVS.sif", "entry": "AuxGeomVS", "stage": "vertex"}
            (root / shader["file"]).write_bytes(b"native Metal library")
            (root / shader["interface"]).write_bytes(b"shader interface")
            index.write_text(json.dumps({"version": 1, "effects": "metalshaders.pak",
                                         "shaders": {"AuxGeom/AuxGeomVS/(rt0)": shader}}), encoding="utf-8")
            effect = "shaders/cache/metal/auxgeom.cfxb"
            with ZipFile(root / "metalshaders.pak", "w") as tokens:
                tokens.writestr(effect, b"cooked CryFX tokens")

            destination = root / "ShaderCache.pak"
            write_metal_shader_cache(index, destination)
            with ZipFile(destination) as cache:
                self.assertEqual(cache.read(effect), b"cooked CryFX tokens")
                cached_shader = json.loads(cache.read("shaders/cache/metal/shaders.json"))["shaders"]["AuxGeom/AuxGeomVS/(rt0)"]
                self.assertEqual(cached_shader["file"], "cgvshaders/AuxGeomVS.metallib")
                self.assertEqual(cached_shader["interface"], "cgvshaders/AuxGeomVS.sif")
                self.assertEqual(cache.read("shaders/cache/metal/" + cached_shader["file"]), b"native Metal library")
                self.assertEqual(cache.read("shaders/cache/metal/" + cached_shader["interface"]), b"shader interface")
                self.assertEqual(cache.getinfo("shaders/cache/metal/" + cached_shader["file"]).compress_type, ZIP_STORED)

    def test_native_engine_package_keeps_desktop_shader_cache(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            engine = root / "engine"
            for backend in ("Metal", "WebGPU"):
                path = engine / "Shaders" / backend / "ShaderCache.pak"
                path.parent.mkdir(parents=True)
                path.write_bytes(b"backend-specific shader cache")
            with ZipFile(engine / "ShaderCache.pak", "w") as native:
                native.writestr("shaders/cache/d3d11/test.cfxb", b"cooked CryFX")
            output = root / "package"
            copy_engine_assets(str(root), str(output))
            files = list((output / "engine").rglob("*.pak"))
            self.assertEqual(files, [output / "engine/ShaderCache.pak"])

    def test_preserve_additional_gamesdk_paks(self):
        with tempfile.TemporaryDirectory() as directory, patch("web_package.CHUNK_SIZE", 64):
            root = Path(directory)
            game = root / "gamesdk"
            game.mkdir()
            with ZipFile(game / "encoded.pak", "w", ZIP_DEFLATED) as pak:
                pak.writestr("model.cgf", b"model" * 100)
            with ZipFile(game / "stored.pak", "w") as pak:
                pak.writestr("effect.xml", b"effect" * 100)
            (game / "opaque.pak").write_bytes(b"opaque cooked data" * 100)
            paths = {}
            encoded = add_cooked_gamesdk_files(root, paths, set())
            self.assertEqual(encoded, {"gamesdk/encoded.pak"})
            self.assertEqual(set(paths), {"gamesdk/encoded.pak", "gamesdk/stored.pak", "gamesdk/opaque.pak"})

    def test_project_resources_and_font_delivery(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            engine = root / "cooked" / "engine"
            engine.mkdir(parents=True)
            for name in ("GameLauncher.html", "GameLauncher.js", "AssetWorker.js", "GameLauncher.wasm"):
                (root / name).write_bytes(name.encode())
            font = b"test fallback font" * 2048
            with ZipFile(engine / "engine.pak", "w") as pak:
                for name in ("GameUI/GameSDK/Hud.uicanvas", "GameUI/GameSDKArt/Compass.dds", "GameUI/GameSDK.uicanvas",
                             "GameUI/Menu.uistyle", "GameUI/MenuButton.uiwidget", "Fonts/NotoSans-Regular.ttf"):
                    pak.writestr(name, name)
                pak.writestr("Fonts/NotoSansSC-Regular.ttf", font)
            layout = {"version": 1, "startup": "boot", "groups": {"boot": {"assets": ["engine/engine.pak"]}}}
            library = shader_fixture(root)
            def publish(name, profile="auto", budget=None, linked_modules=None):
                (root / "layout.json").write_text(json.dumps(layout), encoding="utf-8")
                site = root / name
                startup_budget = 1048576 if budget is None else budget
                publish_web(root / "GameLauncher.html", engine.parent, root / "layout.json", site,
                            startup_budget, library, resident_budget=budget, resource_profile=profile, linked_modules=linked_modules)
                return site, json.loads((site / "packages.json").read_bytes())
            def payload(site, entry):
                blocks = []
                for chunk in entry["chunks"]:
                    data = (site / "assets" / chunk["sha256"]).read_bytes()
                    blocks.append(zlib.decompress(data) if chunk.get("codec") == "deflate" else data)
                return b"".join(blocks)

            for profile in ("auto", "standalone-on-demand", "full"):
                site, manifest = publish(profile, profile)
                self.assertEqual(manifest.get("cacheChunks", False), profile == "full")
                data = payload(site, manifest["files"]["engine/engine.pak"])
                with ZipFile(BytesIO(data)) as pak:
                    names = [n.lower() for n in pak.namelist()]
                self.assertIn("gameui/menubutton.uiwidget", names)
                self.assertEqual("gameui/gamesdkart/compass.dds" in names, profile == "full")
                self.assertEqual("fonts/notosanssc-regular.ttf" in names, profile != "standalone-on-demand")
                if profile == "standalone-on-demand":
                    path = manifest["onDemandChineseFont"]
                    self.assertEqual(payload(site, manifest["files"][path]), font)
                    self.assertNotIn(path, manifest["groups"]["boot"]["assets"])
                    self.assertEqual(manifest["startupBytes"], sum(manifest["files"][n]["bytes"] for n in manifest["groups"]["boot"]["assets"]))
                    with self.assertRaisesRegex(ValueError, "resident"):
                        publish("too-small", profile, manifest["startupBytes"] + len(font) - 1)
                else:
                    self.assertNotIn("onDemandChineseFont", manifest)
            layout["requiredModules"] = ["CrySchematyc", "CryDefaultEntities"]
            with self.assertRaisesRegex(ValueError, "missing required modules: CrySchematyc"):
                publish("missing-module", linked_modules=["CryDefaultEntities"])
            publish("with-modules", linked_modules=["CrySchematyc", "CryDefaultEntities", "Game"])
            layout.pop("requiredModules")
            with ZipFile(engine.parent / "config.pak", "w") as config:
                config.writestr("game.cryproject", json.dumps({"content": {"libs": [{"shared": {"any": "CryGameSDK"}}]}}))
            extra = engine.parent / "GameSDK" / "levels" / "airfield" / "level.pak"
            extra.parent.mkdir(parents=True)
            extra.write_bytes(b"additional cooked level")
            (engine.parent / "game.log").write_bytes(b"desktop log")
            site, manifest = publish("legacy-gamesdk")
            self.assertEqual(manifest["residentBudget"], 1536 * 1024 * 1024)
            self.assertEqual(payload(site, manifest["files"]["engine/engine.pak"]), (engine / "engine.pak").read_bytes())
            self.assertEqual(payload(site, manifest["files"]["GameSDK/levels/airfield/level.pak"]), extra.read_bytes())
            self.assertEqual(set(manifest["groups"]["boot"]["assets"]),
                             {"engine/engine.pak", "Engine/webshaders.pak", "Engine/webgpulibrary.pak"})
            self.assertNotIn("game.log", manifest["files"])
            layout["projectType"] = "gamesdk"
            with self.assertRaisesRegex(ValueError, "GameSDK requires full resources"):
                publish("invalid", "standalone-on-demand")

    def test_configured_fonts_use_independent_delivery_and_coverage(self):
        try:
            from fontTools.ttLib import TTFont
        except ImportError:
            self.skipTest("Web font resources require fontTools")
        source = Path(__file__).resolve().parents[3] / "Engine/Fonts"
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            resources = root / "cooked"
            engine = resources / "engine"
            engine.mkdir(parents=True)
            latin = resources / "assets/fonts/latin.ttf"
            latin.parent.mkdir(parents=True)
            latin.write_bytes((source / "NotoSans-Regular.ttf").read_bytes())
            for name in ("GameLauncher.html", "GameLauncher.js", "AssetWorker.js", "GameLauncher.wasm"):
                (root / name).write_bytes(name.encode())
            with ZipFile(engine / "engine.pak", "w") as pak:
                pak.write(source / "NotoSansSC-Regular.ttf", "Fonts/Kana.ttf")
                pak.writestr("shared.xml", "<shared/>")
            canvas = resources / "assets" / "menu.uicanvas"
            canvas.write_text('<Canvas><Label text="Play" text.ja="かな"/></Canvas>', encoding="utf-8")
            path_ja = "engine/fonts/kana.ttf"
            path_latin = "assets/fonts/latin.ttf"
            layout = {"version": 1, "projectType": "standalone", "startup": "boot",
                      "groups": {"boot": {"assets": ["engine/engine.pak", "assets/menu.uicanvas"]}},
                      "fontResources": [
                          {"path": path_ja, "locales": ["ja_JP"], "delivery": "subset"},
                          {"path": path_latin, "locales": ["ru"], "delivery": "startup", "characters": "Ж"},
                      ]}
            layout_path = root / "layout.json"
            layout_path.write_text(json.dumps(layout), encoding="utf-8")
            site = root / "release"
            library = shader_fixture(root)
            publish_web(root / "GameLauncher.html", resources, layout_path, site, 1048576, library)
            manifest = json.loads((site / "packages.json").read_bytes())
            subset, base = manifest["fontResources"]
            self.assertEqual((subset["path"], subset["locales"], subset["deferred"]), (path_ja, ["ja-jp"], True))
            self.assertEqual((base["path"], base["locales"], base["deferred"]), (path_latin, ["ru"], False))
            self.assertNotIn(path_ja, manifest["groups"]["boot"]["assets"])
            self.assertIn(path_latin, manifest["groups"]["boot"]["assets"])
            def payload(name):
                blocks = ((site / "assets" / chunk["sha256"]).read_bytes()
                          for chunk in manifest["files"][name]["chunks"])
                return b"".join(zlib.decompress(data) if chunk.get("codec") == "deflate" else data
                                for chunk, data in zip(manifest["files"][name]["chunks"], blocks))
            with TTFont(BytesIO(payload(path_ja))) as font:
                cmap = font.getBestCmap()
                self.assertTrue(set(map(ord, "かな")).issubset(cmap))
                self.assertNotIn(ord("雪"), cmap)
                coverage = subset["coverage"]
                self.assertEqual(set(cmap), {cp for start, end in zip(coverage[::2], coverage[1::2])
                                             for cp in range(start, end)})
            with ZipFile(BytesIO(payload("engine/engine.pak"))) as pak:
                self.assertEqual(pak.namelist(), ["shared.xml"])

            layout["fontResources"][1]["characters"] = "汉"
            layout_path.write_text(json.dumps(layout), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "Missing glyphs for U\\+6C49"):
                publish_web(root / "GameLauncher.html", resources, layout_path, root / "invalid", 1048576, library)

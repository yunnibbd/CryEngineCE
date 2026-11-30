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
from zipfile import ZIP_DEFLATED, ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "CryVersionSelector"))
from web_package import add_cooked_gamesdk_files, publish_web, write_launcher, write_deployment_config


def shader_fixture(root):
    library = root / "shaders"
    library.mkdir()
    wgsl, sif = b"@compute @workgroup_size(1) fn main() {}", bytes.fromhex("03022307") + bytes(16)
    shader = {"entry": "main", "stage": "compute"}
    for field, ext, payload in (("file", "wgsl", wgsl), ("interface", "sif", sif)):
        filename = hashlib.sha256(payload).hexdigest() + "." + ext
        (library / filename).write_bytes(payload)
        shader[field] = filename
    (library / "shaders.json").write_text(json.dumps({"version": 1, "effects": "webshaders.pak",
        "shaders": {"first": shader, "second": shader}}), encoding="utf-8")
    with ZipFile(library / "webshaders.pak", "w") as pak:
        pak.writestr("shaders/cache/webgpu/test.cfxb", b"FXB0" + bytes(24))
    return library


class WebCompressionTests(unittest.TestCase):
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
            with self.assertRaisesRegex(ValueError, "cooked shader index"):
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
            def publish(name, profile="auto", budget=1048576):
                (root / "layout.json").write_text(json.dumps(layout), encoding="utf-8")
                site = root / name
                publish_web(root / "GameLauncher.html", engine.parent, root / "layout.json", site,
                            budget, library, resident_budget=budget, resource_profile=profile)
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
            with ZipFile(engine.parent / "config.pak", "w") as config:
                config.writestr("game.cryproject", json.dumps({"content": {"libs": [{"shared": {"any": "CryGameSDK"}}]}}))
            extra = engine.parent / "GameSDK" / "levels" / "airfield" / "level.pak"
            extra.parent.mkdir(parents=True)
            extra.write_bytes(b"additional cooked level")
            (engine.parent / "game.log").write_bytes(b"desktop log")
            site, manifest = publish("legacy-gamesdk")
            self.assertEqual(payload(site, manifest["files"]["engine/engine.pak"]), (engine / "engine.pak").read_bytes())
            self.assertEqual(payload(site, manifest["files"]["GameSDK/levels/airfield/level.pak"]), extra.read_bytes())
            self.assertEqual(set(manifest["groups"]["boot"]["assets"]),
                             {"engine/engine.pak", "Engine/webshaders.pak", "Engine/webgpulibrary.pak"})
            self.assertNotIn("game.log", manifest["files"])
            layout["projectType"] = "gamesdk"
            with self.assertRaisesRegex(ValueError, "GameSDK requires full resources"):
                publish("invalid", "standalone-on-demand")

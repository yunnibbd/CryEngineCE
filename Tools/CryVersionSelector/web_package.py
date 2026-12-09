"""Publish an Emscripten launcher and cooked resource groups as a static site."""

import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from contextlib import ExitStack
from copy import copy
from fnmatch import fnmatchcase
import gzip
import hashlib
from importlib import import_module
import json
import os
import re
from pathlib import Path, PurePosixPath
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import BadZipFile, Path as ZipPath, ZIP_DEFLATED, ZIP_STORED, ZipFile, ZipInfo
from zlib import compress

from release_project import METAL_SHADER_CACHE, WEBGPU_SHADER_CACHE, publish_native_release, read_cry_pak_entry
from web_project_resources import (
    DESKTOP_SHADER_DIRS, ProjectResources, base_asset, cook_web_font, filter_preload, string_list, subset_chinese_font,
)
from web_shader_compile import SHADER_CACHE_STAGE_DIRECTORIES, WEBGPU_CACHE_DIRECTORY, write_effect_tokens


CHUNK_SIZE = 8 * 1024 * 1024
CHINESE_FONT = "fonts/notosanssc-regular.ttf"
BROTLI_FORMATS = ("brotli", "brotli-11")
COMPRESSION_FORMATS = ("none", "gzip") + BROTLI_FORMATS
RESOURCE_PROFILES = ("full", "standalone", "standalone-on-demand", "project", "project-on-demand", "project-text")
ENGINE_SHADER_LIBRARY = Path(__file__).resolve().parents[2] / "Engine" / WEBGPU_SHADER_CACHE


def load_web_layout(path):
    layout = json.loads(Path(path).read_text(encoding="utf-8"))
    if not isinstance(layout, dict) or layout.get("version") != 1:
        raise ValueError("Unsupported resource layout version")
    return layout


def prepare_sandbox_dependencies(compression, resource_profile, layout):
    dependencies = []
    if compression in BROTLI_FORMATS:
        dependencies.append(("brotli", "Brotli"))
    fonts = layout.get("fontResources")
    # Declared fonts need Unicode coverage even when they are kept at full size.
    if (isinstance(fonts, list) and fonts) or ("fontResources" not in layout and resource_profile == "project-text"):
        dependencies.append(("fontTools", "fonttools"))

    missing = []
    for module, package in dependencies:
        try:
            import_module(module)
        except ModuleNotFoundError as error:
            if error.name != module:
                raise
            missing.append(package)
    if missing:
        print(f"Installing {', '.join(missing)} with {sys.executable}", flush=True)
        subprocess.run([sys.executable, "-m", "pip", "install", "--no-input", *missing], check=True)


def http_compression(name):
    if name == "none":
        return "", None
    if name == "gzip":
        return ".gz", lambda data: gzip.compress(data, compresslevel=6, mtime=0)
    if name in BROTLI_FORMATS:
        try:
            import brotli
        except ImportError as error:
            raise ValueError("Brotli publishing requires the Brotli module in the packaging Python (python -m pip install Brotli).") from error
        quality = 11 if name == "brotli-11" else 6
        return ".br", lambda data: brotli.compress(data, quality=quality)
    raise ValueError(f"Unsupported Web compression format: {name}")


def relative_resource_path(name):
    if not isinstance(name, str) or not name or "\\" in name:
        raise ValueError(f"Invalid resource path {name!r}")
    relative = PurePosixPath(name)
    if not relative.parts or relative.is_absolute() or ".." in relative.parts or relative.as_posix() != name:
        raise ValueError(f"Invalid resource path {name!r}")
    root_component = relative.parts[0].casefold()
    if root_component == "user" or root_component.startswith(".cry-web-"):
        raise ValueError(f"Resource path is reserved by the WebLauncher: {name}")
    return relative


def resource_path(root, name):
    relative = relative_resource_path(name)
    source = root.joinpath(*relative.parts).resolve(strict=True)
    source.relative_to(root)
    if not source.is_file():
        raise ValueError(f"Resource is not a file: {source}")
    return source


def add_cooked_gamesdk_files(root, paths, path_keys):
    # The menu and level groups mount working sets. Preserve the remaining cooked assets on the server.
    compressed_paks = set()
    backend_caches = {f"engine/{name.casefold()}" for name in (WEBGPU_SHADER_CACHE, METAL_SHADER_CACHE)}
    for directory in root.iterdir():
        if directory.name.casefold() not in ("engine", "gamesdk") or not directory.is_dir():
            continue
        for source in directory.rglob("*"):
            if not source.is_file():
                continue
            name = source.relative_to(root).as_posix()
            if name.casefold() in path_keys or name.casefold() in backend_caches:
                continue
            paths[name] = resource_path(root, name)
            path_keys.add(name.casefold())
            if source.suffix.lower() == ".pak" and source.stat().st_size > CHUNK_SIZE:
                try:
                    with ZipFile(source) as archive:
                        if all(entry.compress_type != ZIP_STORED for entry in archive.infolist() if entry.file_size):
                            compressed_paks.add(name)
                except BadZipFile:
                    pass  # Opaque cooked archives can still be published byte for byte.
    return compressed_paks


def level_resources(resources, level_pak):
    source = resource_path(resources, level_pak)
    with ZipFile(source) as archive:
        entry = next((e for e in archive.infolist() if e.filename.lower() == "resourcelist.txt"), None)
        if entry is None:
            raise ValueError(f"{level_pak} has no exported resourcelist.txt")
        with read_cry_pak_entry(archive, entry) as stream:
            names = stream.read().decode("utf-8-sig").splitlines()
    prefix = PurePosixPath(level_pak).parts[0].lower() + "/"
    paths = {name.strip().replace("\\", "/").lower() for name in names if name.strip()}
    return {name[len(prefix):] if name.startswith(prefix) else name for name in paths}


def build_pak_subset(source, destination, patterns, compression=ZIP_DEFLATED, recorded=(), replacements=None):
    if not isinstance(patterns, list) or (not patterns and not recorded) or any(not isinstance(pattern, str) or not pattern for pattern in patterns):
        raise ValueError(f"{destination.name} requires non-empty member patterns")
    patterns = {pattern.lower() for pattern in patterns}
    wildcards = {pattern for pattern in patterns if any(c in pattern for c in "*?[")}
    exact = patterns - wildcards
    matched = set()
    names = set()
    destination.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(source) as original, ZipFile(destination, "w", compression, allowZip64=False) as subset:
        for entry in original.infolist():
            if entry.is_dir():
                continue
            relative = entry.filename.replace("\\", "/")
            name = relative.lower()
            selections = {pattern for pattern in wildcards if fnmatchcase(name, pattern)}
            if name in exact:
                selections.add(name)
            if not selections and name not in recorded:
                # RC stores streamed DDS mips and alpha planes alongside the base texture.
                if not recorded or re.sub(r"(\.dds)\.(?:\d+a?|a)$", r"\1", name) not in recorded:
                    continue
            relative_resource_path(relative)
            if name in names:
                raise ValueError(f"Duplicate resource {entry.filename} in {source.name}")
            names.add(name)
            matched.update(selections)
            with subset.open(name, "w") as dst:
                if replacements and name in replacements:
                    dst.write(replacements[name])
                else:
                    with read_cry_pak_entry(original, entry) as src:
                        shutil.copyfileobj(src, dst, CHUNK_SIZE)
    if matched != patterns:
        raise ValueError(f"{source.name} has no members matching {', '.join(sorted(patterns - matched))}")
    if not names:
        raise ValueError(f"{source.name} contains no resources selected for {destination.name}")


def configure_project_pak(source, destination, plugin_names, web_cvars):
    remaining = set(plugin_names)
    configured = False
    with ZipFile(source) as original, ZipFile(destination, "w", allowZip64=False) as mapped:
        for entry in original.infolist():
            if entry.is_dir():
                continue
            with read_cry_pak_entry(original, entry) as src:
                if entry.filename.lower() == "game.cryproject":
                    project = json.load(src)
                    configured = True
                    if web_cvars:
                        cvars = project.setdefault("console_variables", {})
                        existing = {key.lower(): key for key in cvars}
                        for key, value in web_cvars.items():
                            cvars[existing.get(key.lower(), key)] = value
                    for plugin in project.get("require", {}).get("plugins", []):
                        path = plugin.get("path", "").replace("\\", "/").lower()
                        if path in plugin_names:
                            plugin["path"] = plugin_names[path]
                            plugin.pop("platforms", None)
                            remaining.discard(path)
                    mapped.writestr(copy(entry), json.dumps(project, indent=2))
                else:
                    with mapped.open(copy(entry), "w") as dst:
                        shutil.copyfileobj(src, dst, CHUNK_SIZE)
    if remaining:
        raise ValueError(f"No matching project plug-in for {', '.join(sorted(remaining))}")
    if web_cvars and not configured:
        raise ValueError("config.pak is missing game.cryproject for the selected Web effects")


def prepare_standalone_resources(paths, groups, directory, on_demand, stored_paks, project=None):
    engine = next((name for name in paths if name.casefold() == "engine/engine.pak"), None)
    font = next((name for name in paths if name.casefold() == "engine/" + CHINESE_FONT), None)
    if engine:
        source = paths[engine]
        members = []
        filtered = False
        replacements = {}
        with ZipFile(source) as archive:
            omitted = project.omitted_textures(archive) if project else set()
            if project:
                replacements.update(project.limit_texture_mips(archive, omitted))
                filtered = bool(replacements)
            for entry in archive.infolist():
                if entry.is_dir():
                    continue
                name = entry.filename.replace("\\", "/").casefold()
                game_sdk_asset = name == "gameui/gamesdk.uicanvas" or name.startswith(("gameui/gamesdk/", "gameui/gamesdkart/"))
                if game_sdk_asset and not (project and base_asset(name) in project.references):
                    filtered = True
                elif base_asset(name) in omitted:
                    filtered = True
                elif name.startswith(base_asset(name) + ".") and base_asset(name) in replacements:
                    continue  # The replacement DDS carries all of its remaining mips.
                elif on_demand and name == CHINESE_FONT:
                    filtered = True
                    if not font:
                        font = "engine/" + CHINESE_FONT
                        paths[font] = directory / "chinese.ttf"
                        with read_cry_pak_entry(archive, entry) as src, paths[font].open("wb") as dst:
                            shutil.copyfileobj(src, dst, CHUNK_SIZE)
                else:
                    members.append(name)
                    if omitted and name == "engineassets/defaulttextures.xml":
                        with read_cry_pak_entry(archive, entry) as src:
                            replacements[name] = filter_preload(src.read(), omitted)
        if filtered or engine in stored_paks:
            destination = directory / "standalone-engine.pak"
            if members:
                build_pak_subset(source, destination, members, ZIP_STORED if engine in stored_paks else ZIP_DEFLATED,
                                 replacements=replacements)
            else:
                with ZipFile(destination, "w"):
                    pass
            paths[engine] = destination

    if on_demand:
        if not font:
            raise ValueError(f"The on-demand font is missing from the cooked resources: {CHINESE_FONT}")
        for group in groups.values():
            group["assets"] = [name for name in group["assets"] if name != font]
        return font


def filter_platform_shader_cache(paths, groups, stored_paks, directory):
    cache = next((name for name in paths if name.lower() == "engine/shadersbin.pak"), None)
    if not cache:
        return
    with ZipFile(paths[cache]) as pak:
        members = [e.filename.replace("\\", "/") for e in pak.infolist() if not e.is_dir()]
    keep = [name for name in members if not name.lower().startswith(DESKTOP_SHADER_DIRS)]
    if keep:
        if len(keep) != len(members):
            dest = directory / "shadersbin.pak"
            build_pak_subset(paths[cache], dest, keep, ZIP_STORED if cache in stored_paks else ZIP_DEFLATED)
            paths[cache] = dest
    else:
        del paths[cache]
        stored_paks.discard(cache)
        for group in groups.values():
            group["assets"] = [name for name in group["assets"] if name != cache]


def prepare_font_resources(layout, resources, paths, groups, startup, stored_paks, directory, default_delivery, project):
    declarations = layout["fontResources"]
    if not isinstance(declarations, list):
        raise ValueError("fontResources must be an array of font declarations")
    engine = next((name for name in paths if name.casefold() == "engine/engine.pak"), None)
    engine_members = {}
    if engine:
        with ZipFile(paths[engine]) as pak:
            engine_members = {entry.filename.replace("\\", "/").casefold(): entry for entry in pak.infolist()
                              if not entry.is_dir()}

    fonts = []
    removed = set()
    used_paths = set()
    scanned = project
    for index, font in enumerate(declarations):
        if not isinstance(font, dict):
            raise ValueError("fontResources entries must be objects")
        path = relative_resource_path(font.get("path")).as_posix()
        if PurePosixPath(path).suffix.casefold() not in (".ttf", ".otf") or path.casefold() in used_paths:
            raise ValueError(f"Invalid or duplicate Web font path {path}")
        used_paths.add(path.casefold())
        locales = font.get("locales", [])
        delivery = font.get("delivery", default_delivery)
        required = font.get("characters", "")
        if (not isinstance(locales, list) or
                any(not isinstance(tag, str) or not re.fullmatch(r"[a-zA-Z]{2,8}(?:[-_][a-zA-Z0-9]{1,8})*", tag)
                    for tag in locales)):
            raise ValueError(f"Invalid locales for Web font {path}")
        if delivery not in ("startup", "on-demand", "subset") or not isinstance(required, str):
            raise ValueError(f"Invalid delivery or characters for Web font {path}")

        path = next((name for name in paths if name.casefold() == path.casefold()), path)
        source = paths.get(path)
        member = path.casefold().removeprefix("engine/")
        if path.casefold().startswith("engine/") and member in engine_members:
            removed.add(member)
            if source is None:
                source = directory / f"font-source-{index}{PurePosixPath(path).suffix}"
                with ZipFile(paths[engine]) as pak, read_cry_pak_entry(pak, engine_members[member]) as data, source.open("wb") as out:
                    shutil.copyfileobj(data, out, CHUNK_SIZE)
        if source is None:
            source = resource_path(resources, path)

        if delivery == "subset" and scanned is None:
            options = layout.get("projectResources", {})
            if not isinstance(options, dict):
                raise ValueError("projectResources must be an object")
            scanned = ProjectResources({"enabledEffects": [], "fontCharacters": options.get("fontCharacters", "")}, ())
            scanned.inspect_project(paths)
        destination = directory / f"web-font-{index}{PurePosixPath(path).suffix}"
        coverage = cook_web_font(source, destination, scanned.characters if delivery == "subset" else None, required)
        paths[path] = destination if delivery == "subset" else source
        for group in groups.values():
            group["assets"] = [name for name in group["assets"] if name != path]
        if delivery == "startup":
            groups[startup]["assets"].append(path)
        fonts.append({"path": path, "locales": [tag.replace("_", "-").lower() for tag in locales],
                      "coverage": coverage, "deferred": delivery != "startup"})

    if removed:
        destination = directory / "font-engine.pak"
        build_pak_subset(paths[engine], destination, sorted(engine_members.keys() - removed),
                         ZIP_STORED if engine in stored_paks else ZIP_DEFLATED)
        paths[engine] = destination
    return fonts


def legacy_project_type(resources):
    # Layouts authored before resource profiles identified the game in config.pak.
    config = resources / "config.pak"
    if config.is_file():
        with ZipFile(config) as archive:
            for entry in archive.infolist():
                if entry.filename.lower() == "game.cryproject":
                    with read_cry_pak_entry(archive, entry) as stream:
                        project = json.load(stream)
                    for lib in project.get("content", {}).get("libs", []):
                        for module in lib.get("shared", {}).values():
                            if module and PurePosixPath(module.replace("\\", "/")).stem.lower() == "crygamesdk":
                                return "gamesdk"
                    break
    return "standalone"


def validate_groups(groups, startup):
    if not isinstance(groups, dict) or not isinstance(startup, str) or startup not in groups:
        raise ValueError("The layout must specify an existing startup group")
    for name, group in groups.items():
        if not isinstance(group, dict) or not isinstance(group.get("assets"), list):
            raise ValueError(f"Group {name} requires an assets list")
        dependencies = group.get("dependencies", [])
        if not isinstance(dependencies, list) or any(not isinstance(dep, str) or dep not in groups for dep in dependencies):
            raise ValueError(f"Group {name} has an invalid dependency")

    visited = set()
    visiting = set()

    def visit(name):
        if name in visited:
            return
        if name in visiting:
            raise ValueError(f"Resource group dependency cycle at {name}")
        visiting.add(name)
        for dep in groups[name].get("dependencies", []):
            visit(dep)
        visiting.remove(name)
        visited.add(name)

    for name in groups:
        visit(name)


def upgrade_blank_layout(layout):
    groups = layout["groups"]
    shared = groups.get("startup", {})
    example = groups.get("example", {})
    game_plugin = "bin/win_x64/Game.dll"
    required = ["config.pak", "engine/engine.pak", "engine/Shaders.pak"]
    optional = ["engine/shadersbin.pak", "assets/example.pak"]
    level = "assets/levels/example/level.pak"
    terrain = "assets/levels/example/terraintexture.pak"
    if (layout.get("projectType") == "standalone" and layout["startup"] == "startup" and
            layout.get("staticPluginNames") == {game_plugin: "Blank"} and
            shared.get("assets") == required + optional and example.get("assets") == [level, terrain]):
        # Projects copied from the original Blank template have an older resource list.
        shared.update(assets=required, optionalAssets=optional, pakDirectories=["assets"])
        example.update(assets=[level], optionalAssets=[terrain])


def add_group_resources(resources, group):
    candidates = []
    for field in ("optionalAssets", "pakDirectories"):
        entries = group.pop(field, [])
        if not isinstance(entries, list):
            raise ValueError(f"Resource group {field} must be an array of paths")
        for name in entries:
            relative = relative_resource_path(name)
            source = resources.joinpath(*relative.parts).resolve()
            source.relative_to(resources)
            if field == "optionalAssets":
                if source.is_file():
                    candidates.append(name)
            elif source.is_dir():
                for pak in sorted(source.iterdir()):
                    if pak.is_file() and pak.suffix.lower() == ".pak" and not pak.name.lower().endswith(".cryasset.pak"):
                        candidates.append(f"{name}/{pak.name}")
    included = {name.casefold() for name in group["assets"]}
    for name in candidates:
        if name.casefold() not in included:
            included.add(name.casefold())
            group["assets"].append(name)


def startup_assets(groups, name, visited):
    if name in visited:
        return
    visited.add(name)
    group = groups[name]
    yield from group["assets"]
    for dependency in group.get("dependencies", []):
        yield from startup_assets(groups, dependency, visited)


def write_chunks(source, asset_dir, suffix="", encode=None, already_compressed=False):
    chunks = []
    size = 0
    with source.open("rb") as stream:
        while block := stream.read(CHUNK_SIZE):
            compressed = block
            if not already_compressed:
                compressed = encode(block) if encode else compress(block, level=3)
            use_compressed = len(compressed) + 64 < len(block)
            payload = compressed if use_compressed else block
            # HTTP Content-Encoding is removed by fetch before the asset worker verifies the bytes.
            digest = hashlib.sha256(block if encode else payload).hexdigest()
            chunk = asset_dir / (digest + suffix if use_compressed else digest)
            try:
                with chunk.open("xb") as output:
                    output.write(payload)
            except FileExistsError:
                pass  # The same block can occur in several resources.
            record = {"sha256": digest, "bytes": len(block)}
            if use_compressed and encode:
                record["httpBytes"] = len(payload)
            elif use_compressed:
                record.update({"codec": "deflate", "transferBytes": len(payload)})
            chunks.append(record)
            size += len(block)
    return {"bytes": size, "chunks": chunks}


def write_launcher(launcher, stage, suffix, encode, manifest, wasm32_launcher=None):
    html = launcher.read_text(encoding="utf-8")
    versioned = "cry-web-package" in html
    worker_marker = "cry-web-physics-worker"
    uses_physics_worker = worker_marker in html
    if wasm32_launcher is not None and not versioned:
        raise ValueError("The Wasm32 launcher requires a versioned WebLauncher shell")
    if wasm32_launcher is not None:
        fallback_uses_worker = worker_marker in wasm32_launcher.read_text(encoding="utf-8")
        if fallback_uses_worker != uses_physics_worker:
            raise ValueError("Wasm64 and Wasm32 launchers must agree on Web physics threading")
    (stage / "assets").mkdir(exist_ok=True)

    def write_build_file(build_file):
        data = build_file.read_bytes()
        path = f"assets/{hashlib.sha256(data).hexdigest()}{build_file.suffix}" if versioned else build_file.name
        (stage / (path + suffix)).write_bytes(encode(data) if encode else data)
        return path

    js = launcher.with_suffix(".js")
    wasm = launcher.with_suffix(".wasm")
    js_path = write_build_file(js)
    wasm_path = write_build_file(wasm)
    worker_path = write_build_file(launcher.with_name("AssetWorker.js"))

    encoded_manifest = encode(manifest) if encode else manifest
    (stage / ("packages.json" + suffix)).write_bytes(encoded_manifest)
    if versioned:
        manifest_path = f"assets/{hashlib.sha256(manifest).hexdigest()}.json"
        (stage / (manifest_path + suffix)).write_bytes(encoded_manifest)
        config = json.dumps({
            "cryPackageManifest": manifest_path,
            "cryAssetWorker": worker_path,
        })
        bootstrap = f"<script>Object.assign(Module,{config});"
        src = re.escape(js.name)
        pattern = rf"""(<script\b[^>]*\bsrc\s*=\s*)(?:"{src}"|'{src}'|{src}(?=\s|>))"""
        if wasm32_launcher is None:
            wasm_name_js = json.dumps(wasm.name).replace("<", "\\u003c")
            bootstrap += (
                f"Module['locateFile']=(name,prefix)=>name==={wasm_name_js}?"
                f"new URL('{wasm_path}',document.baseURI).href:prefix+name;</script>"
            )
            html, replacements = re.subn(pattern, lambda m: bootstrap + m[1] + f'"{js_path}"', html)
        else:
            fallback_wasm = wasm32_launcher.with_suffix(".wasm")
            launchers = json.dumps({
                "wasm64": {"script": js_path, "wasm": wasm_path, "wasmName": wasm.name},
                "wasm32": {
                    "script": write_build_file(wasm32_launcher.with_suffix(".js")),
                    "wasm": write_build_file(fallback_wasm),
                    "wasmName": fallback_wasm.name,
                },
            }).replace("<", "\\u003c")
            bootstrap += """((launchers) => {
    if (!navigator.gpu) {
        Module.setStatus('This game requires WebGPU.');
        return;
    }
    if (typeof WebAssembly === 'undefined' || typeof WebAssembly.Suspending !== 'function'
        || typeof WebAssembly.promising !== 'function') {
        Module.setStatus('This game requires WebAssembly JavaScript Promise Integration (JSPI).');
        return;
    }
    // Test the memory type used by this build as well as 64-bit table indices.
    const memoryFlags = document.querySelector('meta[name="cry-web-physics-worker"]') ? 7 : 5;
    const memory64 = WebAssembly.validate(new Uint8Array([
        0, 97, 115, 109, 1, 0, 0, 0, 4, 5, 1, 112, 5, 0, 0, 5, 4, 1, memoryFlags, 0, 0
    ]));
    const runtime = memory64 ? launchers.wasm64 : launchers.wasm32;
    Module['locateFile'] = (name, prefix) => name === runtime.wasmName
        ? new URL(runtime.wasm, document.baseURI).href : prefix + name;
    const script = document.createElement('script');
    script.src = runtime.script;
    script.onerror = () => Module.setStatus('Unable to load the game runtime.');
    document.head.append(script);
})(""" + launchers + ");</script>"
            html, replacements = re.subn(pattern + r"[^>]*>\s*</script\s*>", lambda m: bootstrap, html)
        if replacements != 1:
            raise ValueError("The WebLauncher HTML must reference its generated JavaScript once")
    (stage / "index.html").write_text(html, encoding="utf-8", newline="\n")
    return uses_physics_worker


def write_deployment_config(stage, suffix, uses_physics_worker=False):
    rules = ""
    if suffix:
        content_encoding = "br" if suffix == ".br" else "gzip"
        # Serve encoded files at their original URLs and let uncompressed chunks fall through.
        rules = (
            f"RewriteEngine On\nRewriteCond %{{REQUEST_FILENAME}}{suffix} -f\n"
            f"RewriteRule ^(.+)$ $1{suffix} [END]\n"
            f"RemoveType {suffix}\nAddEncoding {content_encoding} {suffix}\n"
        )
    isolation_headers = (
        '  Header always set Cross-Origin-Opener-Policy "same-origin"\n'
        '  Header always set Cross-Origin-Embedder-Policy "require-corp"\n'
    ) if uses_physics_worker else ""
    (stage / ".htaccess").write_text(
        rules + "AddType application/wasm .wasm\nAddType application/javascript .js\nAddType application/json .json\n"
        '<IfModule mod_headers.c>\n' + isolation_headers +
        '  <FilesMatch "^[0-9a-f]{64}(\\.(js|wasm|json))?(\\.(br|gz))?$">\n'
        '    Header set Cache-Control "public, max-age=31536000, immutable"\n'
        '    Header merge Vary Accept-Encoding\n'
        '  </FilesMatch>\n'
        '  <FilesMatch "^(index\\.html|packages\\.json(\\.(br|gz))?)$">\n'
        '    Header set Cache-Control "no-cache"\n'
        '    Header merge Vary Accept-Encoding\n'
        '  </FilesMatch>\n'
        '</IfModule>\n',
        encoding="ascii",
    )


def prepare_shader_library(library, resources, directory, use_engine_library, opened):
    if library is None:
        cooked_cache = resources / "Engine" / WEBGPU_SHADER_CACHE
        if cooked_cache.is_file():
            library = cooked_cache
        else:
            library = cooked_cache.parent
            if use_engine_library and not (library / "shaders.json").is_file():
                library = ENGINE_SHADER_LIBRARY
    library = Path(library)
    if library.is_file():
        cache = ZipPath(opened.enter_context(ZipFile(library))) / WEBGPU_CACHE_DIRECTORY
        if not (cache / "shaders.json").is_file():
            raise ValueError(f"The WebGPU shader index is missing from {library}")
        effects = directory / "webshaders.pak"
        write_effect_tokens(cache, effects)
        return cache, effects

    effects = library / "webshaders.pak"
    if not effects.is_file() and (library / "CryFX").is_dir():
        effects = directory / "webshaders.pak"
        write_effect_tokens(library / "CryFX", effects)
    elif not effects.is_file():
        effects = resources / "Engine/webshaders.pak"
    if not (library / "shaders.json").is_file() or not effects.is_file():
        raise ValueError("WebGPU publishing requires a cooked shader index and CryFX effects. Build WebShaders or specify --shaders.")
    return library, effects


def write_shader_pak(library, effects, destination, project=None):
    index = (library / "shaders.json").read_bytes()
    data = json.loads(index)
    if not isinstance(data, dict) or data.get("version") != 1 or data.get("effects") != "webshaders.pak":
        raise ValueError("Invalid WebGPU shader library or missing CryFX effects")
    shaders = data.get("shaders")
    if not isinstance(shaders, dict) or not shaders:
        raise ValueError("Empty WebGPU shader library")
    source_files = data.pop("sourceFiles", {})
    if not isinstance(source_files, dict):
        raise ValueError("Invalid WebGPU shader library filenames")
    original_counts = Counter(key.partition("/")[0] for key in shaders)
    if project:
        shaders = project.select_shaders(shaders)
        if not shaders:
            raise ValueError("Project resource selection removed every WebGPU shader")
        data["shaders"] = shaders
    if project or source_files:
        index = json.dumps(data, separators=(",", ":"), sort_keys=True).encode()
    with ZipFile(effects) as pak:
        if not any(name.lower().startswith("shaders/cache/webgpu/") and name.lower().endswith(".cfxb")
                   for name in pak.namelist()):
            raise ValueError("No cooked CryFX effects in webshaders.pak")

    modules = set()
    keys = set()
    for key, variant in shaders.items():
        if (not key or key.lower() in keys or not isinstance(variant, dict) or
                variant.get("stage") not in ("vertex", "fragment", "compute") or not variant.get("entry")):
            raise ValueError(f"Invalid WebGPU shader variant: {key}")
        keys.add(key.lower())
        for field, extension in (("file", "wgsl"), ("interface", "sif")):
            filename = variant.get(field)
            if not isinstance(filename, str) or not re.fullmatch(r"[0-9a-f]{64}\." + extension, filename):
                raise ValueError(f"Invalid {field} for WebGPU shader {key}")
            modules.add(filename)

    # Fixed entry timestamps keep identical cooks byte-identical for the HTTP cache.
    with ZipFile(destination, "w", ZIP_STORED) as pak:
        prefix = "shaders/webgpu/"
        pak.writestr(ZipInfo(prefix + "shaders.json"), index)
        for filename in sorted(modules):
            stored_name = source_files.get(filename, filename)
            extension = filename.partition(".")[2]
            if not isinstance(stored_name, str):
                raise ValueError(f"Invalid source filename for WebGPU shader {filename}")
            stage, separator, name = stored_name.rpartition("/")
            if ((separator and stage not in SHADER_CACHE_STAGE_DIRECTORIES.values()) or
                    not re.fullmatch(r"[A-Za-z0-9_.$@()-]+\." + extension, name)):
                raise ValueError(f"Invalid source filename for WebGPU shader {filename}")
            payload = (library / stored_name).read_bytes()
            if not payload or hashlib.sha256(payload).hexdigest() != filename[:64]:
                raise ValueError(f"Corrupt cooked WebGPU shader file: {filename}")
            pak.writestr(ZipInfo(prefix + filename), payload)
    return original_counts, Counter(key.partition("/")[0] for key in shaders)


def write_resource_report(path, project, original_engine, packed_engine, files, startup_names, shader_counts, manifest):
    def texture_sizes(source):
        sizes = Counter()
        if source:
            with ZipFile(source) as archive:
                for entry in archive.infolist():
                    name = base_asset(entry.filename)
                    if name.endswith(".dds"):
                        sizes[name] += entry.file_size
        return sizes

    original = texture_sizes(original_engine)
    packaged = texture_sizes(packed_engine)
    before, after = shader_counts
    textures = []
    for name, size in original.most_common():
        packaged_size = packaged[name]
        reason = project.texture_reason(name, packaged_size > 0)
        if 0 < packaged_size < size:
            reason += " (capped mip chain)"
        textures.append({"path": name, "cookedBytes": size, "packagedBytes": packaged_size, "reason": reason})
    report = {
        "manifestSha256": hashlib.sha256(manifest).hexdigest(),
        "enabledEffects": sorted(project.enabled_effects),
        "files": {name: {"archiveBytes": item["bytes"], "startup": name in startup_names,
                         "transferBytes": sum(c.get("httpBytes", c.get("transferBytes", c["bytes"])) for c in item["chunks"])}
                  for name, item in files.items()},
        "engineTextures": textures,
        "webGPUShaders": {name: {"cookedVariants": before[name], "packagedVariants": after[name]}
                          for name in before},
    }
    path.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8", newline="\n")


def publish_web(launcher, resources, layout, output, startup_budget, shader_library=None, resident_budget=None,
                compression="none", resource_profile="auto", project_type=None, linked_modules=None, wasm32_launcher=None,
                *, show_progress=False):
    if show_progress:
        print("Preparing Web resources...", flush=True)
    suffix, encode = http_compression(compression)
    launcher = Path(launcher).resolve(strict=True)
    if wasm32_launcher is not None:
        wasm32_launcher = Path(wasm32_launcher).resolve(strict=True)
        if wasm32_launcher.suffix.lower() != ".html" or wasm32_launcher == launcher:
            raise ValueError("Select the separate Wasm32 launcher .html build output")
    resources = Path(resources).resolve(strict=True)
    output = Path(output).resolve()
    if launcher.suffix.lower() != ".html":
        raise ValueError("Select the WebLauncher .html build output")
    if (output == resources or output in launcher.parents or output in resources.parents
            or (wasm32_launcher is not None and output in wasm32_launcher.parents)):
        raise ValueError("Select a release directory separate from the build and cooked resources")

    layout = load_web_layout(layout)
    declared_type = layout.get("projectType") or project_type or legacy_project_type(resources)
    if declared_type not in ("gamesdk", "standalone") or (project_type and project_type != declared_type):
        raise ValueError("The Web package layout and build must agree on the project type (gamesdk or standalone)")
    if resident_budget is None:
        resident_budget = (1536 if declared_type == "gamesdk" else 512) * 1024 * 1024
    if resource_profile == "auto":
        resource_profile = "full" if declared_type == "gamesdk" else "standalone"
    if resource_profile not in RESOURCE_PROFILES or (declared_type == "gamesdk" and resource_profile != "full"):
        raise ValueError(f"Invalid resource profile {resource_profile} for {declared_type}. GameSDK requires full resources.")
    required_modules = layout.get("requiredModules", [])
    if not isinstance(required_modules, list) or any(not isinstance(name, str) or not name.strip() for name in required_modules):
        raise ValueError("requiredModules must be an array of non-empty CMake target names")
    if required_modules:
        missing_modules = set(required_modules).difference(linked_modules or ())
        if missing_modules:
            raise ValueError(f"Web build is missing required modules: {', '.join(sorted(missing_modules))}. "
                             "Select a CMake build with those modules enabled.")
    groups = layout.get("groups")
    startup = layout.get("startup")
    validate_groups(groups, startup)
    upgrade_blank_layout(layout)
    launch_arguments = layout.get("launchArguments", [])
    if not isinstance(launch_arguments, list) or any(not isinstance(arg, str) or "\0" in arg for arg in launch_arguments):
        raise ValueError("launchArguments must be an array of command line arguments")
    static_plugins = layout.get("staticPluginNames", {})
    if not isinstance(static_plugins, dict) or any(not isinstance(name, str) or not name for name in static_plugins.values()):
        raise ValueError("staticPluginNames must map project plug-in paths to linked factory names")
    if startup_budget <= 0 or resident_budget < startup_budget:
        raise ValueError("Resource budgets must be positive and the resident budget must cover startup")
    subsets = layout.get("pakSubsets", {})
    if not isinstance(subsets, dict):
        raise ValueError("pakSubsets must map output pak paths to source archives and member patterns")
    paths = {}
    path_keys = set()
    for group in groups.values():
        for name in group["assets"]:
            relative_resource_path(name)
        add_group_resources(resources, group)
        for name in group["assets"]:
            path = None if name in subsets else resource_path(resources, name)
            if name not in paths:
                key = name.casefold()
                if key in path_keys:
                    raise ValueError(f"Resource paths differ only in case: {name}")
                path_keys.add(key)
                paths[name] = path

    worker_inflated_paks = layout.get("workerInflatedPaks", [])
    project_options = None
    if resource_profile.startswith("project"):
        project_options = layout.get("projectResources")
        if not isinstance(project_options, dict):
            raise ValueError("Project resource profiles require projectResources in the Web layout")
        if isinstance(worker_inflated_paks, list):
            worker_inflated_paks = worker_inflated_paks + string_list(project_options.get("workerInflatedPaks", []), "workerInflatedPaks")
    if not isinstance(worker_inflated_paks, list) or any(
        not isinstance(name, str) or name not in paths or not name.lower().endswith(".pak")
        for name in worker_inflated_paks
    ):
        raise ValueError("workerInflatedPaks must list pak files used by the resource groups")
    worker_inflated_paks = set(worker_inflated_paks)

    levels = layout.get("levels", {})
    if not isinstance(levels, dict):
        raise ValueError("The level catalog must map cooked level directories to resource groups")
    level_paths = {}
    for folder, group in levels.items():
        pak = f"{folder}/level.pak"
        resource_path(resources, pak)
        if not isinstance(group, str) or group not in groups or pak not in startup_assets(groups, group, set()):
            raise ValueError(f"Resource group for {folder} must include {pak}")
        canonical = folder.lower()
        if canonical in level_paths:
            raise ValueError(f"Level directories differ only in case: {folder}")
        level_paths[canonical] = group

    effects_name, module_pak = "Engine/webshaders.pak", "Engine/webgpulibrary.pak"
    for name in (effects_name, module_pak):
        if name.casefold() in path_keys:
            raise ValueError(f"Shader library conflicts with a resource: {name}")
        path_keys.add(name.casefold())
        groups[startup]["assets"].append(name)
    if project_options is not None and encode:
        # Store the two CryFX archives as raw ZIP entries so the HTTP encoder can compress across files.
        worker_inflated_paks.add(effects_name)
        worker_inflated_paks.update(name for name in paths if name.lower() == "engine/shaders.pak")
    compressed_paks = add_cooked_gamesdk_files(resources, paths, path_keys) if declared_type == "gamesdk" else set()
    output.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="cry-web-release-", dir=output.parent) as temporary, ExitStack() as opened:
        shader_library, paths[effects_name] = prepare_shader_library(
            shader_library, resources, Path(temporary), declared_type == "standalone", opened)
        paths[module_pak] = Path(temporary) / "webgpulibrary.pak"
        recorded_levels = {}
        for name, subset in subsets.items():
            if name not in paths or not name.lower().endswith(".pak") or not isinstance(subset, dict):
                raise ValueError(f"Invalid or unused pak subset {name}")
            source = resource_path(resources, subset.get("source"))
            destination = Path(temporary) / "subsets" / relative_resource_path(name)
            pak_compression = ZIP_STORED if name in worker_inflated_paks else ZIP_DEFLATED
            recorded = ()
            if "levelResourceList" in subset:
                level_pak = subset["levelResourceList"]
                if not isinstance(level_pak, str) or level_pak not in paths:
                    raise ValueError(f"{name} must reference a packaged level pak")
                if level_pak not in recorded_levels:
                    recorded_levels[level_pak] = level_resources(resources, level_pak)
                recorded = recorded_levels[level_pak]
            build_pak_subset(source, destination, subset.get("members", []), pak_compression, recorded)
            paths[name] = destination

        project = None
        if project_options is not None:
            recorded = set()
            for folder in levels:
                level_pak = folder + "/level.pak"
                if level_pak not in recorded_levels:
                    recorded_levels[level_pak] = level_resources(resources, level_pak)
                recorded.update(recorded_levels[level_pak])
            project = ProjectResources(project_options, recorded)
            project.inspect_project(paths)
            filter_platform_shader_cache(paths, groups, worker_inflated_paks, Path(temporary))

        if static_plugins or (project and project.cvars):
            if "config.pak" not in paths:
                raise ValueError("Web project configuration requires config.pak")
            destination = Path(temporary) / "config.pak"
            configure_project_pak(paths["config.pak"], destination, {
                path.replace("\\", "/").lower(): name for path, name in static_plugins.items()
            }, project.cvars if project else None)
            paths["config.pak"] = destination

        for name in sorted(worker_inflated_paks - subsets.keys()):
            if name.lower() == "engine/engine.pak" and resource_profile != "full":
                continue  # Apply the entry storage policy while filtering the engine archive below.
            destination = Path(temporary) / "stored" / relative_resource_path(name)
            build_pak_subset(paths[name], destination, ["*"], ZIP_STORED)
            paths[name] = destination

        engine = next((name for name in paths if name.lower() == "engine/engine.pak"), None)
        original_engine = paths.get(engine)
        optional_font = None
        declared_fonts = "fontResources" in layout
        if resource_profile != "full":
            on_demand = not declared_fonts and resource_profile.endswith(("-on-demand", "-text"))
            optional_font = prepare_standalone_resources(paths, groups, Path(temporary),
                                                        on_demand, worker_inflated_paks, project)
            if optional_font and resource_profile == "project-text":
                destination = Path(temporary) / "project-chinese.ttf"
                subset_chinese_font(paths[optional_font], destination, project.characters)
                paths[optional_font] = destination
        fonts = []
        if declared_fonts:
            default_delivery = ("subset" if resource_profile.endswith("-text") else
                                "on-demand" if resource_profile.endswith("-on-demand") else "startup")
            fonts = prepare_font_resources(layout, resources, paths, groups, startup, worker_inflated_paks,
                                           Path(temporary), default_delivery, project)
        shader_counts = write_shader_pak(shader_library, paths[effects_name], paths[module_pak], project)
        startup_names = set(startup_assets(groups, startup, set()))
        startup_size = sum(paths[name].stat().st_size for name in startup_names)
        if startup_size > startup_budget:
            raise ValueError(f"Startup needs {startup_size} bytes, exceeding its {startup_budget} byte budget")
        for group in groups:
            resident = startup_names.union(startup_assets(groups, group, set()))
            resident.update(font["path"] for font in fonts)
            if optional_font:
                resident.add(optional_font)
            resident_size = sum(paths[name].stat().st_size for name in resident)
            if resident_size > resident_budget:
                raise ValueError(f"{group} needs {resident_size} resident resource bytes, exceeding its {resident_budget} byte budget")

        stage = Path(temporary) / "package"
        assets = stage / "assets"
        assets.mkdir(parents=True)
        if show_progress:
            print(f"Packing {len(paths)} Web resources (HTTP compression: {compression})...", flush=True)

        def write_resource(name):
            return name, write_chunks(paths[name], assets, suffix, encode, name in compressed_paks)

        if compression == "brotli-11":
            # Each encoder uses its own memory window. Bound concurrent encodes on large releases.
            with ThreadPoolExecutor(max_workers=min(6, os.cpu_count() or 1)) as workers:
                files = dict(workers.map(write_resource, sorted(paths, key=lambda name: -paths[name].stat().st_size)))
        else:
            files = dict(map(write_resource, paths))
        startup_chunks = {
            chunk["sha256"]: chunk.get("httpBytes", chunk.get("transferBytes", chunk["bytes"]))
            for name in startup_names for chunk in files[name]["chunks"]
        }
        manifest = {
            "version": 1, "startup": startup, "groups": groups, "files": files,
            "levels": level_paths, "startupBytes": startup_size,
            "startupTransferBytes": sum(startup_chunks.values()), "residentBudget": resident_budget,
            "launchArguments": launch_arguments,
        }
        if optional_font:
            manifest["onDemandChineseFont"] = optional_font
        if fonts:
            manifest["fontResources"] = fonts
        if resource_profile == "full":
            manifest["cacheChunks"] = True
        manifest_bytes = (json.dumps(manifest, indent=2, sort_keys=True) + "\n").encode("utf-8")
        if show_progress:
            print("Writing Web launcher and publishing package...", flush=True)
        uses_physics_worker = write_launcher(launcher, stage, suffix, encode, manifest_bytes, wasm32_launcher)
        write_deployment_config(stage, suffix, uses_physics_worker)
        if project:
            report = Path(temporary) / "resources.json"
            write_resource_report(report, project, original_engine, paths.get(engine), files, startup_names, shader_counts,
                                  manifest_bytes)
        publish_native_release(str(stage), str(output))
        if project:
            os.replace(report, output.with_name(output.name + ".resources.json"))
    return len(paths), startup_size


def main():
    compression = os.getenv("CRY_WEB_PACKAGE_COMPRESSION", "none")
    resource_profile = os.getenv("CRY_WEB_PACKAGE_RESOURCES", "auto")
    parser = argparse.ArgumentParser(description=__doc__)
    if sys.argv[1:2] == ["--prepare-sandbox-dependencies"]:
        parser.add_argument("--layout", type=Path, required=True)
        args = parser.parse_args(sys.argv[2:])
        print("Checking Python dependencies for Web packaging...", flush=True)
        try:
            prepare_sandbox_dependencies(compression, resource_profile, load_web_layout(args.layout))
        except (ImportError, OSError, ValueError, subprocess.CalledProcessError) as error:
            parser.exit(1, f"Could not prepare Sandbox packaging dependencies with {sys.executable}: {error}\n")
        return

    parser.add_argument("--launcher", type=Path, required=True)
    parser.add_argument("--wasm32-launcher", type=Path, help="Companion launcher built with -sMEMORY64=2")
    parser.add_argument("--resources", type=Path, required=True)
    parser.add_argument("--layout", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--shaders", type=Path, help="WebGPU shader cache pak or compiled shader directory")
    parser.add_argument("--startup-budget", type=int, required=True, help="Maximum startup resource bytes")
    parser.add_argument("--resident-budget", type=int, help="Override the project's default resident resource budget in bytes")
    parser.add_argument("--compression", choices=COMPRESSION_FORMATS, default=compression,
                        help="HTTP publishing compression (brotli is quality 6)")
    parser.add_argument("--resource-profile", choices=("auto",) + RESOURCE_PROFILES, default=resource_profile)
    parser.add_argument("--project-type", choices=("gamesdk", "standalone"), help="Type of the linked game project")
    parser.add_argument("--linked-modules", type=lambda names: names.split(","),
                        help="Comma-separated CMake targets linked into the selected WebLauncher")
    parser.add_argument("--progress", action="store_true", help="Print packaging stages as they begin")
    args = parser.parse_args()
    try:
        count, startup = publish_web(args.launcher, args.resources, args.layout, args.output, args.startup_budget,
                                     args.shaders, args.resident_budget, args.compression, args.resource_profile, args.project_type,
                                     args.linked_modules, args.wasm32_launcher, show_progress=args.progress)
        print(f"Published {count} resources with HTTP compression {args.compression}, {startup} bytes needed before startup")
        if args.resource_profile.startswith("project"):
            print("Web resource report:", args.output.with_name(args.output.name + ".resources.json"))
    except (OSError, ValueError, BadZipFile) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()

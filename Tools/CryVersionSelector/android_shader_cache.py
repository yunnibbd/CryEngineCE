"""Cook the Android Vulkan shader variants with the native Windows renderer."""

import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZIP_STORED, ZipFile

from build_gameui_shader_pak import decode_lookup


CACHE_PREFIX = "shaders/cache/vulkan/"
PROGRAM_HEADER = struct.Struct("<4siiI")
SHADER_BIN_HEADER = struct.Struct("<4sIHHIIII")
ANDROID_CORE_PROGRAMS = frozenset({
    CACHE_PREFIX + "cgvshaders/mobilecomposition@lightingmobilevs",
    CACHE_PREFIX + "cgpshaders/mobilecomposition@lightingmobileps",
    CACHE_PREFIX + "cgvshaders/mobilecomposition@lightingmobilesunvs",
    CACHE_PREFIX + "cgpshaders/mobilecomposition@lightingmobilesunps",
    CACHE_PREFIX + "cgpshaders/mobilecomposition@exposuremobileps",
    CACHE_PREFIX + "cgpshaders/mobilecomposition@oceanmobileps",
    CACHE_PREFIX + "cgpshaders/mobilecomposition@tonemappingmobileandroidps",
})
MOBILE_COMPOSITION_SOURCE = "Shaders/HWScripts/CryFX/MobileComposition.cfx"
ANDROID_COMPOSITION_EXTENSION = "Code/Launcher/AndroidLauncher/MobileCompositionAndroid.cfi"
ANDROID_SHADER_SOURCES = (
    MOBILE_COMPOSITION_SOURCE,
    "Shaders/HWScripts/CryFX/UI2D.cfx",
)


def prepare_android_shader_sources(engine, output):
    stock = engine / "Engine/shaders.pak"
    with ZipFile(stock) as archive:
        packed_sources = set(archive.namelist())
        updates = {}
        for name in ANDROID_SHADER_SOURCES:
            source = engine / "Engine" / name
            if source.is_file():
                code = source.read_bytes()
            elif name in packed_sources:
                code = archive.read(name)
            else:
                continue
            if name == MOBILE_COMPOSITION_SOURCE:
                code += b"\n" + (engine / ANDROID_COMPOSITION_EXTENSION).read_bytes()
            if name not in packed_sources or archive.read(name) != code:
                updates[name] = code
        if not updates:
            return stock

        fingerprint = hashlib.sha256(stock.read_bytes())
        for name, code in updates.items():
            fingerprint.update(name.encode("ascii"))
            fingerprint.update(hashlib.sha256(code).digest())
        result = output / "ShaderSources" / fingerprint.hexdigest() / stock.name
        if result.is_file():
            return result

        result.parent.mkdir(parents=True, exist_ok=True)
        with TemporaryDirectory(dir=result.parent) as temporary:
            staged = Path(temporary) / stock.name
            with ZipFile(staged, "w") as merged:
                for entry in archive.infolist():
                    name = entry.filename
                    data = updates[name] if name in updates else archive.read(entry)
                    merged.writestr(entry, data)
                for name, code in updates.items():
                    if name not in packed_sources:
                        merged.writestr(name, code)
            staged.replace(result)
        return result


def write_pak(cache_dir, archive_path):
    lookup = cache_dir / "lookupdata.bin"
    decode_lookup(lookup.read_bytes())
    missing_programs = set(ANDROID_CORE_PROGRAMS)
    with ZipFile(archive_path, "w", ZIP_STORED) as archive:
        for path in sorted(cache_dir.rglob("*")):
            if not path.is_file():
                continue
            if path != lookup and path.suffix.lower() not in {".cfxb", ".cfib"}:
                with path.open("rb") as program:
                    header = program.read(PROGRAM_HEADER.size)
                if len(header) != PROGRAM_HEADER.size:
                    continue
                signature, _, count, directory = PROGRAM_HEADER.unpack(header)
                if signature != b"CPCK" or count <= 0 or not PROGRAM_HEADER.size <= directory < path.stat().st_size:
                    continue
            name = CACHE_PREFIX + path.relative_to(cache_dir).as_posix().lower()
            missing_programs.discard(name)
            archive.write(path, name)
    if missing_programs:
        missing = ", ".join(sorted(missing_programs))
        raise ValueError(f"The Android Vulkan cache is missing compiled programs: {missing}")


def seed_shader_cache(stock_pak, user, requests):
    effects = {line.split(">", 1)[-1].split("@", 1)[0].lower() for line in requests}
    with ZipFile(stock_pak) as archive:
        for entry in archive.infolist():
            if not entry.filename.lower().startswith(CACHE_PREFIX):
                continue
            path = Path(archive.extract(entry, user))
            if path.suffix.lower() != ".cfxb" or path.stem.lower() not in effects:
                continue

            # Fragment indices from the desktop feature set are not portable.
            # Keep the shader tokens and recalculate the indices in the mobile cook.
            with path.open("r+b") as shader:
                magic, _, _, _, strings, params, token_count, _ = SHADER_BIN_HEADER.unpack(
                    shader.read(SHADER_BIN_HEADER.size))
                if (magic != b"FXB0" or strings != SHADER_BIN_HEADER.size + 4 * token_count
                        or not strings <= params <= path.stat().st_size):
                    raise ValueError(f"Invalid Vulkan shader binary in {stock_pak}: {entry.filename}")
                shader.truncate(params)


def cook_android_vulkan(engine, output, project_root, source_pak, *, include_gamesdk=False):
    if os.name != "nt":
        raise ValueError("Cooking Vulkan shaders requires the Windows shader host. Supply CRY_ANDROID_SHADER_CACHE.")

    request_paths = [engine / "Code/Launcher/AndroidLauncher/ShaderList_Vulkan.txt"]
    if include_gamesdk:
        request_paths.append(engine / "Code/GameSDK/Resources/AndroidVulkanShaderList.txt")
    project_requests = project_root / "Shaders/AndroidVulkanShaderList.txt"
    if project_requests.is_file():
        request_paths.append(project_requests)
    requests = sorted({line.strip() for path in request_paths for line in path.read_text(encoding="utf-8-sig").splitlines()
                       if line.strip() and not line.lstrip().startswith("//")})
    request_text = "\n".join(requests) + "\n"

    host = engine / "bin/win_x64"
    required = ["ShaderCacheGen.exe", "CrySystem.dll", "CryRenderVulkan.dll"]
    optional = ["dxcompiler.dll", "vulkan-1.dll", "ProfilerCore64.dll", "dbghelp.dll", "dbgcore.dll"]
    optional = [name for name in optional if (host / name).is_file()]
    dxc_relative = Path("Tools/RemoteShaderCompiler/Compiler/SPIRV/V006/dxc")
    dxc = engine / dxc_relative
    stock_pak = engine / "Engine/shadercache.pak"
    ext_files = sorted((engine / "Engine/Shaders").glob("*.ext"))
    inputs = [Path(__file__), source_pak, stock_pak, dxc / "dxc.exe", dxc / "dxcompiler.dll",
              *(host / name for name in required + optional), *ext_files]
    fingerprint = hashlib.sha256(request_text.encode("utf-8"))
    for path in inputs:
        with path.open("rb") as stream:
            for block in iter(lambda: stream.read(1024 * 1024), b""):
                fingerprint.update(block)

    cache = output / "Vulkan" / fingerprint.hexdigest() / "ShaderCache.pak"
    if cache.is_file():
        print(f"Using cooked Android Vulkan cache {cache}", flush=True)
        return cache
    cache.parent.mkdir(parents=True, exist_ok=True)

    with TemporaryDirectory(prefix="cry-vk-", dir=output) as directory:
        work = Path(directory)
        bin_dir = work / "bin/win_x64"
        bin_dir.mkdir(parents=True)
        for name in required + optional:
            shutil.copy2(host / name, bin_dir / name)
        shutil.copytree(dxc, work / dxc_relative)
        shutil.copy2(engine / "cryengine.cryengine", work / "cryengine.cryengine")

        shader_source = work / "Engine"
        with ZipFile(source_pak) as archive:
            archive.extractall(shader_source)
        for path in ext_files:
            destination = shader_source / "Shaders" / path.name
            if not destination.is_file():
                shutil.copy2(path, destination)

        # Seed the user cache so the engine appends the mobile permutations to
        # the same program resources and rewrites their lookup table together.
        shaders = work / "user/shaders"
        shaders.mkdir(parents=True)
        seed_shader_cache(stock_pak, work / "user", requests)
        (shaders / "shaderlist.txt").write_text(request_text, encoding="utf-8")
        (work / "Assets").mkdir()
        project = work / "Cook.cryproject"
        project.write_text(json.dumps({
            "version": 4,
            "info": {"name": "Android Vulkan Shader Cook", "guid": "1d8fa2f0-9597-4fcb-8cd0-f457a170c54c"},
            "content": {"assets": ["Assets"], "code": [], "libs": []},
            "require": {"engine": ".", "plugins": []},
            "console_variables": {
                "r_Driver": "VK", "r_ShaderTarget": "VULKAN", "r_VkShaderCompiler": "DXC",
                "r_ShadersAllowCompilation": "1", "r_ShadersAsyncCompiling": "0",
                "r_ShadersRemoteCompiler": "0", "r_ShadersSubmitRequestline": "0",
                "r_ShadersUseInstanceLookUpTable": "1", "r_ShadersUserFolder": "1",
                "r_MultiThreaded": "0", "sys_no_crash_dialog": "1", "sys_asserts": "0", "sys_vr_support": "0",
            },
        }), encoding="utf-8")

        print(f"Cooking {len(requests)} Android Vulkan shader requests", flush=True)
        log = cache.with_name("ShaderCacheGen.log")
        with log.open("wb") as console:
            result = subprocess.run([
                str(bin_dir / "ShaderCacheGen.exe"), "-devmode", "-project", str(project),
                "-skipinput", "-unattended", "-shadercache-local-user", "-shadercache-android-vulkan",
            ], cwd=work, stdout=console, stderr=subprocess.STDOUT,
                creationflags=subprocess.CREATE_NO_WINDOW, timeout=240)
        report = log.read_text(encoding="utf-8", errors="replace")
        if "Using Android Vulkan shader features" not in report:
            raise ValueError(f"The shader host could not select the Android Vulkan feature set. "
                             f"Rebuild Windows Profile CryRenderVulkan and check {log}")
        summary = re.search(r"^Combinations: \(Material: (\d+), Processed: \d+; Compiled: \d+;", report, re.MULTILINE)
        # Vulkan ShaderCacheGen can return 1 during shutdown after flushing the cache.
        if (result.returncode not in (0, 1) or not summary or int(summary.group(1)) != len(requests)
                or "System Shutdown" not in report or "Couldn't compile HW shader 'MobileComposition@" in report):
            raise ValueError(f"Vulkan shader cook did not complete. See {log}")
        archive_path = work / "ShaderCache.pak"
        write_pak(shaders / "cache/vulkan", archive_path)
        archive_path.replace(cache)
    return cache

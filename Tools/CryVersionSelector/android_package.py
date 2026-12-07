"""Stage a CryEngine project and its native libraries, then build its debug APK."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
from zipfile import ZIP_STORED, ZipFile, ZipInfo

from android_shader_cache import ANDROID_CORE_PROGRAMS, cook_android_vulkan, prepare_android_shader_sources


def find_android_sdk(explicit):
    candidates = [explicit, os.environ.get("ANDROID_HOME"), os.environ.get("ANDROID_SDK_ROOT")]
    if os.name == "nt":
        if os.environ.get("LOCALAPPDATA"):
            candidates.append(Path(os.environ["LOCALAPPDATA"]) / "Android/Sdk")
        if os.environ.get("ProgramFiles(x86)"):
            candidates.append(Path(os.environ["ProgramFiles(x86)"]) / "Android/android-sdk")
    elif sys.platform == "darwin":
        candidates.append(Path.home() / "Library/Android/sdk")
    else:
        candidates.append(Path.home() / "Android/Sdk")
    for candidate in filter(None, candidates):
        sdk = Path(candidate).resolve()
        if (sdk / "platforms/android-35/android.jar").is_file():
            return sdk
    raise ValueError("Android SDK platform 35 is required. Set ANDROID_HOME to its SDK directory.")


def find_java(explicit):
    candidates = [explicit, os.environ.get("JAVA_HOME")]
    java_on_path = shutil.which("java")
    if java_on_path:
        candidates.append(Path(java_on_path).resolve().parent.parent)
    if os.name == "nt":
        program_files = Path(os.environ["ProgramFiles"])
        candidates.extend(sorted((program_files / "Java").glob("jdk-17*"), reverse=True))
        candidates.extend(sorted((Path(os.environ["ProgramFiles(x86)"]) / "Android/openjdk").glob("jdk-17*"),
                                 reverse=True))
    java_name = "java.exe" if os.name == "nt" else "java"
    for candidate in filter(None, candidates):
        home = Path(candidate).resolve()
        release = home / "release"
        if (home / "bin" / java_name).is_file() and release.is_file():
            if re.search(r'^JAVA_VERSION="17[."]', release.read_text(encoding="utf-8"), re.MULTILINE):
                return home / "bin" / java_name
    raise ValueError("JDK 17 is required. Set CRY_ANDROID_JAVA_HOME or JAVA_HOME.")


def cook_environment_probes(engine, stage, files):
    rc = engine / "Tools/rc/rc.exe"
    if os.name != "nt" or not rc.is_file():
        return

    for name, target in list(files.items()):
        if not name.endswith("_cm.dds") or "/cubemaps/" not in name:
            continue
        source = target.with_suffix(".tif")
        if not source.is_file():
            continue
        with target.open("rb") as texture:
            header = texture.read(132)
        if len(header) == 132 and header[84:88] == b"DX10" and struct.unpack_from("<I", header, 128)[0] == 67:
            continue

        inputs = hashlib.sha256(source.read_bytes())
        for tool in (rc, rc.with_name("rc.ini"), rc.with_name("ResourceCompilerImage.dll")):
            inputs.update(hashlib.sha256(tool.read_bytes()).digest())
        output = stage.parent / "probes" / inputs.hexdigest()
        specular = output / (source.stem + ".dds")
        diffuse = output / (source.stem + "_diff.dds")
        if not (specular.is_file() and diffuse.is_file()):
            output.mkdir(parents=True, exist_ok=True)
            with (output / "rc.log").open("wb") as log:
                subprocess.run([
                    str(rc), str(source), "/p=pc", "/preset=EnvironmentProbeHDR",
                    "/pixelformat=R9G9B9E5", f"/targetroot={output}", "/refresh", "/userdialog=0",
                ], cwd=output, stdout=log, stderr=subprocess.STDOUT, check=True)
        if not (specular.is_file() and diffuse.is_file()):
            raise ValueError(f"Resource Compiler did not produce both Android probe textures for {source}")
        files[name] = specular
        files[name[:-4] + "_diff.dds"] = diffuse


def uses_gamesdk(project, game_plugin):
    libraries = (entry.get("shared", {}).get("any", "") for entry in project.get("content", {}).get("libs", []))
    plugins = (entry.get("path", "") for entry in project.get("require", {}).get("plugins", []))
    return any(Path(path.replace("\\", "/")).stem.lower() == "crygamesdk"
               for path in (game_plugin or "", *libraries, *plugins))


def write_archive(project_root, project, engine, stage, game_plugin, shader_cache=None, shader_sources=None):
    project_name = project["info"]["name"]
    plugins = project.get("require", {}).get("plugins", [])
    for plugin in plugins:
        filename = plugin.get("path", "").replace("\\", "/").rsplit("/", 1)[-1]
        if filename.lower() == "game.dll":
            plugin["path"] = game_plugin or project_name
    uses_game_ui = any(Path(plugin.get("path", "").replace("\\", "/")).stem.lower() == "crygameui"
                       for plugin in plugins)

    engine_assets = engine / "Engine"
    shader_cache = shader_cache or engine_assets / "shadercache.pak"
    with ZipFile(shader_cache) as cache:
        programs = {name.lower() for name in cache.namelist()}
    required_programs = set(ANDROID_CORE_PROGRAMS)
    if uses_game_ui:
        required_programs.add("shaders/cache/vulkan/cgvshaders/ui2d@ui2dvs")
        required_programs.update("shaders/cache/vulkan/cgpshaders/ui2d@" + name for name in (
            "ui2dps", "ui2dalphaps", "ui2dsdfps", "ui2dmaskps", "ui2dcompositeps"))
    if required_programs - programs:
        raise ValueError(f"The Vulkan cache {shader_cache} needs to be cooked with the current Android shaders")

    files = {}
    for pak in engine_assets.glob("*.pak"):
        name = pak.name.lower()
        # The desktop GameUI overlay has its own token headers and lookup table.
        # Keep the Vulkan programs and their lookup table from the same cook.
        if name not in {"z_gameui_shadercache.pak", "shadercache.pak", "shaders.pak",
                        "shadercachestartup.pak", "shadersbin.pak"}:
            files[f"engine/{name}"] = pak
    files["engine/shadercache.pak"] = shader_cache
    files["engine/shaders.pak"] = shader_sources or engine_assets / "shaders.pak"
    if uses_game_ui:
        for directory in ("GameUI", "Fonts"):
            for source in (engine_assets / directory).rglob("*"):
                if source.is_file() and source.suffix.lower() not in {".cryasset", ".tif", ".tiff"}:
                    files[source.relative_to(engine).as_posix().lower()] = source
    asset_paths = project["content"]["assets"]
    for name in asset_paths:
        folder = (project_root / name).resolve()
        folder.relative_to(project_root)
        if not folder.is_dir() or folder == project_root:
            raise ValueError(f"Invalid project asset directory {folder}")
        for source in folder.rglob("*"):
            if source.is_file() and source.suffix.lower() not in {".cryasset", ".tif", ".tiff", ".lyr", ".level"}:
                relative = source.relative_to(project_root).as_posix().lower()
                if relative in files and files[relative] != source:
                    raise ValueError(f"Multiple Android assets resolve to {relative}")
                files[relative] = source
    project["content"]["assets"] = [name.lower() for name in asset_paths]
    cook_environment_probes(engine, stage, files)

    config_file = project_root / "system.cfg"
    config = config_file.read_bytes() if config_file.is_file() else b""
    config += b"\nr_Driver = VK\nr_ShadersRemoteCompiler = 0\nr_ShadersAllowCompilation = 0\n"

    asset_dir = stage / "assets"
    asset_dir.mkdir(parents=True, exist_ok=True)
    pending = asset_dir / "project.zip.tmp"
    with ZipFile(pending, "w", compression=ZIP_STORED) as archive:
        archive.writestr(ZipInfo("game.cryproject"), json.dumps(project, ensure_ascii=False).encode("utf-8"))
        archive.writestr(ZipInfo("system.cfg"), config)
        for name, source in sorted(files.items()):
            archive.write(source, name)
    with pending.open("rb") as stream:
        digest = hashlib.sha256()
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    pending.replace(asset_dir / "project.zip")
    (asset_dir / "project.sha256").write_text(digest.hexdigest() + "\n", encoding="ascii")
    return project_name


def package(args):
    sdk = find_android_sdk(args.sdk)
    java = find_java(args.java)
    engine = args.engine.resolve()
    project_file = args.project.resolve()
    project = json.loads(project_file.read_text(encoding="utf-8-sig"))
    output = args.output.resolve()
    stage = output / "staging"
    native_dir = stage / "jniLibs" / args.abi
    native_dir.mkdir(parents=True, exist_ok=True)
    libraries = set()
    for library in args.library:
        shutil.copy2(library, native_dir / library.name)
        libraries.add(library.name)
    for library in native_dir.glob("*.so"):
        if library.name not in libraries:
            library.unlink()

    shader_sources = prepare_android_shader_sources(engine, output)
    shader_cache = args.shader_cache or cook_android_vulkan(
        engine, output, project_file.parent, shader_sources, include_gamesdk=uses_gamesdk(project, args.game_plugin))
    name = write_archive(project_file.parent, project, engine, stage, args.game_plugin, shader_cache, shader_sources)
    id_suffix = re.sub(r"[^a-z0-9_]", "_", name.lower())
    app_id = args.application_id or f"com.cryengine.game.{id_suffix if id_suffix.isidentifier() else 'launcher'}"
    launcher = engine / "Code/Launcher/AndroidLauncher"
    java_sources = stage / "java"
    java_sources.mkdir(exist_ok=True)
    for source in launcher.glob("*.java"):
        shutil.copy2(source, java_sources / source.name)

    gradle = launcher / "Gradle"
    wrapper = gradle / "gradle/wrapper/gradle-wrapper.jar"
    env = dict(os.environ, ANDROID_HOME=str(sdk), ANDROID_SDK_ROOT=str(sdk), JAVA_HOME=str(java.parent.parent))
    subprocess.run([
        str(java), "-classpath", str(wrapper), "org.gradle.wrapper.GradleWrapperMain",
        "--project-dir", str(gradle), "--project-cache-dir", str(output / "gradle-cache"),
        "--console=plain", "clean", "assembleDebug",
        f"-PcryAndroidStaging={stage}", f"-PcryAndroidNdk={args.ndk}",
        f"-PcryAndroidApplicationId={app_id}", f"-PcryAndroidApplicationName={name}",
    ], cwd=gradle, env=env, check=True)

    apk = output / "gradle-build/outputs/apk/debug/CryEngineLauncher-debug.apk"
    result = output / "AndroidLauncher-debug.apk"
    shutil.copy2(apk, result)
    print(f"Android APK {result}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine", type=Path, required=True)
    parser.add_argument("--project", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--ndk", type=Path, required=True)
    parser.add_argument("--abi", required=True)
    parser.add_argument("--library", type=Path, action="append", required=True)
    parser.add_argument("--sdk", type=Path)
    parser.add_argument("--java", type=Path)
    parser.add_argument("--application-id")
    parser.add_argument("--game-plugin")
    parser.add_argument("--shader-cache", type=Path)
    try:
        package(parser.parse_args())
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
        sys.exit(f"Android packaging failed: {error}")


if __name__ == "__main__":
    main()

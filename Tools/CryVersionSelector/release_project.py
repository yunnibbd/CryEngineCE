#!python3
"""
This script combines the required engine and project files into a single
directory.
It also creates .pak files from the asset directory and writes an
appropriate system.cfg.
"""
import os
import copy
import sys
import shutil
import stat
import fnmatch
import hashlib
import json
import shlex
import subprocess
import platform
from xml.etree import ElementTree
from struct import Struct
from tempfile import NamedTemporaryFile, mkdtemp
from zipfile import BadZipFile, ZIP_STORED, ZipFile, ZipInfo
import cryplugin
import cryproject
import cryregistry
import crypath

WEBGPU_SHADER_CACHE = "Shaders/WebGPU/ShaderCache.pak"
METAL_SHADER_CACHE = "Shaders/Metal/ShaderCache.pak"

HAS_WIN_MODULES = True
try:
    import ctypes
except ImportError:
    HAS_WIN_MODULES = False

DEFAULT_CONFIGURATIONS = [
    ("win_x64:Profile", os.path.join("bin", "win_x64")),
    ("win_x64:Release", os.path.join("bin", "win_x64_release")),
    ("win_x86:Profile", os.path.join("bin", "win_x86")),
    ("win_x86:Release", os.path.join("bin", "win_x86_release")),
    ("linux_x64_clang:Profile", os.path.join("bin", "linux_x64_clang")),
    ("linux_x64_clang:Release", os.path.join(
        "bin", "linux_x64_clang_release")),
    ("linux_x64_gcc:Profile", os.path.join("bin", "linux_x64_gcc")),
    ("linux_x64_gcc:Release", os.path.join("bin", "linux_x64_gcc_release"))
]

CONFIGURATION_PLATFORM_LOOKUP = {
    "win_x64:Debug": "Windows",
    "win_x64:Profile": "Windows",
    "win_x64:Release": "Windows",
    "win_x86:Debug": "Windows",
    "win_x86:Profile": "Windows",
    "win_x86:Release": "Windows",
    "linux_x64_clang:Profile": "Linux",
    "linux_x64_clang:Release": "Linux",
    "linux_x64_gcc:Profile": "Linux",
    "linux_x64_gcc:Release": "Linux",
}

CONFIGURATION_BUILD_TARGET_LOOKUP = {
    "win_x64:Debug": "win_x64",
    "win_x64:Profile": "win_x64",
    "win_x64:Release": "win_x64",
    "win_x86:Debug": "win_x86",
    "win_x86:Profile": "win_x86",
    "win_x86:Release": "win_x86",
    "linux_x64_clang:Profile": "linux_x64",
    "linux_x64_clang:Release": "linux_x64",
    "linux_x64_gcc:Profile": "linux_x64",
    "linux_x64_gcc:Release": "linux_x64",
}

# "\\\\?\\" is added to make sure copying doesn't crash on Windows
# because the path gets too long for some files.
LONG_PATH_PREFIX = "\\\\?\\" if platform.system() == "Windows" else ""


def default_package_path(project_path, project):
    return os.path.join(project_path, '{}_package'.format(project.name()))


def run(project_file):
    """
    Entry point for setting up the process to release a packaged build.
    """
    # Path to the project file as created by the launcher
    # Engine and project path are derivable from this.
    project = cryproject.CryProject()
    try:
        project.load(project_file)
    except Exception:
        print("Unable to read project file %s" % (project_file))
        raise

    # The path the folder that contains the .cryproject file.
    project_path = os.path.normpath(os.path.dirname(project_file))
    project_path_long = LONG_PATH_PREFIX + project_path

    # The path to the engine that is being used by the project.
    engine_path = crypath.get_engine_path()
    engine_path_long = LONG_PATH_PREFIX + engine_path

    # Path to which the game is to be exported.
    export_path = default_package_path(project_path, project)

    configurations = get_available_configurations(engine_path)
    if not configurations:
        print("Unable to find a valid engine configuration. Make sure to "
              "build your engine to the following locations.")
        for key, value in DEFAULT_CONFIGURATIONS:
            print("Configuration: {} \n Location: {}".format(key, value))
        print("Press Enter to exit")
        input()
        return

    # configuration is returned as
    # (export_path, config_name, config_bin_folder, include_symbols)
    import release_project_gui
    configuration = release_project_gui.configure_build(
        export_path, configurations)
    if not configuration:
        # No configuration selected. Most likely because the user closed
        # the window, so close this as well.
        return

    release_path = os.path.abspath(configuration[0])
    config_type = configuration[1]
    bin_path = os.path.normpath(configuration[2])
    include_symbols = configuration[3]
    bit_type = CONFIGURATION_BUILD_TARGET_LOOKUP[config_type]
    project.validate_native_plugins()
    native_ui = uses_native_game_ui(project)
    d3d11 = uses_d3d11_game_sdk(project, engine_path, bin_path, config_type)
    staged_release = native_ui or d3d11

    print("Packaging project {}".format(project.name()))
    print("Configuration: {}".format(config_type))
    print("Debug symbols are {}".format(
        "included" if include_symbols else "excluded"))
    print("Building to: {}".format(release_path))

    export_path = release_path
    if staged_release:
        parent = os.path.dirname(release_path)
        os.makedirs(parent, exist_ok=True)
        export_path = mkdtemp(prefix='.cry-release-', dir=parent)
    export_path_long = LONG_PATH_PREFIX + export_path

    task_list = []

    if not staged_release and os.path.exists(export_path_long):
        task_list.append(("Deleting previous build...",
                          delete_previous_build, export_path_long))

    task_list.append(("Packaging custom engine assets...",
                      package_engine_assets, engine_path, export_path, native_ui))
    task_list.append(("Copying default engine assets...",
                      copy_engine_assets, engine_path_long, export_path_long, native_ui))
    task_list.append(("Checking engine resource packages...",
                      verify_engine_paks, export_path_long))
    if d3d11:
        task_list.append(("Preparing and checking the D3D11 shader cache...",
                          package_d3d11_shaders, engine_path, project_path, project.asset_dir(), export_path))
    task_list.append(("Copying engine binaries...", copy_engine_binaries,
                      engine_path_long, export_path_long, bin_path,
                      include_symbols, native_ui))

    task_list.append((
        "Copying game binaries...", copy_project_plugins, project,
        project_path, export_path, bin_path, config_type, include_symbols))
    task_list.append((
        "Copying shared libraries...", copy_libs,
        project, project_path, export_path, bin_path, bit_type, include_symbols))
    if d3d11:
        task_list.append(("Checking the GameSDK runtime...", ensure_game_sdk_runtime,
                          engine_path, export_path, bin_path, include_symbols))
    task_list.append((
        "Copying existing game asset packages...",
        copy_assets, project, project_path_long, export_path_long))
    task_list.append((
        "Packaging game assets...", package_assets,
        project, engine_path, project_path, export_path))
    task_list.append((
        "Cleaning up temp folders...",
        delete_temp_folders, engine_path_long, project_path_long))
    task_list.append((
        "Creating config files...", create_config, project_file, export_path,
        bin_path, config_type))
    task_list.append(("Checking native binaries...", verify_native_binaries, export_path, bin_path))
    if native_ui:
        task_list.append((
            "Recording native UI package contents...", write_native_ui_manifest,
            project, engine_path, project_path, export_path, config_type))
    if staged_release:
        task_list.append((
            "Publishing the complete package...", publish_native_release,
            export_path_long, LONG_PATH_PREFIX + release_path))

    i = 0
    count = len(task_list)
    try:
        for task in task_list:
            description = task[0]
            print(description)
            set_title("{}% {}".format(int(get_percentage(i, count)), description))
            task[1](*task[2:])
            i += 1
    finally:
        if staged_release and os.path.isdir(export_path_long):
            delete_previous_build(export_path_long)

    set_title("100% Build packaged successfully")
    print("Build packaged successfully")
    print("Press Enter to exit")
    input()


def publish_native_release(staged_path, release_path):
    """Keep the previous engine and paks together for rollback."""
    backup = None
    if os.path.lexists(release_path):
        if not os.path.isdir(release_path) or os.path.islink(release_path):
            raise NotADirectoryError(release_path)
        backup = mkdtemp(prefix=os.path.basename(release_path) + '.previous-',
                         dir=os.path.dirname(release_path))
        previous = os.path.join(backup, 'package')
        try:
            os.replace(release_path, previous)
        except OSError:
            os.rmdir(backup)
            raise

    try:
        os.replace(staged_path, release_path)
    except OSError:
        if backup is not None:
            os.replace(previous, release_path)
            os.rmdir(backup)
        raise

    if backup is not None:
        print("Previous package kept at '{}'".format(previous))


def write_native_ui_manifest(project, engine_path, project_path, export_path, configuration):
    """Record the exact packages and source dependencies of a native UI release."""
    try:
        revision = subprocess.check_output(
            ["git", "-C", engine_path, "describe", "--always", "--dirty"],
            stderr=subprocess.DEVNULL, universal_newlines=True).strip()
    except (OSError, subprocess.CalledProcessError):
        revision = None

    packages = {}
    fonts = []
    native_assets = []
    for root, _, files in os.walk(export_path):
        for name in files:
            if not name.lower().endswith(".pak"):
                continue
            path = os.path.join(root, name)
            relative = os.path.relpath(path, export_path).replace("\\", "/")
            digest = hashlib.sha256()
            with open(path, "rb") as source:
                for block in iter(lambda: source.read(1024 * 1024), b""):
                    digest.update(block)
            packages[relative] = {"size": os.path.getsize(path), "sha256": digest.hexdigest()}
            try:
                with ZipFile(path) as package:
                    for member in package.namelist():
                        entry = {"pak": relative, "path": member.replace("\\", "/")}
                        if member.lower().endswith((".uicanvas", ".uiwidget", ".uistyle")):
                            native_assets.append(entry)
                        elif member.lower().endswith((".ttf", ".otf")):
                            fonts.append(entry)
            except BadZipFile:
                # Opaque prebuilt packages still have a verifiable byte hash.
                continue

    dependencies = {}
    roots = (("", os.path.join(project_path, project.asset_dir())),
             ("%ENGINE%/", os.path.join(engine_path, "Engine")))
    for prefix, assets in roots:
        for root, _, files in os.walk(assets):
            for name in files:
                if not name.lower().endswith((".uicanvas.cryasset", ".uiwidget.cryasset", ".uistyle.cryasset")):
                    continue
                path = os.path.join(root, name)
                relative = os.path.relpath(path, assets).replace("\\", "/")
                metadata = ElementTree.parse(path).getroot()
                dependencies[prefix + relative[:-len(".cryasset")]] = sorted(
                    node.text for node in metadata.findall("./Dependencies/Path") if node.text)

    sort_entry = lambda entry: (entry["pak"], entry["path"])
    manifest = {
        "project": project.name(), "configuration": configuration, "engineRevision": revision,
        "packages": packages, "nativeAssets": sorted(native_assets, key=sort_entry),
        "fonts": sorted(fonts, key=sort_entry), "sourceDependencies": dependencies,
    }
    with open(os.path.join(export_path, "native-ui-manifest.json"), "w", encoding="utf-8") as output:
        json.dump(manifest, output, ensure_ascii=False, indent=2, sort_keys=True)
        output.write("\n")


def is_windows_debug_launcher(path):
    if sys.platform != "win32" or not HAS_WIN_MODULES:
        return False
    version = ctypes.WinDLL("version")
    version.GetFileVersionInfoSizeW.argtypes = (ctypes.c_wchar_p, ctypes.c_void_p)
    version.GetFileVersionInfoW.argtypes = (ctypes.c_wchar_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_void_p)
    version.VerQueryValueW.argtypes = (ctypes.c_void_p, ctypes.c_wchar_p, ctypes.POINTER(ctypes.c_void_p),
                                      ctypes.POINTER(ctypes.c_uint32))
    size = version.GetFileVersionInfoSizeW(path, None)
    if not size:
        return False
    data = ctypes.create_string_buffer(size)
    info = ctypes.c_void_p()
    length = ctypes.c_uint32()
    if not version.GetFileVersionInfoW(path, 0, size, data):
        return False
    if not version.VerQueryValueW(data, "\\", ctypes.byref(info), ctypes.byref(length)) or length.value < 52:
        return False
    # VS_FIXEDFILEINFO contains thirteen DWORDs. The flag mask and value are fields 6 and 7.
    fields = ctypes.cast(info, ctypes.POINTER(ctypes.c_uint32))
    return fields[0] == 0xFEEF04BD and bool(fields[6] & fields[7] & 1)


def get_available_configurations(engine_path):
    """
    Returns the configurations that are available for this engine.
    """
    available_configurations = []
    for key, value in DEFAULT_CONFIGURATIONS:
        win_path = os.path.join(engine_path, value, "GameLauncher.exe")
        linux_path = os.path.join(engine_path, value, "GameLauncher")
        if os.path.isfile(win_path) or os.path.isfile(linux_path):
            # Visual Studio can place Debug and Profile in the same directory.
            if key.startswith("win_") and key.endswith(":Profile") and is_windows_debug_launcher(win_path):
                key = key.replace(":Profile", ":Debug")
            available_configurations.append((key, value))

    return available_configurations


def delete_previous_build(export_path):
    """
    Deletes the folder found at export_path, and properly handles deleting
    read-only files.
    """
    if os.path.exists(export_path):
        shutil.rmtree(export_path, onerror=on_rm_error)


def delete_temp_folders(engine_path, project_path):
    """
    Deletes the temporary folders created by RC.
    """
    delete_temp_engine_folder(engine_path)
    delete_temp_assets_folder(project_path)


def delete_temp_engine_folder(engine_path):
    """
    Deletes the temporary engine folder created by RC.
    """
    temp_dir = os.path.abspath(os.path.join(engine_path, "rc_out_PC"))
    if os.path.exists(temp_dir):
        os.chmod(temp_dir, stat.S_IWRITE)
        shutil.rmtree(temp_dir, onerror=on_rm_error)


def delete_temp_assets_folder(project_path):
    """
    Deletes the temporary assets folder created by RC.
    """
    temp_dir = os.path.abspath(os.path.join(
        project_path, "rc_out_PC"))
    if os.path.exists(temp_dir):
        os.chmod(temp_dir, stat.S_IWRITE)
        shutil.rmtree(temp_dir, onerror=on_rm_error)


def on_rm_error(func, path, exc_info):
    """
    Clears the read-only flag of the file at path, and unlinks it.
    :param func: The function that raised the exception.
    :param path: The path of the file that couldn't be removed.
    :param exc_info: The exception information returned by sys.exc_info().
    """
    os.chmod(path, stat.S_IWRITE)
    os.unlink(path)


def get_percentage(index, count):
    """
    Returns index / count but as a percentage from 0 - 100.
    """
    return (100.0 / count) * index


def set_title(title):
    """
    Sets the title of the command line window this runs in.
    """
    if not title:
        title = "Building..."

    # using the kernel32 should be better, but in case it's not working
    # it can switch to using os.system().
    if HAS_WIN_MODULES:
        try:
            kernel32 = ctypes.WinDLL('kernel32', use_last_error=True)
            if kernel32:
                kernel32.SetConsoleTitleW(u"{}".format(title))
        except Exception:
            os.system("title {}".format(title))
    else:
        os.system("title {}".format(title))


RETIRED_UI_MODULES = ("cryui", "cryfairygui", "cryscaleform")


def uses_native_game_ui(project):
    modules = {
        os.path.basename((plugin.get("path") or "").replace("\\", "/")).split(".", 1)[0].lower()
        for plugin in (project.plugins_list() or ())
    }
    modules = {module[3:] if module.startswith("lib") else module for module in modules}
    return "crygameui" in modules and not modules.intersection(RETIRED_UI_MODULES)


def copy_engine_binaries(engine_path, export_path, rel_dir, include_symbols, native_ui=False):
    """
    Copy a directory to its corresponding location in the export directory.
    :param engine_path: Current location of the files.
    :param export_path: Path to which the binaries should be exported.
    :param rel_dir: Path of the directory to copy, relative to *source_dir*.
    """
    copypaths = []

    excludes = ['imageformats**',
                'platforms**',
                'Qt*',
                'CryGameSDK*',
                'CryEngine.*.dll*',
                'Sandbox*',
                'ShaderCacheGen*',
                'icu*',
                'python27*',
                'LuaCompiler*',
                'Editor**',
                'PySide2*',
                'shiboken*',
                'crashrpt*',
                'CrashSender*',
                '*.mdb',
                '*.ilk',
                '*.exp',
                '*.lib',
                '*.xml',
                '*.ipdb',
                '*.iobj',
                'CryQt*',
                '_CryQt*',
                '*.pyd'
                ]

    if not include_symbols:
        excludes.append('*.pdb')

    pwd = os.getcwd()
    os.chdir(engine_path)
    for root, _, filenames in os.walk(rel_dir):
        for filename in filenames:
            copypaths.append(os.path.normpath(os.path.join(root, filename)))
    os.chdir(pwd)

    clean_dir = sanitize_for_fn(rel_dir)
    for path in copypaths:
        module = os.path.basename(path).lower().split(".", 1)[0]
        if module.startswith("lib"):
            module = module[3:]
        if is_retired_managed_file(path) or (native_ui and module in RETIRED_UI_MODULES):
            continue
        excluded = False
        for pattern in excludes:
            excluded = fnmatch.fnmatch(path, os.path.join(clean_dir, pattern))
            if excluded:
                break
        if excluded:
            continue
        destpath = os.path.normpath(os.path.join(export_path, path))
        os.makedirs(os.path.dirname(destpath), exist_ok=True)
        source = os.path.join(engine_path, path)
        if is_pe_binary(path):
            with open(source, "rb") as binary:
                if has_managed_header(binary):
                    continue
        shutil.copy(source, destpath)


def is_pe_binary(path):
    return path.lower().endswith((".dll", ".exe"))


def has_managed_header(binary):
    dos = binary.read(64)
    if len(dos) != 64 or dos[:2] != b"MZ":
        return False
    binary.seek(int.from_bytes(dos[60:64], "little"))
    coff = binary.read(24)
    if len(coff) != 24 or coff[:4] != b"PE\x00\x00":
        return False
    optional = binary.read(int.from_bytes(coff[20:22], "little"))
    # The CLR data directory is the 15th directory in PE32 and PE32+.
    clr = {b"\x0b\x01": 208, b"\x0b\x02": 224}.get(optional[:2])
    return clr is not None and len(optional) >= clr + 8 and any(optional[clr:clr + 4])


def verify_native_binaries(export_path, bin_path):
    for directory, _, filenames in os.walk(os.path.join(export_path, bin_path)):
        for filename in filenames:
            path = os.path.join(directory, filename)
            if is_retired_managed_file(os.path.relpath(path, export_path)):
                raise ValueError("Unsupported managed file in release: {}".format(path))
            if is_pe_binary(filename):
                with open(path, "rb") as binary:
                    if has_managed_header(binary):
                        raise ValueError("Unsupported managed binary in release: {}".format(path))


def run_command(command, silent=True):
    """
    Runs a command on the commandline.
    If silent is true, any output will not be printed unless an error occurs.
    """
    # Filter empty commands and convert the command to a string.
    command = list(filter(bool, command))
    command_str = ("".join("{} ".format(e) for e in command)).strip()

    # Using check_output here makes the command execute silently,
    # while still having the option to print the output in case of an error.
    try:
        if silent:
            subprocess.check_output(command_str, universal_newlines=True)
        else:
            subprocess.check_call(command_str)
    except subprocess.CalledProcessError as exception:
        if not exception.returncode == 0:
            print("Encountered an error while running command '{}'!".format(
                command_str))
            print(exception.output)
            return False

    return True


def package_engine_assets(engine_path, export_path, native_ui=False):
    """
    Runs the Resource Compiler on the engine assets following the
    instructions of engine_assets.xml. Outputs the
    .pak files in the Engine folder of the build.
    """

    rc_path = os.path.join(engine_path, "Tools", "rc", "rc.exe")
    rc_job_path = os.path.join(
        engine_path, "Tools", "CryVersionSelector", "rc_jobs",
        "engine_assets.xml")

    if os.path.isfile(rc_path) and os.path.isfile(rc_job_path):
        pwd = os.getcwd()
        os.chdir(engine_path)
        rc_cmd = ['"{}"'.format(rc_path),
                  '/job="{}"'.format(rc_job_path),
                  '/p=PC',
                  '/pak_root="{}"'.format(export_path),
                  '/IncludeShaderSource=1',
                  '/stripMetadata',
                  '/skipmissing']
        if native_ui:
            rc_cmd.extend(('/IncludeFairyGUIAssets=0', '/TargetHasEditor=0'))
        try:
            if not run_command(rc_cmd) and native_ui:
                raise RuntimeError("Native Game UI engine asset compilation failed")
        finally:
            os.chdir(pwd)
    else:
        if not os.path.isfile(rc_path):
            print("Unable to package the engine assets with the resource "
                  "compiler because '{}' is missing!".format(rc_path))
        else:
            print("Unable to package the engine assets with the resource "
                  "compiler because '{}' is missing!".format(rc_job_path))


def copy_engine_assets(engine_path, export_path, native_ui=False):
    """
    Copy the engine assets, making sure to avoid .cryasset.pak files.
    If the engine assets have already been packaged this function will
    not overwrite them.
    """
    srcpath = os.path.join(engine_path, 'engine')
    dstpath = os.path.join(export_path, 'engine')

    backend_caches = {WEBGPU_SHADER_CACHE.casefold(), METAL_SHADER_CACHE.casefold()}
    copy_release_paks(srcpath, dstpath, native_ui, excluded_paths=backend_caches)


def verify_engine_paks(export_path):
    required = {"engine.pak", "shaders.pak"}
    for directory in ("Engine", "engine"):
        path = os.path.join(export_path, directory)
        if os.path.isdir(path):
            with os.scandir(path) as entries:
                required.difference_update(entry.name.lower() for entry in entries
                                           if entry.is_file() and entry.stat().st_size > 0)
    if required:
        raise RuntimeError("Missing engine resource packages in '{}': {}. "
                           "Build the engine's RC target (OPTION_RC=ON) and check the resource compiler output."
                           .format(os.path.join(export_path, "Engine"), ", ".join(sorted(required))))


def uses_d3d11_game_sdk(project, engine_path, bin_path, config_type):
    driver = project.data.get("console_variables", {}).get("r_Driver", "").strip().lower()
    if driver not in ("", "auto", "dx11"):
        return False
    if not config_type.startswith("win_x64:") or not os.path.isfile(os.path.join(engine_path, bin_path, "CryRenderD3D11.dll")):
        return False
    return project.uses_windows_game_sdk()


def ensure_game_sdk_runtime(engine_path, export_path, bin_path, include_symbols):
    """Keep the project-built DLL when present, otherwise use the matching engine build."""
    target = os.path.join(export_path, bin_path, "CryGameSDK.dll")
    if os.path.isfile(target):
        return
    source = os.path.join(engine_path, bin_path, "CryGameSDK.dll")
    if not os.path.isfile(source):
        raise RuntimeError(f"Missing CryGameSDK.dll. Build CryGameSDK for {bin_path} before packaging.")
    shutil.copyfile(source, target)
    symbols = os.path.splitext(source)[0] + ".pdb"
    if include_symbols and os.path.isfile(symbols):
        shutil.copyfile(symbols, os.path.splitext(target)[0] + ".pdb")


def package_d3d11_shaders(engine_path, project_path, asset_dir, export_path):
    from d3d11_shader_cache import (DEFAULT_REQUESTS, build_cache, cache_key, install_cache,
                                    packaged_source_crcs, read_requests, validate_cache)

    host = os.path.join(engine_path, "bin", "win_x64", "ShaderCacheGen.exe")
    if not os.path.isfile(host):
        raise RuntimeError(f"Missing {host}. Build the Windows engine with OPTION_SHADERCACHEGEN=ON "
                           "and build the ShaderCacheGen, CrySystem and CryRenderD3D11 targets.")

    lists = [DEFAULT_REQUESTS]
    project_requests = os.path.join(project_path, "Shaders", "D3D11ShaderList.txt")
    if os.path.isfile(project_requests):
        lists.append(project_requests)
    requests = read_requests(lists)
    game_shaders = os.path.join(project_path, asset_dir, "GameShaders")
    key = cache_key(host, requests, game_shaders)
    cache = os.path.join(project_path, "Builds", "D3D11Shaders", key + ".pak")
    if os.path.isfile(cache):
        try:
            validate_cache(cache, key)
        except ValueError as error:
            print(f"{error}. Rebuilding the cache.", flush=True)
            build_cache(host, requests, cache, game_shaders, key)
    else:
        build_cache(host, requests, cache, game_shaders, key)
    engine_output = os.path.join(export_path, "Engine")
    game_shader_output = os.path.join(export_path, asset_dir, "GameShaders")
    if os.path.isdir(game_shaders):
        copy_directory_contents(game_shaders, game_shader_output,
                                include_patterns=("*.ext", "*.cfx", "*.cfi"))
    source_crcs = packaged_source_crcs(engine_output, game_shader_output)
    variants = install_cache(engine_output, cache, read_cry_pak_entry, source_crcs)
    with NamedTemporaryFile(mode="w", encoding="ascii", dir=os.path.dirname(cache),
                            prefix=".active-", delete=False) as pointer:
        pointer.write(key)
    try:
        os.replace(pointer.name, os.path.join(os.path.dirname(cache), "active.txt"))
    finally:
        if os.path.isfile(pointer.name):
            os.unlink(pointer.name)
    print(f"Verified {variants} D3D11 shader variants in Engine/ShaderCache.pak")


def copy_assets(project, project_path, export_path):
    """
    Copies existing .pak files from the assets directory to the
    export location. Other assets can be added to these pak files
    later on in package_assets().
    """
    asset_dir = project.asset_dir()
    srcpath = os.path.join(project_path, asset_dir)
    dstpath = os.path.join(export_path, asset_dir)

    copy_release_paks(srcpath, dstpath, uses_native_game_ui(project))


RETIRED_UI_TYPES = {".gfx", ".swf", ".fla", ".as", ".jsfl", ".swd", ".usm", ".fui"}
RETIRED_UI_FOLDERS = ("libs/ui/uiactions/", "libs/ui/uielements/", "libs/ui/flashassets/", "engineassets/fairygui/")
ZIP_LOCAL_HEADER = Struct("<4s22xHH")


def is_retired_ui_asset(name):
    path = name.replace("\\", "/").lower()
    if path.endswith(".cryasset"):
        path = path[:-len(".cryasset")]
    return os.path.splitext(path)[1] in RETIRED_UI_TYPES or path.startswith(RETIRED_UI_FOLDERS)


def is_retired_managed_file(name):
    path = name.replace("\\", "/").lower()
    filename = path.rsplit("/", 1)[-1]
    if filename.endswith(".cryasset"):
        filename = filename[:-len(".cryasset")]
    return (
        any(part in ("mono", "monodevelop", "swig", "nunit") for part in path.split("/"))
        or filename.endswith((".cs", ".csproj", ".cs.txt", ".csproj.txt", ".mdb"))
        or filename == "managedsolutiontemplate.sln.txt"
        or filename.startswith(("crymonobridge.", "libcrymonobridge.", "mono-2.0", "libmono",
                                "editorcsharp.", "cryengine.core.", "cryengine.core.ui.",
                                "cryengine.common.", "cryengine.csharp.", "monoframeworkui."))
    )


def read_cry_pak_entry(pak, entry):
    pak.fp.seek(entry.header_offset)
    marker, filename_size, _ = ZIP_LOCAL_HEADER.unpack(pak.fp.read(ZIP_LOCAL_HEADER.size))
    if marker != b"PK\x03\x04":
        raise BadZipFile("Invalid entry header for {}".format(entry.filename))
    codec = "utf-8" if entry.flag_bits & 0x800 else "cp437"
    filename = pak.fp.read(filename_size).decode(codec)
    if filename.replace("\\", "/") != entry.orig_filename.replace("\\", "/"):
        raise BadZipFile("Inconsistent pak entry names for {}".format(entry.filename))
    local = copy.copy(entry)
    local.orig_filename = filename
    return pak.open(local)


def copy_release_paks(src_dir, dst_dir, native_ui, excluded_paths=()):
    for directory, _, filenames in os.walk(src_dir):
        for name in filenames:
            lower = name.lower()
            if not lower.endswith(".pak") or lower.endswith(".cryasset.pak") or (native_ui and lower == "editor.pak"):
                continue
            source = os.path.join(directory, name)
            relative = os.path.relpath(source, src_dir)
            if relative.replace("\\", "/").casefold() in excluded_paths:
                continue
            destination = os.path.join(dst_dir, relative)
            if os.path.exists(destination):
                continue
            os.makedirs(os.path.dirname(destination), exist_ok=True)
            with ZipFile(source) as pak:
                entries = pak.infolist()
                retained = []
                for entry in entries:
                    if is_retired_managed_file(entry.filename) or (native_ui and is_retired_ui_asset(entry.filename)):
                        continue
                    if is_pe_binary(entry.filename):
                        with read_cry_pak_entry(pak, entry) as data:
                            if has_managed_header(data):
                                continue
                    retained.append(entry)
                if len(retained) == len(entries):
                    shutil.copyfile(source, destination)
                    continue
                with NamedTemporaryFile(prefix="pak-", dir=os.path.dirname(destination), delete=False) as staged:
                    temporary = staged.name
                try:
                    with ZipFile(temporary, "w", allowZip64=True) as clean:
                        for entry in retained:
                            with read_cry_pak_entry(pak, entry) as data, clean.open(copy.copy(entry), "w") as packed:
                                shutil.copyfileobj(data, packed, 1024 * 1024)
                    os.replace(temporary, destination)
                finally:
                    if os.path.isfile(temporary):
                        os.unlink(temporary)


def copy_directory_contents(
        src_dir, dst_dir, include_patterns=None, exclude_patterns=None,
        recursive=True, overwrite=False):
    """
    Copies all files that match the include patterns and don't
    match the exclude patterns to the destination directory.
    If the include_patterns are empty every file will be included.
    If the exclude_patterns are emtpty no file will be excluded.
    """
    clean_dir = sanitize_for_fn(src_dir)
    for file in os.listdir(src_dir):
        srcpath = os.path.join(src_dir, file)
        dstpath = os.path.join(dst_dir, file)

        if os.path.isdir(srcpath) and recursive:
            copy_directory_contents(
                srcpath, dstpath, include_patterns, exclude_patterns,
                recursive, overwrite)
            continue

        if exclude_patterns:
            exclude = False
            for pattern in exclude_patterns:
                exclude = fnmatch.fnmatch(
                    srcpath, os.path.join(clean_dir, pattern))
                if exclude:
                    break
            if exclude:
                continue

        if include_patterns:
            include = False
            for pattern in include_patterns:
                include = fnmatch.fnmatch(
                    srcpath, os.path.join(clean_dir, pattern))
                if include:
                    break
            if not include:
                continue

        if os.path.isfile(dstpath) and not overwrite:
            continue

        os.makedirs(dst_dir, exist_ok=True)

        shutil.copyfile(srcpath, dstpath)


def directory_contains_file(
        directory, include_patterns, exclude_patterns=None, recursive=True):
    """
    Checks if a directory contains a file that matches the specified pattern.
    """
    clean_dir = sanitize_for_fn(directory)
    for file in os.listdir(directory):
        file_path = os.path.join(directory, file)

        if os.path.isdir(file_path) and recursive:
            if directory_contains_file(
                    file_path, include_patterns, exclude_patterns, recursive):
                return True
            continue

        if exclude_patterns:
            exclude = False
            for pattern in exclude_patterns:
                exclude = fnmatch.fnmatch(
                    file_path, os.path.join(clean_dir, pattern))
                if exclude:
                    break
            if exclude:
                continue

        if include_patterns:
            include = False
            for pattern in include_patterns:
                include = fnmatch.fnmatch(
                    file_path, os.path.join(clean_dir, pattern))
                if include:
                    break
            if include:
                return True

    return False


def sanitize_for_fn(text):
    """
    Escapes the [ and ] characters by wrapping them in [].
    """
    return text.translate(str.maketrans({'[': '[[]', ']': '[]]'}))


def package_assets(project, engine_path, project_path, export_path):
    """
    Runs the Resource Compiler on the game assets following the
    instructions of game_assets.xml. Outputs the
    .pak files in the Assets folder of the build that's specified
    in the project file.
    """
    rc_path = os.path.join(engine_path, "Tools", "rc", "rc.exe")
    rc_job_path = os.path.join(
        engine_path, "Tools", "CryVersionSelector", "rc_jobs",
        "game_assets.xml")

    if os.path.isfile(rc_path) and os.path.isfile(rc_job_path):
        asset_dir = project.asset_dir()
        pwd = os.getcwd()
        os.chdir(project_path)
        rc_cmd = ['"{}"'.format(rc_path),
                  '/job="{}"'.format(rc_job_path),
                  '/p=PC',
                  '/pak_root="{}"'.format(export_path),
                  '/TargetHasEditor=0',
                  '/game="{}"'.format(asset_dir),
                  '/stripMetadata',
                  '/skipmissing']
        native_ui = uses_native_game_ui(project)
        if native_ui:
            rc_cmd.append('/IncludeFairyGUIAssets=0')
        try:
            if not run_command(rc_cmd) and native_ui:
                raise RuntimeError("Native Game UI project asset compilation failed")
        finally:
            os.chdir(pwd)
    else:
        if not os.path.isfile(rc_path):
            print("Unable to package the game assets with the resource "
                  "compiler because '{}' is missing!".format(rc_path))
        else:
            print("Unable to package the game assets with the resource "
                  "compiler because '{}' is missing!".format(rc_job_path))


def serialize_plugin_for_config(plugin, engine_id, config_path):
    if not plugin.isNative():
        raise ValueError("Unsupported plug-in type in {}".format(plugin.path))
    plugins = []

    if plugin.dependencies():
        for it in plugin.dependencies():
            dependency = cryplugin.CryPlugin()
            dependency.load(cryplugin.find(engine_id, it['guid']))

            serialized_dependencies = serialize_plugin_for_config(
                dependency, engine_id, config_path)

            for it2 in serialized_dependencies:
                plugins.append(it2)

    for it in plugin.binaries(config_path):
        serialized_plugin = {}
        serialized_plugin['type'] = 'EPluginType::Native'
        serialized_plugin['path'] = os.path.basename(it)
        plugins.append(serialized_plugin)

    return plugins


def create_config(project_file, export_path, config_path, config_type):
    """
    Create the config file which contains the cryproject file,
    and generates the system.cfg.
    """
    project_name = "game.cryproject"
    alt_project_name = "game.crygame"
    dst_file = os.path.join(export_path, project_name)

    # Replace GUIDs with binary names
    project = cryproject.CryProject()
    try:
        project.load(project_file)
    except Exception:
        print("Unable to read project file %s" % (project_file))
        raise

    engine_id = project.engine_id()
    plugins = project.plugins_list()
    new_plugins = []
    if plugins:
        for it in plugins:
            platforms = it.get("platforms")
            if platforms:
                current_platform = CONFIGURATION_PLATFORM_LOOKUP[config_type]
                if current_platform not in platforms:
                    continue

            if it.get("guid", '') != '':
                plugin = cryplugin.CryPlugin()
                plugin.load(cryplugin.find(engine_id, it["guid"]))

                serialized_plugins = serialize_plugin_for_config(
                    plugin, engine_id, config_path)

                for it2 in serialized_plugins:
                    new_plugins.append(it2)
            else:
                new_plugins.append(it)

        project.set_plugin_list(new_plugins)
    native_linux = CONFIGURATION_PLATFORM_LOOKUP[config_type] == 'Linux' and uses_native_game_ui(project)
    project.data.get("console_variables", {}).pop("sys_use_mono", None)

    project.save(dst_file)

    use_config = True
    # If possible put the project file in a pak. Otherwise rename the
    # project file's extension to crygame so it won't show all the
    # cryproject options on right-click.
    if create_config_pak(export_path, dst_file) and os.path.isfile(dst_file):
        os.remove(dst_file)
    else:
        os.rename(dst_file, os.path.join(export_path, alt_project_name))
        use_config = False

    with open(os.path.join(export_path, 'system.cfg'), 'w') as file_handle:
        if not use_config:
            file_handle.write('sys_project={}\n'.format(alt_project_name))
        file_handle.write('sys_asserts=0\n')
        file_handle.write('sys_float_exceptions = 0\n')
        if native_linux:
            file_handle.write('r_Driver = VK\n')

    if native_linux:
        launcher = os.path.join(export_path, 'GameLauncher.sh')
        relative_bin = shlex.quote(config_path.replace('\\', '/'))
        with open(launcher, 'w', encoding='utf-8', newline='\n') as file_handle:
            file_handle.write(
                '#!/bin/sh\n'
                'set -eu\n'
                'cd -- "$(dirname -- "$0")"\n'
                'root=$PWD\n'
                f'bin="$root"/{relative_bin}\n'
                'export LD_LIBRARY_PATH="$bin${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"\n'
                'exec "$bin/GameLauncher" "$@"\n')
        os.chmod(launcher, 0o755)


def create_config_pak(export_path, project_file):
    """
    Tries to package the cryproject file in a config.pak.
    Returns True if successful, False otherwise.
    """
    dst_file = os.path.join(export_path, 'config.pak')
    try:
        with NamedTemporaryFile(dir=export_path, delete=False) as temporary:
            temporary_path = temporary.name
    except OSError:
        return False

    try:
        with ZipFile(temporary_path, 'w', compression=ZIP_STORED) as package:
            with open(project_file, 'rb') as source:
                package.writestr(ZipInfo(os.path.basename(project_file)), source.read())
        os.replace(temporary_path, dst_file)
        return True
    except (OSError, BadZipFile):
        return False
    finally:
        if os.path.isfile(temporary_path):
            os.remove(temporary_path)


def copy_project_plugins(
        project, project_path, export_path, config_path, config_type,
        include_symbols):
    """
    Copies platform binaries that belong to the plugins of the project.
    """
    plugins = project.plugins_list()
    for plugin in plugins:
        guid = plugin.get("guid")
        path = plugin.get("path")
        plugin_type = plugin.get("type")
        platforms = plugin.get("platforms")

        if guid:
            if platforms:
                current_platform = CONFIGURATION_PLATFORM_LOOKUP[config_type]
                if current_platform not in platforms:
                    continue

            engine_registry = cryregistry.load_engines()

            engine = engine_registry[project.engine_id()]
            installed_plugins = engine.get('plugins', {})

            _plugin = cryplugin.CryPlugin()
            try:
                _plugin.load(installed_plugins[guid]['uri'])
            except Exception:
                print("Unable to read plugin file %s" % (guid))
                sys.excepthook(*sys.exc_info())
                continue

            for it in _plugin.binaries(config_path):
                src_file = it
                dst_file = os.path.join(
                    export_path, config_path, os.path.basename(it))

                if os.path.isfile(src_file):
                    os.makedirs(os.path.dirname(dst_file), exist_ok=True)
                    shutil.copyfile(src_file, dst_file)

        else:
            if not path:
                continue

            current_platform = CONFIGURATION_PLATFORM_LOOKUP[config_type]
            if platforms and current_platform not in platforms:
                continue

            native_plugin = plugin_type in ("EPluginType::Native", "EType::Native")
            extension = os.path.splitext(path)[1].lower()
            if extension == "" and native_plugin:
                # A bare name can refer to an engine plugin or to a C++ plugin
                # built beside the project. Engine binaries are copied separately.
                filename = os.path.basename(path.replace('\\', '/'))
                filename = 'lib' + filename + '.so' if current_platform == 'Linux' else filename + '.dll'
                path = os.path.join(config_path, filename)
                if not os.path.isfile(os.path.join(project_path, path)):
                    continue
            elif extension != '.dll' and not (extension == '.so' and current_platform == 'Linux'):
                continue

            src_file = os.path.join(project_path, path)
            dst_file = os.path.join(export_path, path)

            if native_plugin:
                # Try to apply the selected engine configuration to the
                # plugin as well. This prevents mixing release with profile
                # configurations for example. This does assume plugins
                # follow the same naming-rules as the engine does,
                # as defined in DEFAULT_CONFIGURATIONS.
                adjusted_src_file = os.path.join(
                    project_path, config_path, os.path.basename(path))
                if os.path.isfile(adjusted_src_file):
                    src_file = adjusted_src_file

            if os.path.isfile(src_file):
                os.makedirs(os.path.dirname(dst_file), exist_ok=True)
                shutil.copyfile(src_file, dst_file)

                # Copy debug symbols
                if include_symbols:
                    src_file = "{}.pdb".format(os.path.splitext(src_file)[0])
                    if os.path.isfile(src_file):
                        dst_file = "{}.pdb".format(
                            os.path.splitext(dst_file)[0])
                        shutil.copyfile(src_file, dst_file)
            else:
                print("Failed to copy plugin file '{}' from {}!".format(
                    path, src_file))



def copy_libs(project, project_path, export_path, bin_path, config, include_symbols):
    """
    Searches the bin folder for files that fit the name of the shared libs,
    and copies them to the export directory.
    """
    libs = project.libs_list()

    if not libs:
        return

    src_path = os.path.join(project_path, bin_path)
    if not os.path.isdir(src_path):
        return

    dst_path = os.path.join(export_path, bin_path)

    exclude = ["*.mdb", "*.xml", "*.ilk"]
    if not include_symbols:
        exclude.append("*.pdb")

    for lib in libs:
        if not lib:
            continue

        shared = lib.get("shared", None)
        if not shared:
            continue

        for filename in dict.fromkeys((shared.get("any"), shared.get(config))):
            if not filename:
                continue
            include = [filename + "*"]
            if config == "linux_x64" and not filename.startswith("lib"):
                include.append("lib" + filename + "*")
            copy_directory_contents(src_path, dst_path, include, exclude)

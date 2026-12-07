#!/usr/bin/env python3

import sys
import argparse
import os.path
import subprocess
import shutil
import re

import configparser
import tempfile
import datetime
import zipfile
import stat

import cryproject
import cryregistry
import crysettings
import crysolutiongenerator
import release_project
import cryrun_gui
import crypath

HAS_WIN_MODULES = True
try:
    import winreg
except ImportError:
    HAS_WIN_MODULES = False

# --- helpers

VS2026_GENERATOR = 'Visual Studio 18 2026'
VS2026_SOLUTION_DIR = 'solutions/win64_vs2026'


def get_available_configs():
    return [
        # Visual Studio 15 2017
        {
            'title': 'Visual Studio 2017 Win64',
            'cmake_toolchain': 'toolchain/windows/WindowsPC-MSVC.cmake',
            'cmake_generator': 'Visual Studio 15 2017 Win64',
            'cmake_builddir': 'solutions/win64',
            'compiler': {
                'reg_key': winreg.HKEY_CLASSES_ROOT,
                'key_path': r'\VisualStudio.DTE.15.0'
            }
        },

        # Visual Studio 16 2019
        {
            'title': 'Visual Studio 2019 Win64',
            'cmake_toolchain': 'toolchain/windows/WindowsPC-MSVC.cmake',
            'cmake_generator': 'Visual Studio 16 2019',
            'cmake_builddir': 'solutions/win64',
            'compiler': {
                'reg_key': winreg.HKEY_CLASSES_ROOT,
                'key_path': r'\VisualStudio.DTE.16.0'
            }
        },

        # Visual Studio 17 2022
        {
            'title': 'Visual Studio 2022 Win64',
            'cmake_toolchain': 'toolchain/windows/WindowsPC-MSVC.cmake',
            'cmake_generator': 'Visual Studio 17 2022',
            'cmake_builddir': 'solutions/win64',
            'compiler': {
                'reg_key': winreg.HKEY_CLASSES_ROOT,
                'key_path': r'\VisualStudio.DTE.17.0'
            }
        },

        # Visual Studio 18 2026
        {
            'title': 'Visual Studio 2026 Win64',
            'cmake_toolchain': 'toolchain/windows/WindowsPC-MSVC.cmake',
            'cmake_generator': VS2026_GENERATOR,
            'cmake_architecture': 'x64',
            'cmake_builddir': VS2026_SOLUTION_DIR,
            'compiler': {
                'reg_key': winreg.HKEY_CLASSES_ROOT,
                'key_path': r'\VisualStudio.DTE.18.0'
            }
        },
    ]

def get_project_solution_dir(project_path):
    x64 = os.path.join("Solutions", "win64")
    x86 = os.path.join("Solutions", "win32")
    directories = (x64, VS2026_SOLUTION_DIR)
    if crysettings.Settings().get_last_cmake_config() == VS2026_GENERATOR:
        directories = (VS2026_SOLUTION_DIR, x64)
    for directory in directories:
        if get_cached_generator(os.path.join(project_path, directory)):
            return directory

    if os.path.isdir(os.path.join(project_path, x64)):
        return x64

    # for backward compatibility with pre-5.6, we detect x86 solution
    if os.path.isdir(os.path.join(project_path, x86)):
        return x86

    return None


def windows_tool_output(command):
    return subprocess.check_output(
        command, stdin=subprocess.DEVNULL, stderr=subprocess.STDOUT, timeout=5,
    ).decode('utf-8', errors='replace')


def vs2026_cmake_candidates():
    directories = os.get_exec_path()
    program_files = os.environ.get('ProgramW6432', os.environ.get('ProgramFiles', ''))
    directories.append(os.path.join(program_files, 'CMake', 'bin'))
    for directory in directories:
        if directory:
            yield os.path.join(directory.strip('"'), 'cmake.exe')

    vswhere = os.path.join(os.environ.get('ProgramFiles(x86)', ''), 'Microsoft Visual Studio',
                           'Installer', 'vswhere.exe')
    if not os.path.isfile(vswhere):
        return
    try:
        installations = windows_tool_output([
            vswhere, '-products', '*', '-version', '[18.0,19.0)', '-prerelease',
            '-property', 'installationPath', '-utf8',
        ])
    except (OSError, subprocess.SubprocessError):
        return
    for installation in installations.splitlines():
        yield os.path.join(installation, 'Common7', 'IDE', 'CommonExtensions',
                           'Microsoft', 'CMake', 'CMake', 'bin', 'cmake.exe')


def get_solution_cmake(generator):
    if generator != VS2026_GENERATOR:
        cmake = crypath.get_cmake_exe_path()
        if cmake is None:
            error_cmake_not_found()
        return cmake

    for cmake in vs2026_cmake_candidates():
        if os.path.isfile(cmake):
            try:
                if VS2026_GENERATOR in windows_tool_output([cmake, '--help']):
                    return cmake
            except (OSError, subprocess.SubprocessError):
                continue
    sys.stderr.write("Visual Studio 2026 requires CMake 4.2 or newer. "
                     "Add a supported CMake to PATH or install the Visual Studio CMake tools.\n")
    sys.exit(621)


# --- errors


def error_engine_not_found(path):
    sys.stderr.write("'%s' not found.\n" % path)
    sys.exit(600)


def error_project_not_found(path):
    sys.stderr.write("'%s' not found.\n" % path)
    sys.exit(600)


def error_project_json_decode(path):
    sys.stderr.write("Unable to parse '%s'.\n" % path)
    sys.exit(601)


def error_missing_engine_source():
    sys.stderr.write(
        "Missing engine source files! To generate the engine solution make "
        "sure to get the source from github.com/CRYTEK/CRYENGINE/.\n")
    sys.exit(602)


def error_winreg_not_available():
    sys.stderr.write(
        "Unable to load module winreg! This module is required to "
        "automatically generate C++ solutions.")
    sys.exit(603)


def error_unable_to_replace_file(path):
    sys.stderr.write(
        "Unable to replace file '%s'. Please remove the file manually.\n"
        % path)
    sys.exit(610)


def error_engine_tool_not_found(path):
    sys.stderr.write("'%s' not found.\n" % path)
    sys.exit(620)


def error_cmake_not_found():
    sys.stderr.write("Unable to locate CMake.\nPlease download and install "
                     "CMake from https://cmake.org/download/ and make sure it "
                     "is available through the PATH environment variable.\n")
    sys.exit(621)


def error_upgrade_engine_version(engine_version):
    sys.stderr.write("Unknown engine version: %s.\n" % engine_version)
    sys.exit(630)


def error_upgrade_template_unknown(project_file):
    sys.stderr.write(
        "Unable to identify original project template for '%s'.\n"
        % project_file)
    sys.exit(631)


def error_upgrade_template_missing(restore_path):
    sys.stderr.write("Missing upgrade information '%s'.\n" % restore_path)
    sys.exit(632)


def error_code_folder_not_specified():
    sys.stderr.write(
        "The code folder has not been specified in the project file!\n")
    sys.exit(642)


def error_platform_deprecated(platform):
    sys.stderr.write(
        "Platform '%s' has been deprecated. Please Remove the folder and retry.\n"
        % platform)
    sys.exit(650)


def print_subprocess(cmd):
    print(' '.join(map(lambda a: '"%s"' % a, cmd)))


# -- BUILD ---


def cmd_build(args):
    if not os.path.isfile(args.project_file):
        error_project_not_found(args.project_file)

    project = cryproject.CryProject()
    try:
        project.load(args.project_file)
    except Exception:
        error_project_json_decode(args.project_file)

    # --- cmake
    if project.cmakelists_dir() is not None:
        project_path = os.path.dirname(os.path.abspath(args.project_file))
        solution_dir = get_project_solution_dir(project_path)
        if solution_dir is None:
            sys.stderr.write("Generate the project solution before building.\n")
            sys.exit(1)
        if 'win32' in solution_dir:
            error_platform_deprecated('win32')
        solution_path = os.path.join(project_path, solution_dir)
        cmake_path = get_solution_cmake(get_cached_generator(solution_path))
        subcmd = (
            cmake_path,
            '--build', solution_dir,
            '--config', args.config
        )

        print_subprocess(subcmd)
        errcode = subprocess.call(subcmd, cwd=project_path)
        if errcode != 0:
            sys.exit(errcode)

# --- PROJGEN ---


def find_emsdk_root(engine_path, compiler_root, environment):
    sibling_sdk = os.path.join(os.path.dirname(engine_path), 'emsdk')
    candidates = (compiler_root, environment.get('CRY_EMSCRIPTEN_ROOT'), environment.get('EMSDK'),
                  sibling_sdk, *os.get_exec_path(environment))
    for directory in filter(None, candidates):
        sdk_root = os.path.abspath(directory.strip('"'))
        upstream = os.path.dirname(sdk_root)
        if os.path.basename(sdk_root).lower() == 'emscripten' and os.path.basename(upstream).lower() == 'upstream':
            sdk_root = os.path.dirname(upstream)
        compiler_dir = os.path.join(sdk_root, 'upstream', 'emscripten')
        if (os.path.isfile(os.path.join(sdk_root, 'emsdk_env.bat')) and
                os.path.isfile(os.path.join(compiler_dir, 'cmake', 'Modules', 'Platform', 'Emscripten.cmake'))):
            return sdk_root
    return None


def load_emsdk_environment(sdk_root, environment):
    config = os.path.join(sdk_root, '.emscripten')
    try:
        command = r'call .\emsdk_env.bat'
        if not os.path.isfile(config):
            # Activate the installed revision, which may differ from the SDK's latest release.
            marker = os.path.join(sdk_root, 'upstream', '.emsdk_version')
            with open(marker, encoding='ascii') as version_file:
                version = version_file.read().strip()
            if not re.fullmatch(r'releases-[0-9a-f]{40}-64bit', version):
                raise ValueError('unrecognized installed SDK version')
            command = r'call .\emsdk.bat activate sdk-' + version

        output = subprocess.check_output(
            [environment.get('COMSPEC', 'cmd.exe'), '/d', '/u', '/v:off', '/c', command + ' >nul && set'],
            cwd=sdk_root, env=environment, stdin=subprocess.DEVNULL, stderr=subprocess.PIPE, timeout=30,
        ).decode('utf-16-le')
        activated = dict(line.split('=', 1) for line in output.splitlines() if '=' in line and not line.startswith('='))
        if not activated.get('EMSDK') or not os.path.isfile(config):
            raise ValueError('emsdk did not provide an active configuration')
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        sys.stderr.write(f"Could not load emsdk from '{sdk_root}': {error}. Check the SDK installation.\n")
        return environment

    activated['EM_CONFIG'] = config
    return activated


def load_web_build_environment(engine_path, web_build_dir, environment):
    if sys.platform != 'win32':
        return environment, None

    compiler_root = get_cmake_cache_entry(web_build_dir, 'CRY_EMSCRIPTEN_ROOT:PATH')
    sdk_root = find_emsdk_root(engine_path, compiler_root, environment)
    if not sdk_root:
        engine_web_dir = os.path.join(engine_path, 'solutions_cmake', 'web_wasm64')
        compiler_root = get_cmake_cache_entry(engine_web_dir, 'CRY_EMSCRIPTEN_ROOT:PATH')
        if compiler_root:
            sdk_root = find_emsdk_root(engine_path, compiler_root, environment)
    if sdk_root:
        environment = load_emsdk_environment(sdk_root, environment)
    return environment, sdk_root


def cmd_cmake_gui(args):
    if not os.path.isfile(args.project_file):
        error_project_not_found(args.project_file)

    project = cryproject.CryProject()
    try:
        project.load(args.project_file)
    except Exception:
        error_project_json_decode(args.project_file)

    project_path = os.path.abspath(os.path.dirname(args.project_file))
    cmakelists_dir = project.cmakelists_dir()
    if (not cmakelists_dir and project.uses_game_sdk()
            and not os.path.isfile(os.path.join(project_path, 'CMakeLists.txt'))):
        engine_path = crypath.get_engine_path()
        if not all(os.path.isfile(os.path.join(engine_path, path)) for path in
                   ('CMakeLists.txt', 'Code/GameSDK/GameDll/CMakeLists.txt')):
            error_missing_engine_source()
        web_build_dir = os.path.join(project_path, 'Builds', 'WebBuild')
        environment, sdk_root = load_web_build_environment(engine_path, web_build_dir, os.environ.copy())
        environment['PROJECT_CRYENGINE_GAMESDK'] = 'ON'
        if sdk_root:
            open_cmake_gui(engine_path, web_build_dir, environment=environment, preset='web-wasm64')
        else:
            build_dir = os.path.join(project_path, 'Builds', 'GameSDK')
            open_cmake_gui(engine_path, build_dir, environment=environment)
        return

    if cmakelists_dir is None:
        return

    source_path = os.path.join(project_path, cmakelists_dir)
    solution_dir = get_project_solution_dir(project_path)
    if solution_dir and 'win32' in solution_dir:
        error_platform_deprecated('win32')

    solution_path = os.path.join(project_path, solution_dir) if solution_dir else None
    if os.path.isfile(os.path.join(project_path, 'WebPackage.json')):
        engine_path = crypath.get_engine_path()
        cmakelists_path = os.path.join(source_path, 'CMakeLists.txt')
        if os.path.isfile(cmakelists_path):
            try:
                crysolutiongenerator.update_legacy_project_preamble(cmakelists_path)
            except OSError as error:
                sys.stderr.write(f"Could not update the CMake project file '{cmakelists_path}': {error}\n")
        else:
            project.validate_native_plugins()
            crysolutiongenerator.generate_solution(args.project_file, source_path, engine_path)

        try:
            crysolutiongenerator.prepare_project_web_presets(source_path, project_path, engine_path)
        except (OSError, ValueError) as error:
            sys.stderr.write(f"Could not prepare the Web preset in '{source_path}': {error}\n")

        cooked_resources = os.path.join(project_path, 'Builds', 'WebCooked')
        if not os.path.isfile(os.path.join(cooked_resources, 'config.pak')):
            cooked_resources = release_project.default_package_path(project_path, project)

        environment = os.environ.copy()
        environment['CRYENGINE_DIR'] = engine_path.replace('\\', '/')
        environment.setdefault('CRY_WEB_COOKED_RESOURCES', cooked_resources.replace('\\', '/'))
        web_build_dir = os.path.join(project_path, 'Builds', 'WebBuild')
        environment, _ = load_web_build_environment(engine_path, web_build_dir, environment)
        open_cmake_gui(source_path, solution_path, environment=environment)
    elif solution_dir is None:
        args.buildmachine = False
        cmd_projgen(args, True)
    else:
        open_cmake_gui(source_path, solution_path)


def open_cmake_gui(source_dir, build_dir, cmake_path=None, environment=None, preset=None):
    generator = get_cached_generator(build_dir) if build_dir else None
    if cmake_path is None:
        cmake_path = get_solution_cmake(generator)
    cmake_gui_path = os.path.join(os.path.dirname(cmake_path), 'cmake-gui.exe')
    if not os.path.isfile(cmake_gui_path):
        if environment is not None:
            # A Visual Studio installation may provide only the CMake CLI.
            cmake_gui_path = shutil.which('cmake-gui')
            if not cmake_gui_path:
                error_cmake_not_found()
        elif generator == VS2026_GENERATOR:
            subprocess.Popen([cmake_path, '--open', build_dir], cwd=source_dir)
            return
        else:
            error_cmake_not_found()

    command = [cmake_gui_path, '-S', source_dir]
    if build_dir:
        command.extend(['-B', build_dir])
    if preset:
        command.append('--preset=' + preset)
    subprocess.Popen(command, cwd=source_dir, env=environment)


def cmd_projgen(args, open_cmake=False):
    if not os.path.isfile(args.project_file):
        error_project_not_found(args.project_file)

    project = cryproject.CryProject()
    try:
        project.load(args.project_file)
    except Exception:
        error_project_json_decode(args.project_file)

    project.validate_native_plugins()
    project_path = os.path.abspath(os.path.dirname(args.project_file))
    engine_path = crypath.get_engine_path()

    cmakelists_dir = project.cmakelists_dir()

    if not cmakelists_dir:
        error_code_folder_not_specified()

    code_directory = os.path.join(project_path, cmakelists_dir)

    # Generate solutions
    crysolutiongenerator.generate_solution(
        args.project_file, code_directory, engine_path)

    # Skip on Crytek build agents
    if args.buildmachine:
        return

    cmakelists_path = os.path.join(os.path.join(
        project_path, cmakelists_dir), 'CMakeLists.txt')

    # Generate the Solution
    if code_directory is not None and os.path.isfile(cmakelists_path):
        generate_project_solution(project_path, code_directory, open_cmake)


def cmd_engine_gen(args):
    if not os.path.isfile(args.engine_file):
        error_engine_not_found(args.engine_file)

    engine_path = crypath.get_engine_path()

    # Check if the CrySystem folder is available, which indicates the
    # source code is available
    source_dir = os.path.join(engine_path, "Code", "CryEngine", "CrySystem")
    if not os.path.isdir(source_dir):
        error_missing_engine_source()

    # Generate the Solution, skip on Crytek build agents
    if not args.buildmachine:
        generate_engine_solution(engine_path)


def generate_project_solution(project_path, cmakelists_dir, open_cmake=False):
    """
    Opens the configurations selection UI, and generates the project
    solution with the selected configuration.
    """
    if not HAS_WIN_MODULES:
        error_winreg_not_available()

    configs = get_available_configs()

    # Run the GUI to select a config for CMake.
    config = cryrun_gui.select_config(configs)

    # No config means the user canceled while selecting the config,
    # so we can safely exit.
    if not config:
        sys.exit(0)

    generate_solution(project_path, cmakelists_dir, config, open_cmake)


def generate_engine_solution(engine_path):
    """
    Opens the configurations selection UI, and generates the engine
    solution with the selected configuration.
    """
    if not HAS_WIN_MODULES:
        error_winreg_not_available()

    configs = get_available_configs()

    # Run the GUI to select a config for CMake.
    config = cryrun_gui.select_config(configs)

    # No config means the user canceled while selecting the config,
    # so we can safely exit.
    if not config:
        sys.exit(0)

    generate_solution(engine_path, engine_path, config, True)


def generate_solution(working_directory, cmakelists_dir, config, open_gui):
    cmake_dir = crypath.get_cmake_dir()
    generator = config['cmake_generator']
    cmake_path = get_solution_cmake(generator)

    # By default the CMake output is hidden. This is printed to make
    # sure the user knows it's not stuck.
    print("Generating solution...")

    # toolchain is relative path, e.g. toolchain/windows/WindowsPC-MSVC.cmake
    toolchain = config['cmake_toolchain']
    solution_path = os.path.join(working_directory, config['cmake_builddir'])

    print("Solution path: {}".format(solution_path))

    check_cmake_cache(solution_path, generator)
    if not os.path.isdir(solution_path):
        os.makedirs(solution_path)

    if toolchain:
        toolchain = toolchain.replace('\\', '/')
        toolchain = os.path.join(cmake_dir, toolchain)

    cmake_command = [cmake_path,
                     '-Wno-dev',
                     '-G{}'.format(generator)]
    if config.get('cmake_architecture'):
        cmake_command.extend(['-A', config['cmake_architecture']])
    if toolchain:
        cmake_command.append('-DCMAKE_TOOLCHAIN_FILE={}'.format(toolchain))
    cmake_command.append(cmakelists_dir)

    # Filter empty commands, and convert the list to a string.
    cmake_command = list(filter(bool, cmake_command))

    try:
        print("Solution generation command '{}'".format(cmake_command))
        subprocess.run(cmake_command, cwd=solution_path, stdout=None,
                       stderr=None, check=True,
                       universal_newlines=True)
    except subprocess.CalledProcessError as e:
        print("Encountered and error while running command '{}'!".format(e.cmd))
        print("Look for errors in the output above.")
        print("Generating solution has failed!")
        sys.exit(1)

    if open_gui:
        open_cmake_gui(cmakelists_dir, solution_path, cmake_path)


def get_cached_generator(solution_path):
    return get_cmake_cache_entry(solution_path, 'CMAKE_GENERATOR:INTERNAL')


def get_cmake_cache_entry(solution_path, variable):
    cache_file = os.path.join(solution_path, "CMakeCache.txt")
    if not os.path.isfile(cache_file):
        return None
    pattern = variable + '='
    with open(cache_file, encoding='utf-8', errors='replace') as file:
        for line in file:
            if line.startswith(pattern):
                return line[len(pattern):].rstrip()
    return None


def check_cmake_cache(solution_path, generator):
    current_generator = get_cached_generator(solution_path)
    if current_generator is not None and current_generator != generator:
        print("Generator has changed. Deleting {}".format(solution_path))
        remove_directory(solution_path)


def remove_directory(directory):
    if os.path.exists(directory):
        shutil.rmtree(directory, onerror=on_rm_error)


def on_rm_error(func, path, exc_info):
    """
    Clears the read-only flag of the file at path, and unlinks it.
    :param func: The function that raised the exception.
    :param path: The path of the file that couldn't be removed.
    :param exc_info: The exception information returned by sys.exc_info().
    """
    os.chmod(path, stat.S_IWRITE)
    os.unlink(path)

# --- OPEN ---


def cmd_open(args):
    if not os.path.isfile(args.project_file):
        error_project_not_found(args.project_file)

    project = cryproject.CryProject()
    try:
        project.load(args.project_file)
    except Exception:
        error_project_json_decode(args.project_file)

    exe_path = os.path.join(crypath.get_engine_path(), 'bin',
                            args.platform, 'GameLauncher.exe')
    if not os.path.isfile(exe_path):
        error_engine_tool_not_found(exe_path)

    # ---

    subcmd = (
        exe_path,
        '-project',
        os.path.abspath(args.project_file)
    )

    print_subprocess(subcmd)
    subprocess.Popen(subcmd)

# --- DEDICATED SERVER ---


def cmd_launch_dedicated_server(args):
    if not os.path.isfile(args.project_file):
        error_project_not_found(args.project_file)

    project = cryproject.CryProject()
    try:
        project.load(args.project_file)
    except Exception:
        error_project_json_decode(args.project_file)

    exe_path = os.path.join(crypath.get_engine_path(), 'bin',
                            args.platform, 'Game_Server.exe')
    if not os.path.isfile(exe_path):
        error_engine_tool_not_found(exe_path)

    # ---

    subcmd = (
        exe_path,
        '-project',
        os.path.abspath(args.project_file)
    )

    print_subprocess(subcmd)
    subprocess.Popen(subcmd)

# --- PACKAGE ---


def cmd_package(args):
    if not os.path.isfile(args.project_file):
        error_project_not_found(args.project_file)

    release_project.run(args.project_file)


# --- EDIT ---
def cmd_edit(args):
    if not os.path.isfile(args.project_file):
        error_project_not_found(args.project_file)

    project = cryproject.CryProject()
    try:
        project.load(args.project_file)
    except Exception:
        error_project_json_decode(args.project_file)

    exe_path = os.path.join(crypath.get_engine_path(), 'bin',
                            args.platform, 'Sandbox.exe')
    if not os.path.isfile(exe_path):
        error_engine_tool_not_found(exe_path)

    # ---

    subcmd = (
        exe_path,
        '-project',
        os.path.abspath(args.project_file)
    )

    print_subprocess(subcmd)
    subprocess.Popen(subcmd)

# --- UPGRADE ---


def upgrade_identify50(project_file):
    dirname = os.path.dirname(project_file)

    listdir = os.listdir(os.path.join(dirname, 'Code'))
    if 'CESharp' in listdir:
        error_managed_upgrade(project_file)

    if all((filename in listdir) for filename in ('Game', )):
        if os.path.isdir(os.path.join(dirname, 'Assets', 'levels', 'example')):
            return ('cpp', 'Blank')

    return None


def upgrade_identify51(project_file):
    dirname = os.path.dirname(project_file)

    listdir = os.listdir(os.path.join(dirname, 'Code'))
    if 'Game' in listdir and any(
            name in listdir and name + '.sln' in listdir
            for name in ('SampleApp', 'SandboxInteraction', 'Sydewinder')):
        error_managed_upgrade(project_file)

    if all((filename in listdir) for filename in ('Game', )):
        if os.path.isdir(os.path.join(dirname, 'Assets', 'levels', 'example')):
            return ('cpp', 'Blank')

    return None


def error_managed_upgrade(project_file):
    sys.stderr.write("The legacy C# project '{}' requires migration to C++ before it can be upgraded.\n".format(project_file))
    sys.exit(631)


def cmd_upgrade(args):
    if not os.path.isfile(args.project_file):
        error_project_not_found(args.project_file)

    try:
        file = open(args.project_file, 'r', encoding="utf-8")
        project = configparser.ConfigParser()
        project.read_string('[project]\n' + file.read())
        file.close()
    except ValueError:
        error_project_json_decode(args.project_file)

    engine_version = project['project'].get('engine_version')
    restore_version = {
        '5.0.0': '5.0.0',
        '5.1.0': '5.1.0',
        '5.1.1': '5.1.0'
    }.get(engine_version)
    if restore_version is None:
        error_upgrade_engine_version(engine_version)

    template_name = None
    if restore_version == '5.0.0':
        template_name = upgrade_identify50(args.project_file)
    elif restore_version == '5.1.0':
        template_name = upgrade_identify51(args.project_file)

    if template_name is None:
        error_upgrade_template_unknown(args.project_file)

    restore_path = os.path.abspath(os.path.join(
        crypath.get_script_dir(), 'upgrade', restore_version, *template_name) + '.zip')
    if not os.path.isfile(restore_path):
        error_upgrade_template_missing(restore_path)

    # ---

    (dirname, basename) = os.path.split(os.path.abspath(args.project_file))
    prevcwd = os.getcwd()
    os.chdir(dirname)

    if not os.path.isdir('Backup'):
        os.mkdir('Backup')
    (fd, zfilename) = tempfile.mkstemp('.zip', datetime.date.today().strftime(
        'upgrade_%y%m%d_'), os.path.join('Backup', dirname))
    file = os.fdopen(fd, 'wb')
    backup = zipfile.ZipFile(file, 'w', zipfile.ZIP_DEFLATED)
    restore = zipfile.ZipFile(restore_path, 'r')

    # .bat
    for filename in (
            basename, 'Code_CPP.bat', 'Editor.bat', 'Game.bat',
            'CMakeLists.txt'):
        if os.path.isfile(filename):
            backup.write(filename)

    # bin
    for (dirpath, dirnames, filenames) in os.walk('bin'):
        for filename in filter(
                lambda a: os.path.splitext(a)[1] in ('.exe', '.dll'),
                filenames):
            backup.write(os.path.join(dirpath, filename))

    # Solutions
    for (dirpath, dirnames, filenames) in os.walk('Code'):
        for filename in filter(
                lambda a: os.path.splitext(a)[1] in (
                    '.sln', '.vcxproj', '.filters', '.user'),
                filenames):
            path = os.path.join(dirpath, filename)
            backup.write(path)

    backup_list = backup.namelist()

    # Files to be restored
    for filename in restore.namelist():
        if os.path.isfile(filename) and filename not in backup_list:
            backup.write(filename)

    # ---

    backup.close()
    file.close()

    # Delete files backed up

    z = zipfile.ZipFile(zfilename, 'r')
    for filename in z.namelist():
        os.chmod(filename, stat.S_IWRITE)
        os.remove(filename)
    z.close()

    restore.extractall()
    restore.close()
    os.chdir(prevcwd)

# --- REQUIRE ---


def require_getall(registry, require_list, result):

    for k in require_list:
        if k in result:
            continue

        project_file = cryregistry.project_file(registry, k)
        project = cryproject.CryProject()
        try:
            project.load(project_file)
            result[k] = project.require_list()
        except Exception:
            error_project_json_decode(project_file)


def require_sortedlist(d):
    d = dict(d)

    result = []
    while d:
        empty = [k for(k, v) in d.items() if len(v) == 0]
        for k in empty:
            del d[k]

        for key in d.keys():
            d[key] = list(filter(lambda k: k not in empty, d[key]))

        empty.sort()
        result.extend(empty)

    return result


def cmd_require(args):
    registry = cryregistry.load()
    project = cryproject.CryProject()
    try:
        project.load(args.project_file)
    except Exception:
        error_project_json_decode(args.project_file)

    plugin_dependencies = {}
    require_getall(registry, project.require_list(), plugin_dependencies)
    plugin_list = require_sortedlist(plugin_dependencies)
    plugin_list = cryregistry.filter_plugin(registry, plugin_list)

    project_path = os.path.dirname(args.project_file)
    plugin_path = os.path.join(project_path, 'cryext.txt')
    if os.path.isfile(plugin_path):
        os.remove(plugin_path)

    plugin_file = open(plugin_path, 'w', encoding="utf-8")
    for k in plugin_list:
        project_file = cryregistry.project_file(registry, k)
        project_path = os.path.dirname(project_file)
        project = cryproject.CryProject()
        try:
            project.load(project_file)
        except Exception:
            error_project_json_decode(args.project_file)

        (m_extensionName, shared_path) = cryproject.shared_tuple(
            project, args.platform, args.config)
        asset_dir = project.asset_dir()

        m_extensionBinaryPath = os.path.normpath(
            os.path.join(project_path, shared_path))
        m_extensionAssetDirectory = os.path.normpath(
            os.path.join(project_path, asset_dir)) if asset_dir else ''
        m_extensionClassName = 'EngineExtension_%s' % os.path.splitext(
            os.path.basename(m_extensionBinaryPath))[0]

        line = ';'.join((m_extensionName, m_extensionClassName,
                         m_extensionBinaryPath, m_extensionAssetDirectory))
        plugin_file.write(line + os.linesep)

    plugin_file.close()

# --- METAGEN ---


def cmd_metagen(args):
    if not os.path.isfile(args.project_file):
        error_project_not_found(args.project_file)

    project = cryproject.CryProject()
    try:
        project.load(args.project_file)
    except Exception:
        error_project_json_decode(args.project_file)

    exe_path = os.path.join(crypath.get_engine_path(), 'Tools/rc/rc.exe')
    if not os.path.isfile(exe_path):
        error_engine_tool_not_found(exe_path)

    job_path = os.path.join(
        crypath.get_engine_path(), 'Tools/cryassets/rcjob_cryassets.xml')
    if not os.path.isfile(job_path):
        error_engine_tool_not_found(job_path)

    project_path = os.path.dirname(os.path.abspath(args.project_file))
    asset_dir = project.asset_dir()
    asset_path = os.path.normpath(os.path.join(project_path, asset_dir))

    subcmd = (
        exe_path,
        ('/job=' + job_path),
        ('/src=' + asset_path)
    )

    print_subprocess(subcmd)
    subprocess.Popen(subcmd)

# --- MAIN ---


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--platform', default='win_x64',
                        choices=('win_x64'))
    parser.add_argument('--config', default='RelWithDebInfo',
                        choices=('Debug', 'Release', 'RelWithDebInfo',
                                 'MinSizeRel'))

    subparsers = parser.add_subparsers(dest='command')
    subparsers.required = True

    parser_upgrade = subparsers.add_parser('upgrade')
    parser_upgrade.add_argument('project_file')
    parser_upgrade.add_argument('--engine_id')
    parser_upgrade.set_defaults(func=cmd_upgrade)

    parser_require = subparsers.add_parser('require')
    parser_require.add_argument('project_file')
    parser_require.set_defaults(func=cmd_require)

    parser_engine_gen = subparsers.add_parser('engine_gen')
    parser_engine_gen.add_argument('engine_file')
    parser_engine_gen.add_argument(
        '--buildmachine', action='store_true', default=False)
    parser_engine_gen.set_defaults(func=cmd_engine_gen)

    parser_projgen = subparsers.add_parser('projgen')
    parser_projgen.add_argument('project_file')
    parser_projgen.add_argument(
        '--buildmachine', action='store_true', default=False)
    parser_projgen.set_defaults(func=cmd_projgen)

    parser_projgen = subparsers.add_parser('cmake-gui')
    parser_projgen.add_argument('project_file')
    parser_projgen.set_defaults(func=cmd_cmake_gui)

    parser_build = subparsers.add_parser('build')
    parser_build.add_argument('project_file')
    parser_build.set_defaults(func=cmd_build)

    parser_open = subparsers.add_parser('open')
    parser_open.add_argument('project_file')
    parser_open.set_defaults(func=cmd_open)

    parser_server = subparsers.add_parser('server')
    parser_server.add_argument('project_file')
    parser_server.set_defaults(func=cmd_launch_dedicated_server)

    parser_edit = subparsers.add_parser('edit')
    parser_edit.add_argument('project_file')
    parser_edit.set_defaults(func=cmd_edit)

    parser_package = subparsers.add_parser('package')
    parser_package.add_argument('project_file')
    parser_package.set_defaults(func=cmd_package)

    parser_edit = subparsers.add_parser('metagen')
    parser_edit.add_argument('project_file')
    parser_edit.set_defaults(func=cmd_metagen)

    args = parser.parse_args()
    args.func(args)


if __name__ == '__main__':
    main()

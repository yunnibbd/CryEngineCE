#!/usr/bin/env python3

import os
import os.path
import uuid
import glob
import json
import re

from string import Template
from tempfile import NamedTemporaryFile

has_win_modules = True
try:
    from win32com.client import Dispatch
except ImportError:
    has_win_modules = False


def generate_solution(project_file, code_directory, engine_root_directory):
    project_name = os.path.splitext(os.path.basename(project_file))[0]

    generate_cpp_cmakelists(project_name, project_file,
                            code_directory, engine_root_directory)


def update_legacy_project_preamble(cmakelists_path):
    with open(cmakelists_path, 'rb') as cmakelists_file:
        contents = cmakelists_file.read()
    legacy_header = re.match(
        rb'(?:\xef\xbb\xbf)?cmake_minimum_required \(VERSION 3\.14\)(\r?\n)'
        rb'set\(CRYENGINE_DIR "[^\r\n]*" CACHE STRING "CRYENGINE root directory\."\)\1'
        rb'set\(TOOLS_CMAKE_DIR "\$\{CRYENGINE_DIR\}/Tools/CMake"\)\1', contents)
    if not legacy_header or re.search(rb'^\s*project\s*\(', contents, re.IGNORECASE | re.MULTILINE):
        return

    newline = legacy_header.group(1)
    insert_at = legacy_header.end(1)
    replace_project_file(cmakelists_path, contents[:insert_at] + b'project(Project LANGUAGES C CXX)'
                         + newline * 2 + contents[insert_at:])


def replace_project_file(path, contents):
    temporary_path = None
    try:
        with NamedTemporaryFile(dir=os.path.dirname(path), delete=False) as staged:
            temporary_path = staged.name
            staged.write(contents)
        os.replace(temporary_path, path)
    finally:
        if temporary_path and os.path.exists(temporary_path):
            os.remove(temporary_path)


def prepare_project_web_presets(code_directory, project_directory, engine_root_directory):
    preset_paths = [os.path.join(code_directory, name) for name in ('CMakePresets.json', 'CMakeUserPresets.json')]
    existing_paths = [path for path in preset_paths if os.path.isfile(path)]
    with open(os.path.join(engine_root_directory, 'CMakePresets.json'), encoding='utf-8') as engine_file:
        engine_presets = json.load(engine_file)
    web_preset = next((preset for preset in engine_presets['configurePresets'] if preset['name'] == 'web-wasm64'), None)
    if web_preset is None:
        raise ValueError("The engine's web-wasm64 preset is missing")

    if existing_paths:
        for path in existing_paths:
            update_legacy_web_preset_label(path, web_preset['displayName'])
        return

    build_directory = os.path.join(project_directory, 'Builds', 'WebBuild')
    try:
        binary_dir = '${sourceDir}/' + os.path.relpath(build_directory, code_directory)
    except ValueError:
        binary_dir = build_directory
    web_preset['binaryDir'] = binary_dir.replace('\\', '/')
    web_preset['toolchainFile'] = web_preset['toolchainFile'].replace('${sourceDir}', '$env{CRYENGINE_DIR}', 1)
    web_preset['cacheVariables'].update({
        'CRYENGINE_DIR': {'type': 'PATH', 'value': '$env{CRYENGINE_DIR}'},
        'OPTION_ENGINE': True,
        'CRY_WEB_COOKED_RESOURCES': {'type': 'PATH', 'value': '$env{CRY_WEB_COOKED_RESOURCES}'},
    })
    project_presets = {'version': engine_presets['version'], 'configurePresets': [web_preset]}
    contents = (json.dumps(project_presets, indent=2) + '\n').encode('utf-8')
    replace_project_file(preset_paths[0], contents)


def update_legacy_web_preset_label(path, display_name):
    with open(path, 'rb') as preset_file:
        contents = preset_file.read()
    label = rb'("displayName"\s*:\s*)"Blank Web"'
    if len(re.findall(label, contents)) != 1:
        return

    try:
        data = json.loads(contents)
    except ValueError:
        return
    presets = data.get('configurePresets', []) if isinstance(data, dict) else []
    if isinstance(presets, list) and any(
            isinstance(preset, dict) and preset.get('name') == 'blank-web'
            and preset.get('displayName') == 'Blank Web' for preset in presets):
        new_label = json.dumps(display_name).encode('ascii')
        updated = re.sub(label, lambda match: match.group(1) + new_label, contents)
        replace_project_file(path, updated)


def generate_cpp_cmakelists(
        project_name, project_file, code_directory, engine_root_directory,
        is_default_project=True):
    cmakelists_template = Template("cmake_minimum_required (VERSION 3.14)\n")
    project_file_name = os.path.basename(project_file)

    if is_default_project:
        cmakelists_template.template += """project(Project LANGUAGES C CXX)

set(CRYENGINE_DIR "$engine_root_directory" CACHE STRING "CRYENGINE root directory.")
set(TOOLS_CMAKE_DIR "$${CRYENGINE_DIR}/Tools/CMake")

set(PROJECT_BUILD 1)
set(PROJECT_DIR "$${CMAKE_SOURCE_DIR}/../")

include("$${TOOLS_CMAKE_DIR}/InitialSetup.cmake")
include("$${TOOLS_CMAKE_DIR}/CommonOptions.cmake")

add_subdirectory("$${CRYENGINE_DIR}" "$${CMAKE_CURRENT_BINARY_DIR}/CRYENGINE")

include("$${TOOLS_CMAKE_DIR}/Configure.cmake")"""

    cmakelists_template.template += """\nstart_sources()

sources_platform(ALL)
$sources
if(EXISTS "$${CMAKE_CURRENT_SOURCE_DIR}/CVarOverrides.h")
    add_sources("NoUberFile"
        PROJECTS Game
        SOURCE_GROUP "Root"
            "CVarOverrides.h"
    )
endif()

if(EXISTS "$${CMAKE_CURRENT_SOURCE_DIR}/EngineDefineOverrides.h")
    add_sources("NoUberFile"
        PROJECTS Game
        SOURCE_GROUP "Root"
            "EngineDefineOverrides.h"
    )
endif()
end_sources()

CryGameModule($project_name FORCE_SHARED PCH "StdAfx.cpp" SOLUTION_FOLDER "Project")

target_include_directories($${THIS_PROJECT}
PRIVATE
    "$${CRYENGINE_DIR}/Code/CryEngine/CryCommon"
    "$${CRYENGINE_DIR}/Code/CryEngine/CryAction"
    "$${CRYENGINE_DIR}/Code/CryEngine/CrySchematyc/Core/Interface"
    "$${CRYENGINE_DIR}/Code/CryPlugins/CryDefaultEntities/Module"
)

if(CMAKE_CXX_COMPILER_ID MATCHES "[Cc]lang")
    target_compile_options($${THIS_PROJECT} PRIVATE
        -Wno-unused-variable
        -Wno-reorder
        -Wno-unknown-pragmas
        -Wno-parentheses
        -Wno-switch
        -Wno-format
        -Wno-dynamic-class-memaccess
        -Wno-unused-private-field
        -Wno-unused-value
        -Wno-invalid-offsetof
        -Wno-multichar
        -Wno-char-subscripts
        -Wno-null-conversion
        -Wno-empty-body
        -Wno-unused-lambda-capture
        -Wno-unused-function
        -Wno-tautological-constant-out-of-range-compare
    )
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options($${THIS_PROJECT} PRIVATE
        -Wno-unused-function
        -Wno-unused-value
        -Wno-unused-variable
        -Wno-aligned-new
        -Wno-int-in-bool-context
        -Wno-invalid-offsetof
        -Wno-comment
        -Wno-sign-compare
        -Wno-unused-but-set-variable
        -Wno-maybe-uninitialized
        -Wno-misleading-indentation
        -Wno-unused-result
        -Wno-unknown-pragmas
        -Wno-multichar
        -Wno-strict-aliasing
        -Wno-char-subscripts
        -Wno-conversion-null
        -Wno-reorder
        -Wno-parentheses
        -Wno-format
        -Wno-switch
    )
endif()
"""

    if is_default_project:
        cmakelists_template.template += '''\n$launcher_projects
# Set StartUp project in Visual Studio
set_solution_startup_target($startup_project)

if (WIN32)
    set_visual_studio_debugger_command( $${THIS_PROJECT} "$${CRYENGINE_DIR}/bin/win_x64/GameLauncher.exe" "-project \\"$${PROJECT_DIR}/$projectfile\\"" )
endif()\n'''

    cmakelists_path = os.path.join(code_directory, 'CMakeLists.txt')

    custom_block_prefix = '#BEGIN-CUSTOM'
    custom_block_postfix = '#END-CUSTOM'

    custom_contents = ""

    standalone_directories = []

    # Try to copy custom data
    if os.path.exists(cmakelists_path):
        with open(cmakelists_path, 'r') as cmakelists_file:
            existing_cmakelists_contents = cmakelists_file.read()

        current_index = 0
        while True:
            current_index = existing_cmakelists_contents.find(
                custom_block_prefix, current_index)
            if current_index == -1:
                break

            end_index = existing_cmakelists_contents.find(
                custom_block_postfix, current_index + len(custom_block_prefix))
            if end_index == -1:
                break

            end_index += len(custom_block_postfix)

            custom_block_contents = (
                existing_cmakelists_contents[current_index:end_index])

            # Check for use of add_subdirectory
            add_subdirectory_index = 0
            while True:
                add_subdirectory_index = custom_block_contents.find(
                    "add_subdirectory", add_subdirectory_index)
                if add_subdirectory_index == -1:
                    break

                add_subdirectory_index += len("add_subdirectory")

                add_subdirectory_index = custom_block_contents.find(
                    '(', add_subdirectory_index) + 1
                close_scope_index = custom_block_contents.find(
                    ')', add_subdirectory_index)

                standalone_directory = (
                    custom_block_contents[
                        add_subdirectory_index: close_scope_index])

                standalone_directory = standalone_directory.replace('"', '')

                standalone_project_name = standalone_directory

                # Only ignore the first directory
                first_delimiter_index = standalone_project_name.find('/')
                if first_delimiter_index != -1:
                    standalone_project_name = (
                        standalone_project_name[:first_delimiter_index])

                generate_cpp_cmakelists(
                    standalone_project_name, project_file_name, os.path.join(
                        code_directory, standalone_directory),
                    engine_root_directory, False)

                standalone_directories.append(standalone_project_name)

            custom_contents += '\n' + custom_block_contents
            current_index = end_index
    else:
        custom_contents += '\n' + custom_block_prefix + \
            '\n# Make any custom changes here, modifications outside of the ' \
            'block will be discarded on regeneration.\n' + custom_block_postfix

    cmakelists_sources = ""

    source_count = 0

    directory_sources = add_cpp_sources(
        code_directory, project_name, code_directory, standalone_directories)
    if directory_sources != "":
        source_count += 1
        cmakelists_sources += directory_sources

    if source_count == 0:
        return

    startup_project, launcher_projects = get_startup_and_launcher_projects(
        project_name, project_file_name, engine_root_directory)

    output_path = os.path.abspath(os.path.join(
        code_directory, os.pardir, "bin", "win_x64"))

    cmakelists_contents = cmakelists_template.substitute({
        'sources': cmakelists_sources,
        'engine_root_directory': engine_root_directory.replace('\\', '/'),
        'project_name': project_name,
        'projectfile': project_file_name,
        'project_path': os.path.abspath(
            os.path.dirname(project_file)).replace('\\', '/'),
        'startup_project': startup_project,
        'launcher_projects': launcher_projects,
        'output_path': output_path.replace('\\', '/')})
    cmakelists_contents += custom_contents

    with open(cmakelists_path, 'w') as cmakelists_file:
        cmakelists_file.write(cmakelists_contents)


def get_startup_and_launcher_projects(
        project_name, project_file_name, engine_root_directory):
    platform_file_path = os.path.join(
        engine_root_directory, "Code", "CryEngine", "CryCommon", "CryCore",
        "Platform", "platform.h")
    if not os.path.isfile(platform_file_path):
        print("File not found: {}".format(platform_file_path))
        return (project_name, "")

    launcher_projects = Template('''
if(OPTION_ENGINE)
    if(NOT EXISTS "$${CRYENGINE_DIR}/Code/Sandbox/EditorQt")
        add_library(Editor STATIC "$${CRYENGINE_DIR}/Code/CryEngine/CryCommon/CryCore/Platform/platform.h")
        set_target_properties(Editor PROPERTIES LINKER_LANGUAGE CXX)
        if (WIN32)
            set_visual_studio_debugger_command(Editor "$${CRYENGINE_DIR}/bin/win_x64/Sandbox.exe" "-project \\"$${PROJECT_DIR}/$project_file_name\\"")
        endif()
    endif()
else()
    add_library(GameLauncher STATIC "$${CRYENGINE_DIR}/Code/CryEngine/CryCommon/CryCore/Platform/platform.h")
    set_target_properties(GameLauncher PROPERTIES LINKER_LANGUAGE CXX)
    if (WIN32)
        set_visual_studio_debugger_command(GameLauncher "$${CRYENGINE_DIR}/bin/win_x64/GameLauncher.exe" "-project \\"$${PROJECT_DIR}/$project_file_name\\"")
    endif()

    add_library(Editor STATIC "$${CRYENGINE_DIR}/Code/CryEngine/CryCommon/CryCore/Platform/platform.h")
    set_target_properties(Editor PROPERTIES LINKER_LANGUAGE CXX)
    if (WIN32)
        set_visual_studio_debugger_command(Editor "$${CRYENGINE_DIR}/bin/win_x64/Sandbox.exe" "-project \\"$${PROJECT_DIR}/$project_file_name\\"")
    endif()

    add_library(GameServer STATIC "$${CRYENGINE_DIR}/Code/CryEngine/CryCommon/CryCore/Platform/platform.h")
    set_target_properties(GameServer PROPERTIES LINKER_LANGUAGE CXX)
    if (WIN32)
        set_visual_studio_debugger_command(GameServer "$${CRYENGINE_DIR}/bin/win_x64/Game_Server.exe" "-project \\"$${PROJECT_DIR}/$project_file_name\\"")
    endif()
endif()\n''')
    cmake_launcher_projects = launcher_projects.substitute(
        {'project_file_name': project_file_name})
    return "GameLauncher", cmake_launcher_projects


def add_cpp_sources(
        directoryname, project_name, code_directory, skip_directories):
    source_count = 0
    sources = ""

    sources += '''add_sources("''' + os.path.basename(directoryname) + '''_uber.cpp"
    PROJECTS ''' + project_name + '''
    SOURCE_GROUP "'''

    relative_path = os.path.relpath(directoryname, code_directory)
    if relative_path != '.':
        sources += relative_path.replace('\\', '\\\\\\\\')
    else:
        sources += "Root"

    sources += '"'

    for filename in glob.iglob(directoryname + "/*.cpp", recursive=False):
        source_count += 1
        sources += '\n\t\t"' + \
            os.path.relpath(filename, code_directory).replace('\\', '/') + '"'

    for filename in glob.iglob(directoryname + "/*.h", recursive=False):
        source_count += 1
        sources += '\n\t\t"' + \
            os.path.relpath(filename, code_directory).replace('\\', '/') + '"'

    sources += "\n)\n"

    for entry in os.scandir(directoryname):
        if os.path.isdir(entry.path) and not os.path.basename(entry.path).startswith(".") and not os.path.exists(os.path.join(entry.path, 'CMakeCache.txt')):
            if os.path.relpath(entry.path, code_directory) in skip_directories:
                continue

            directory_sources = add_cpp_sources(
                entry.path, project_name, code_directory, [])

            if directory_sources != "":
                source_count += 1
                sources += directory_sources

    if source_count > 0:
        return sources

    return ""


def create_shortcut(file_path, project_file):
    if not has_win_modules:
        return

    if not os.path.exists(file_path):
        return

    project_dir = os.path.dirname(project_file)
    working_dir = os.path.dirname(file_path)
    file_name = os.path.splitext(os.path.basename(file_path))[0]
    shortcut_path = os.path.join(project_dir, file_name) + ".lnk"

    shell = Dispatch('WScript.Shell')
    shortcut = shell.CreateShortCut(shortcut_path)
    shortcut.Targetpath = file_path
    shortcut.WorkingDirectory = working_dir
    shortcut.save()

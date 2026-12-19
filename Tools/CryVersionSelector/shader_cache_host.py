"""Stage the Windows compiler host with the CryFX source for an isolated cook."""

import json
import os
import shutil
import subprocess


ENGINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def run_shader_cache_gen(shader_cache_gen, requests, platform, work, game_shaders=None):
    bin_dir = os.path.join(work, "bin", "win_x64")
    os.makedirs(bin_dir)
    host_dir, host_name = os.path.split(shader_cache_gen)
    renderer = "CryRenderVulkan.dll" if platform == "vulkan" else "CryRenderD3D11.dll"
    for name in (host_name, "CrySystem.dll", renderer, "ProfilerCore64.dll", "dbghelp.dll", "dbgcore.dll"):
        source = os.path.join(host_dir, name)
        if os.path.isfile(source):
            shutil.copyfile(source, os.path.join(bin_dir, name))
        elif name in (host_name, "CrySystem.dll", renderer):
            raise ValueError(f"Build the Windows shader compiler host before cooking shaders. Missing {source}")

    if platform == "vulkan":
        dxc_path = os.path.join("Tools", "RemoteShaderCompiler", "Compiler", "SPIRV", "V006", "dxc")
        compiler = os.path.join(ENGINE, dxc_path)
        if not os.path.isfile(os.path.join(compiler, "dxc.exe")):
            raise ValueError("The Windows Vulkan DXC compiler is missing: " + compiler)
        shutil.copytree(compiler, os.path.join(work, dxc_path))

    assets = os.path.join(work, "Assets")
    os.mkdir(assets)
    if game_shaders is not None and os.path.isdir(game_shaders):
        shutil.copytree(game_shaders, os.path.join(assets, "GameShaders"))
    source_shaders = os.path.join(ENGINE, "Engine", "Shaders")
    shaders = os.path.join(work, "Engine", "Shaders")
    shutil.copytree(os.path.join(source_shaders, "HWScripts"), os.path.join(shaders, "HWScripts"))
    for name in os.listdir(source_shaders):
        if name.endswith(".ext") and os.path.isfile(os.path.join(source_shaders, name)):
            shutil.copyfile(os.path.join(source_shaders, name), os.path.join(shaders, name))
    shutil.copyfile(os.path.join(ENGINE, "cryengine.cryengine"), os.path.join(work, "cryengine.cryengine"))

    user_shaders = os.path.join(work, "user", "shaders")
    os.makedirs(user_shaders)
    with open(os.path.join(user_shaders, "shaderlist.txt"), "w", encoding="utf-8") as output:
        output.write("\n".join(requests) + "\n")

    native = platform in ("d3d11", "vulkan")
    project = os.path.join(work, "Shaders.cryproject")
    with open(project, "w", encoding="utf-8") as output:
        json.dump({
            "version": 4,
            "type": "CRYENGINE Project",
            "info": {"name": "Shader Cache Build", "guid": "1d8fa2f0-9597-4fcb-8cd0-f457a170c54c"},
            "content": {"assets": ["Assets"], "code": [], "libs": []},
            "require": {"engine": ".", "plugins": []},
            "console_variables": {
                "r_Driver": "VK" if platform == "vulkan" else "DX11",
                "r_MultiThreaded": "0",
                "r_ShaderTarget": {"d3d11": "D3D11", "metal": "MSL", "webgpu": "WGSL", "vulkan": "VULKAN"}[platform],
                "r_ShadersAllowCompilation": "1",
                "r_ShadersAsyncCompiling": "3" if native else "0",
                "r_ShadersDebug": "0" if native else "1",
                "r_ShadersEditing": "1",
                "r_ShadersRemoteCompiler": "0",
                "r_ShadersSubmitRequestline": "0",
                "sys_no_crash_dialog": "1",
                "sys_vr_support": "0",
            },
        }, output)

    print(f"{'Compiling' if native else 'Exporting'} {platform} shaders with {shader_cache_gen}", flush=True)
    # CryRun's bundled Python 3.6 accepts the Win32 flag by value.
    creation_flags = getattr(subprocess, "CREATE_NO_WINDOW", 0x08000000)
    return subprocess.run([os.path.join(bin_dir, host_name), "-devmode", "-project", project,
                           "-skipinput", "-unattended", "-shadercache-local-user"],
                          cwd=work, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          creationflags=creation_flags)

"""Build a renderer shader cache from the engine's CryFX sources and shader lists."""

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

from shader_cache_host import run_shader_cache_gen

ENGINE = Path(__file__).resolve().parents[2]
DEFAULT_SHADER_LIST = ENGINE / "Code/GameSDK/Resources/WebShaderList.txt"
STAGES = {"VS": "vertex", "PS": "fragment", "CS": "compute"}
REQUEST = re.compile(r"<2>(\w+)@(\w+)\([^)]*\)(?:\([^)]*\)){5}\((VS|PS|CS|GS|HS|DS)\)", re.I)
EXPORT = re.compile(r"(\w+)@(\w+)(?:\([0-9a-f]+\))?\(lt([0-9a-f]+)\)", re.I)
PERMUTATION = re.compile(r"\(rt[0-9a-f]+\)\(md[0-9a-f]+\)\(mdv[0-9a-f]+\)\(gl[0-9a-f]+\)\(pss[0-9a-f]+\)", re.I)
SCALAR_BUFFER = re.compile(r"\b(?:RW)?Buffer\s*<\s*(?:float|int|uint)\s*>\s*(\w+)\s*:")


def resolve_tool(path, description, setup):
    if not path.is_file():
        raise ValueError(f"{description} was not found at {path}. {setup}")
    return path.resolve(strict=True)


def create_manifest(shader_list, exports, tokens):
    entries = {}
    for request in shader_list.read_text(encoding="utf-8-sig").splitlines():
        request = request.strip()
        if not request or request.startswith("//"):
            continue
        match = REQUEST.fullmatch(request)
        if not match:
            raise ValueError(f"Invalid shader request in {shader_list}: {request}")
        effect, entry, stage = match.groups()
        if stage.upper() not in STAGES:
            continue
        key = effect.casefold(), entry.casefold()
        definition = effect, entry, STAGES[stage.upper()]
        if entries.setdefault(key, definition)[2] != definition[2]:
            raise ValueError(f"Conflicting stages for {effect}@{entry}")

    variants = {}
    for source in sorted(exports.glob("*/*.cg")):
        match = EXPORT.fullmatch(source.parent.name)
        if not match or not PERMUTATION.fullmatch(source.stem):
            raise ValueError(f"Unknown ShaderCacheGen output filename: {source}")
        effect, entry, light_mask = match.groups()
        key = effect.casefold(), entry.casefold()
        # ShaderCacheGen also exports its built-in initialization shaders.
        if key not in entries:
            continue
        effect, entry, stage = entries[key]
        name = f"{effect}/{entry}/{source.stem.lower()}"
        if int(light_mask, 16):
            name += f"(lt{light_mask.lower()})"
        if name in variants:
            raise ValueError(f"Duplicate ShaderCacheGen output for {name}")
        buffers = SCALAR_BUFFER.findall(source.read_text(encoding="utf-8-sig"))
        variants[name] = {"name": name, "source": source.as_posix(), "stage": stage, "entry": entry,
                          "material": effect, "technique": entry, "structuredBuffers": buffers}

    if not variants or not any(tokens.glob("*.cfxb")):
        raise ValueError(f"ShaderCacheGen produced no usable sources or CryFX tokens in {exports.parent}")
    return {"version": 1, "shaders": list(variants.values()), "cryfxTokenDirectory": tokens.as_posix()}


def export_sources(shader_cache_gen, shader_lists, platform, work):
    requests = [path.read_text(encoding="utf-8-sig").strip() for path in shader_lists]
    result = run_shader_cache_gen(shader_cache_gen, requests, platform, work)
    shader_list = work / "user/shaders/shaderlist.txt"
    try:
        if result.returncode:
            raise ValueError(f"ShaderCacheGen exited with code {result.returncode}")
        exports = work / "Assets" / ("MetalCG" if platform == "metal" else "WebCG")
        tokens = work / "user/shaders/cache" / platform
        manifest = create_manifest(shader_list, exports, tokens)
    except ValueError as error:
        if result.returncode == 0:
            for instance_list in work.glob("user(*)/shaders/shaderlist.txt"):
                if instance_list.stat().st_size == 0:
                    raise ValueError(f"ShaderCacheGen opened the empty list at {instance_list.relative_to(work)}. "
                                     "Rebuild the Windows Profile CrySystem target to cook while Sandbox is running.") from error
        log = result.stdout.decode(errors="replace").splitlines()
        raise ValueError(f"{error}\n" + "\n".join(log[-30:])) from error
    path = work / "shaders.json"
    path.write_text(json.dumps(manifest), encoding="utf-8")
    print(f"Exported {len(manifest['shaders'])} {platform} shader variants", flush=True)
    return path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("platform", choices=("webgpu", "metal", "d3d11"))
    parser.add_argument("--shader-cache-gen", type=Path, required=True)
    parser.add_argument("--shader-list", type=Path, action="append", help="Shader request list, repeat to combine lists")
    parser.add_argument("--dxc", type=Path)
    parser.add_argument("--tint", type=Path)
    parser.add_argument("--converter", type=Path, help="Path to CryMetalShaderCompiler")
    parser.add_argument("--output", type=Path, required=True, help="Path to the generated ShaderCache.pak")
    args = parser.parse_args()
    if sys.platform != "win32":
        parser.error("CryFX export requires the Windows Profile ShaderCacheGen and DX11 renderer")
    if args.platform != "d3d11" and args.dxc is None:
        parser.error("{} requires --dxc".format(args.platform))
    if args.platform == "webgpu" and args.tint is None:
        parser.error("WebGPU requires --tint")
    if args.platform == "metal" and args.converter is None:
        parser.error("Metal requires --converter")

    try:
        shader_cache_gen = resolve_tool(args.shader_cache_gen, "ShaderCacheGen.exe",
                                        "Build the Windows Profile engine with OPTION_SHADERCACHEGEN=ON. "
                                        "For Web packaging with a custom native build location, set CRY_WEB_SHADER_CACHE_GEN.")
        if args.platform == "d3d11":
            from d3d11_shader_cache import build_cache, read_requests
            build_cache(shader_cache_gen, read_requests(args.shader_list), args.output)
            print(f"Wrote {args.output}")
            return

        dxc_option = "CRY_WEB_DXC" if args.platform == "webgpu" else "CRY_METAL_DXC"
        dxc = resolve_tool(args.dxc, "DXC", f"Set {dxc_option} to a current DirectX Shader Compiler executable.")
        if args.platform == "webgpu":
            compiler = resolve_tool(args.tint, "Tint", "Set CRY_WEB_TINT to the Tint executable.")
        else:
            compiler = resolve_tool(args.converter, "CryMetalShaderCompiler", "Build the Metal shader compiler with SPIRV-Cross.")
        shader_lists = args.shader_list or [DEFAULT_SHADER_LIST]
        if args.shader_list is None and args.platform == "metal":
            shader_lists.append(DEFAULT_SHADER_LIST.with_name("MetalShaderList.txt"))
        with TemporaryDirectory(prefix="cryshader-") as temporary:
            work = Path(temporary)
            manifest = export_sources(shader_cache_gen, shader_lists, args.platform, work)
            library = work / "Compiled"
            if args.platform == "webgpu":
                from web_shader_compile import compile_shaders, write_shader_cache
                compile_shaders(manifest, library, dxc, compiler)
                write_shader_cache(library, args.output)
            else:
                from metal_shader_compile import write_metal_shader_cache
                command = [sys.executable, Path(__file__).with_name("metal_shader_compile.py"),
                           manifest, library, "--dxc", dxc, "--converter", compiler]
                subprocess.run(list(map(str, command)), check=True)
                write_metal_shader_cache(library / "shaders.json", args.output)
        print(f"Wrote {args.output}")
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()

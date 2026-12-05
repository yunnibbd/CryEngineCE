"""Compile CryFX-generated HLSL into the WebGPU shader library."""

import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import struct
import subprocess
from tempfile import TemporaryDirectory
from zipfile import BadZipFile, ZIP_DEFLATED, ZipFile, ZipInfo


PROFILES = {"vertex": "vs_6_0", "fragment": "ps_6_0", "compute": "cs_6_0"}
BINDING_HEADER = re.compile(r"\s*\[(\d+)\]\[(\d+)\]:\s*")
ENTRY_HEADER = "Entry Point = "
WEBGPU_CACHE_DIRECTORY = "shaders/cache/webgpu"
SHADER_CACHE_STAGE_DIRECTORIES = {
    "vertex": "cgvshaders",
    "fragment": "cgpshaders",
    "compute": "cgcshaders",
}


def run_compiler(executable, arguments, shader):
    result = subprocess.run([str(executable), *map(str, arguments)], text=True, capture_output=True)
    if result.returncode:
        details = "\n".join(filter(None, (result.stderr.strip(), result.stdout.strip())))
        if "capability 'SampledBuffer'" in details or "capability 'ImageBuffer'" in details:
            details += "\nUse a StructuredBuffer or RWStructuredBuffer in the Web technique, or select a technique without typed buffers."
        raise ValueError(f"{shader}: {Path(executable).name} failed\n{details}")
    return result.stdout


def reflect_shader(output, shader):
    entry = None
    current_binding = None
    bindings = []
    for line in output.splitlines():
        line = line.strip()
        if line.startswith(ENTRY_HEADER):
            if entry is not None:
                raise ValueError(f"{shader}: Expected a single WGSL entry point")
            entry = line[len(ENTRY_HEADER):]
        elif match := BINDING_HEADER.fullmatch(line):
            current_binding = {"group": int(match[1]), "binding": int(match[2])}
            bindings.append(current_binding)
        elif current_binding is not None and " = " in line:
            key, value = line.split(" = ", 1)
            current_binding[key] = value
    if not entry:
        raise ValueError(f"{shader}: Tint did not provide entry point reflection")
    return entry, sorted(bindings, key=lambda binding: (binding["group"], binding["binding"]))


def shader_interface(module):
    """Keep DXC's names, types and resource layout. Only WGSL is sent to the GPU."""
    if len(module) < 20 or len(module) % 4 or struct.unpack_from("<I", module)[0] != 0x07230203:
        raise ValueError("Invalid DXC shader module")
    records = bytearray(module[:20])
    offset = 20
    while offset < len(module):
        opcode, count = struct.unpack_from("<HH", module, offset)
        size = count * 4
        if not count or offset + size > len(module):
            raise ValueError("Invalid DXC shader interface")
        if opcode == 54:  # OpFunction, after all declarations
            break
        if opcode in (5, 6, 43, 59, 71, 72) or 19 <= opcode <= 33:
            records.extend(module[offset:offset + size])
        offset += size
    return records


def remove_unused_gbuffer_depth(text):
    """Keep rasterized depth when the exported GBuffer shader only zero-initializes it."""
    if not re.search(r"\bpixout_gbuffer\s+\w+\s*=\s*\(\s*pixout_gbuffer\s*\)\s*0\s*;", text):
        return text
    output = re.search(r"\bstruct\s+pixout_gbuffer\s*\{([^{}]*)\}", text)
    if not output:
        return text
    field = re.search(r"\bfloat\s+fDepth\s*:\s*SV_Depth(?:LessEqual|GreaterEqual)?\s*;",
                      output[1], flags=re.IGNORECASE)
    if not field:
        return text
    start = output.start(1) + field.start()
    end = output.start(1) + field.end()
    without_depth = text[:start] + text[end:]
    if re.search(r"\bfDepth\b", without_depth, flags=re.IGNORECASE):
        return text
    return without_depth


def prepare_source(source, variant, staging, shader):
    buffers = variant.get("structuredBuffers", [])
    if not isinstance(buffers, list) or any(not isinstance(name, str) or not re.fullmatch(r"\w+", name, re.ASCII) for name in buffers):
        raise ValueError(f"{shader}: Invalid structured buffer override")
    text = source.read_text(encoding="utf-8-sig")
    original = text
    # Shader model 6.0 promotes min16float arithmetic to float. Keep the declared
    # texture's 16-bit storage layout when DXC emits the intermediate for Tint.
    def half_storage(match):
        texture_type, name = match.groups()
        # HLSL uses RWTexture for both access modes. WebGPU can bind a write-only
        # RGBA16F target on core devices. Keep read/write when any use is ambiguous.
        suffix = text[match.end():]
        uses = re.finditer(rf"\b{re.escape(name)}\b", suffix)
        write_only = all(re.match(r"\s*\[[^\[\];{}]+\]\s*=(?!=)", suffix[use.end():]) for use in uses)
        access = "[[vk::ext_decorate(25)]] " if write_only else ""  # NonReadable
        return f'{access}[[vk::image_format("rgba16f")]] {texture_type}<float4> {name}'

    text = re.sub(r"\b(RWTexture(?:1D|2D|3D)(?:Array)?)\s*<\s*min16float4\s*>\s*(\w+)", half_storage, text)
    # The shader-model 6.0 input uses binary32. WGSL supports bitcasts but has no
    # finite-value classification intrinsics. These expressions also operate on vectors.
    classify = {
        "isfinite": "((asuint(x) & 0x7f800000u) != 0x7f800000u)",
        "isinf": "((asuint(x) & 0x7fffffffu) == 0x7f800000u)",
        "isnan": "((asuint(x) & 0x7fffffffu) > 0x7f800000u)",
    }
    for name, expression in classify.items():
        if re.search(rf"\b{name}\s*\(", text):
            text = f"#define {name}(x) {expression}\n" + text
    if variant["stage"] == "fragment":
        if variant["entry"] == "Common_ZPassPS":
            text = remove_unused_gbuffer_depth(text)
        # WGSL preserves the written depth but has no conservative-depth hint.
        text = re.sub(r"\bSV_Depth(?:Less|Greater)Equal\b", "SV_Depth", text, flags=re.I)
        # Fragment position is a built-in, not an interpolated user varying.
        text = re.sub(r"\bsample\s+(float4\s+\w+\s*:\s*SV_Position\b)", r"\1", text, flags=re.I)
    for name in buffers:
        declaration = rf"\b(RW)?Buffer\s*<\s*(uint|int|float)\s*>\s*({re.escape(name)})\b"
        text, count = re.subn(declaration, r"\1StructuredBuffer<\2> \3", text)
        if count != 1:
            raise ValueError(f"{shader}: Expected one scalar typed buffer named {name}")
    if text == original:
        return source
    adapted = staging / "variant.hlsl"
    adapted.write_text(text, encoding="utf-8")
    return adapted


def write_effect_tokens(directory, destination, platform="webgpu"):
    """Ship CryFX tokens and strings. The trailing dependency cache belongs to the host target."""
    effects = sorted((path for path in directory.iterdir() if path.suffix.lower() in (".cfxb", ".cfib")),
                     key=lambda path: path.name)
    if not any(path.suffix.lower() == ".cfxb" for path in effects):
        raise ValueError(f"No tokenized CryFX effects in {directory}")
    with ZipFile(destination, "w", ZIP_DEFLATED) as pak:
        for path in effects:
            data = path.read_bytes()
            if len(data) < 28 or data[:4] != b"FXB0":
                raise ValueError(f"Invalid CryFX token header in {path}")
            strings, local_info, tokens = struct.unpack_from("<III", data, 12)
            if strings != 28 + 4 * tokens or not strings <= local_info <= len(data):
                raise ValueError(f"Invalid CryFX token offsets in {path}")
            pak.writestr(ZipInfo(f"shaders/cache/{platform}/" + path.name.lower()), data[:local_info], compress_type=ZIP_DEFLATED)


def write_depfile(depfile, output, dependencies):
    def escape(path):
        return path.as_posix().replace("$", "$$").replace("#", r"\#").replace(" ", r"\ ")
    depfile.write_text(escape(output) + ": " + " ".join(escape(path) for path in sorted(dependencies)) + "\n",
                       encoding="utf-8")


def shader_permutation_stems(permutation):
    label = re.match(r"([a-zA-Z0-9_.$-]+)/([a-zA-Z0-9_.$-]+)/", permutation)
    if not label:
        return None
    effect, entry = label.groups()
    stem = entry if entry.lower().startswith(effect.lower()) else f"{effect}@{entry}"
    masks = re.findall(r"\((rt|mdv|md|gl|pss|lt)([0-9a-f]+)\)", permutation[label.end():])
    variant_stem = stem + "".join(f"({kind.upper()}{value})" for kind, value in masks if int(value, 16))
    return stem, variant_stem


def copy_cooked_effects(cache, source, directory):
    with ZipFile(source) as effects:
        tokens = sorted(path for path in map(PurePosixPath, effects.namelist()) if
                        path.parent == directory and path.suffix in (".cfxb", ".cfib"))
        if not any(path.suffix == ".cfxb" for path in tokens):
            raise ValueError(f"No cooked CryFX effects in {source}")
        for path in tokens:
            name = path.as_posix()
            cache.writestr(ZipInfo(name), effects.read(name), ZIP_DEFLATED)


def write_shader_cache(library, destination):
    library, destination = Path(library), Path(destination)
    index = json.loads((library / "shaders.json").read_bytes())
    if (not isinstance(index, dict) or index.get("version") != 1 or index.get("effects") != "webshaders.pak" or
            not isinstance(index.get("shaders"), dict) or not index["shaders"]):
        raise ValueError("The WebGPU shader cache requires a compiled index and CryFX effects")
    source_files = {}
    used_names = set()
    destination.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="web-shader-library-", dir=destination.parent) as temporary:
        staged = Path(temporary) / destination.name
        with ZipFile(staged, "w", ZIP_DEFLATED) as cache:
            directory = PurePosixPath(WEBGPU_CACHE_DIRECTORY)
            copy_cooked_effects(cache, library / "webshaders.pak", directory)

            for permutation, shader in sorted(index["shaders"].items()):
                names = shader_permutation_stems(permutation)
                stage_directory = SHADER_CACHE_STAGE_DIRECTORIES.get(shader.get("stage"))
                if names is None or stage_directory is None:
                    raise ValueError(f"Cannot classify the WebGPU shader permutation {permutation}")
                stem, variant_stem = names
                for field, suffix in (("file", ".wgsl"), ("interface", ".sif")):
                    filename = shader[field]
                    if filename in source_files:
                        continue
                    if not re.fullmatch(r"[0-9a-f]{64}" + re.escape(suffix), filename):
                        raise ValueError(f"Invalid cooked WebGPU shader filename: {filename}")
                    payload = (library / filename).read_bytes()
                    if hashlib.sha256(payload).hexdigest() != filename[:64]:
                        raise ValueError(f"Corrupt cooked WebGPU shader file: {filename}")
                    name = stem + suffix
                    if (stage_directory, name.casefold()) in used_names:
                        name = variant_stem + suffix
                    number = 2
                    while (stage_directory, name.casefold()) in used_names:
                        name = f"{variant_stem}-{number}{suffix}"
                        number += 1
                    used_names.add((stage_directory, name.casefold()))
                    source_files[filename] = f"{stage_directory}/{name}"
                    cache.writestr(ZipInfo((directory / source_files[filename]).as_posix()), payload, ZIP_DEFLATED)
            index["sourceFiles"] = source_files
            cache.writestr(ZipInfo((directory / "shaders.json").as_posix()),
                           json.dumps(index, separators=(",", ":"), sort_keys=True), ZIP_DEFLATED)
        staged.replace(destination)


def compile_shaders(manifest, output, dxc, tint, depfile=None):
    manifest = Path(manifest).resolve(strict=True)
    output = Path(output).resolve()
    values = json.loads(manifest.read_text(encoding="utf-8"))
    if not isinstance(values, dict) or values.get("version") != 1 or not isinstance(values.get("shaders"), list):
        raise ValueError(f"Invalid shader manifest {manifest}")
    if not values["shaders"]:
        raise ValueError(f"No shader variants in {manifest}")

    output.parent.mkdir(parents=True, exist_ok=True)
    cache_file = output / ".shader-cache.json"
    try:
        previous = json.loads(cache_file.read_bytes())
    except (FileNotFoundError, ValueError):
        previous = {}
    cache = {}
    hashes = {}
    def digest_file(path):
        if path not in hashes:
            hashes[path] = hashlib.sha256(path.read_bytes()).hexdigest()
        return hashes[path]

    tools = [Path(dxc).resolve(strict=True), Path(tint).resolve(strict=True), Path(__file__).resolve()]
    for name in ("dxcompiler.dll", "libdxcompiler.so", "libdxcompiler.dylib"):
        dll = tools[0].with_name(name)
        if dll.is_file():
            tools.append(dll)
    compiler_key = [digest_file(path) for path in tools]
    dependencies = set(tools)
    rebuilt = 0
    compiled = {}
    with TemporaryDirectory(prefix="web-shaders-", dir=output.parent) as temporary:
        staging = Path(temporary)
        for variant in values["shaders"]:
            if not isinstance(variant, dict) or any(
                not isinstance(variant.get(field), str) or not variant[field]
                for field in ("name", "source", "stage", "entry")
            ):
                raise ValueError("Each shader variant requires a name, source, stage and entry")
            name = variant["name"]
            shader = f"{variant.get('material', variant['source'])} / {variant.get('technique', name)}"
            if name in compiled:
                raise ValueError(f"Duplicate shader variant {name}")
            profile = PROFILES.get(variant["stage"])
            if profile is None:
                raise ValueError(f"{shader}: WebGPU cannot compile the {variant['stage']} stage")

            source = (manifest.parent / variant["source"]).resolve(strict=True)
            key = hashlib.sha256(json.dumps([compiler_key, str(source), digest_file(source), variant],
                                            sort_keys=True).encode()).hexdigest()
            old = previous.get(name, {})
            if old.get("key") == key:
                entry = old["variant"]
                includes = {Path(path): digest for path, digest in old["includes"].items()}
                products = [output / entry["file"], output / entry["interface"]]
                if (all(path.is_file() and digest_file(path) == digest for path, digest in includes.items()) and
                        all(path.is_file() and digest_file(path) == path.stem for path in products)):
                    compiled[name] = entry
                    cache[name] = old
                    dependencies.update([source, *includes, *products])
                    continue
            rebuilt += 1
            web_source = prepare_source(source, variant, staging, shader)
            spirv = staging / "variant.spv"
            wgsl = staging / "variant.wgsl"
            spirv_options = [
                "-spirv", "-HV", "2018", "-T", profile, "-E", variant["entry"], "-Zpr",
                "-fvk-t-shift", 128, "all", "-fvk-s-shift", 256, "all", "-fvk-u-shift", 384, "all",
            ]
            if variant["stage"] == "fragment":
                # D3D register numbers are local to a stage. Keep VS and PS resources independent.
                spirv_options.extend(["-auto-binding-space", 1])
                # Preserve helper invocations for texture derivatives after CryFX alpha clipping.
                spirv_options.append("-fspv-extension=SPV_EXT_demote_to_helper_invocation")
            include_trace = run_compiler(dxc, [
                *spirv_options,
                "-Vi", "-I", source.parent, "-Fo", spirv, web_source,
            ], shader)
            reflection = run_compiler(tint, [
                "--format", "wgsl", "--validate", "true", "--dump-inspector-bindings", "true", "-o", wgsl, spirv,
            ], shader)
            entry, bindings = reflect_shader(reflection, shader)
            digest = hashlib.sha256(wgsl.read_bytes()).hexdigest()
            file_name = f"{digest}.wgsl"
            wgsl.replace(staging / file_name)
            interface = shader_interface(spirv.read_bytes())
            interface_file = hashlib.sha256(interface).hexdigest() + ".sif"
            (staging / interface_file).write_bytes(interface)
            compiled[name] = {
                "interface": interface_file,
                "file": file_name, "entry": entry, "stage": variant["stage"], "bindings": bindings,
                "material": variant.get("material", variant["source"]),
                "technique": variant.get("technique", name),
            }

            includes = {Path(path).resolve(strict=True) for path in
                        re.findall(r"^; Opening file \[(.*)\], stack top \[\d+\]", include_trace, re.MULTILINE)}
            cache[name] = {"key": key, "includes": {str(path): digest_file(path) for path in includes},
                           "variant": compiled[name]}
            dependencies.update([source, *includes, output / file_name, output / interface_file])

        library = {"version": 1, "shaders": compiled}
        if "cryfxTokenDirectory" in values:
            directory = (manifest.parent / values["cryfxTokenDirectory"]).resolve(strict=True)
            dependencies.add(directory)
            dependencies.update(path for path in directory.iterdir() if path.suffix.lower() in (".cfxb", ".cfib"))
            write_effect_tokens(directory, staging / "webshaders.pak")
            library["effects"] = "webshaders.pak"
        index = staging / "shaders.json"
        index.write_text(json.dumps(library, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        output.mkdir(parents=True, exist_ok=True)
        for module in (*staging.glob("*.wgsl"), *staging.glob("*.sif"), *staging.glob("*.pak")):
            os.replace(module, output / module.name)
        cache_stage = staging / cache_file.name
        cache_stage.write_text(json.dumps(cache, sort_keys=True), encoding="utf-8")
        os.replace(cache_stage, cache_file)
        if depfile:
            write_depfile(Path(depfile), output / index.name, dependencies)
        os.replace(index, output / index.name)
    print(f"WebGPU shader cook: {rebuilt} compiled, {len(compiled) - rebuilt} reused")
    return len(compiled)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--dxc", required=True, type=Path)
    parser.add_argument("--tint", required=True, type=Path)
    parser.add_argument("--depfile", type=Path)
    parser.add_argument("--cache-pak", type=Path, help="Also write a CryPak WebGPU shader cache")
    args = parser.parse_args()
    try:
        print(f"Compiled {compile_shaders(args.manifest, args.output, args.dxc, args.tint, args.depfile)} WebGPU shader variants")
        if args.cache_pak:
            write_shader_cache(args.output, args.cache_pak)
    except (OSError, ValueError, BadZipFile) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()

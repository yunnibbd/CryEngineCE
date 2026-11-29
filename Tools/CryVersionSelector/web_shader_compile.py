"""Compile CryFX-generated HLSL into the WebGPU shader library."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile


PROFILES = {"vertex": "vs_6_0", "fragment": "ps_6_0", "compute": "cs_6_0"}
BINDING_HEADER = re.compile(r"\s*\[(\d+)\]\[(\d+)\]:\s*")
ENTRY_HEADER = "Entry Point = "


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


def write_effect_tokens(directory, destination):
    """Ship CryFX tokens and strings. The trailing dependency cache belongs to the host target."""
    effects = sorted(path for path in directory.iterdir() if path.suffix.lower() in (".cfxb", ".cfib"))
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
            pak.writestr("shaders/cache/webgpu/" + path.name.lower(), data[:local_info])


def compile_shaders(manifest, output, dxc, tint):
    manifest = Path(manifest).resolve(strict=True)
    output = Path(output).resolve()
    values = json.loads(manifest.read_text(encoding="utf-8"))
    if not isinstance(values, dict) or values.get("version") != 1 or not isinstance(values.get("shaders"), list):
        raise ValueError(f"Invalid shader manifest {manifest}")
    if not values["shaders"]:
        raise ValueError(f"No shader variants in {manifest}")

    output.parent.mkdir(parents=True, exist_ok=True)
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
            run_compiler(dxc, [
                *spirv_options,
                "-I", source.parent, "-Fo", spirv, web_source,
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

        library = {"version": 1, "shaders": compiled}
        if "cryfxTokenDirectory" in values:
            directory = (manifest.parent / values["cryfxTokenDirectory"]).resolve(strict=True)
            write_effect_tokens(directory, staging / "webshaders.pak")
            library["effects"] = "webshaders.pak"
        index = staging / "shaders.json"
        index.write_text(json.dumps(library, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        output.mkdir(parents=True, exist_ok=True)
        for module in (*staging.glob("*.wgsl"), *staging.glob("*.sif"), *staging.glob("*.pak")):
            os.replace(module, output / module.name)
        os.replace(index, output / index.name)
    return len(compiled)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--dxc", required=True, type=Path)
    parser.add_argument("--tint", required=True, type=Path)
    args = parser.parse_args()
    try:
        print(f"Compiled {compile_shaders(args.manifest, args.output, args.dxc, args.tint)} WebGPU shader variants")
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()

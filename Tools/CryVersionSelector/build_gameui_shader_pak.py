#!/usr/bin/env python3
"""Merge compiled UI2D shaders and optional world effects into a release pak."""

import argparse
import os
from contextlib import ExitStack
from struct import Struct
from tempfile import NamedTemporaryFile
from zipfile import ZIP_DEFLATED, ZipFile
from zlib import crc32


# On-disk records from ResFileLookupDataMan.cpp. These are the desktop caches
# without partial activation. The header contains the compression and FX versions.
COUNT = Struct("<I")
SHADER_LOOKUP = Struct("<IIIIHH")
FX_LOOKUP = Struct("<II")
HEADER_SIZE = 24

UI_EFFECTS = (
    "ui2d.cfxb",
    "common.cfib",
    "fxstreamdefs.cfib",
    "fxconstantdefs.cfib",
    "fxsamplerdefs.cfib",
    "commonmath.cfib",
    "nv_vr.cfib",
    "nv_vr_geometry_shader.cfib",
)
UI_PROGRAMS = (
    "cgvshaders/ui2d@ui2dvs",
    "cgpshaders/ui2d@ui2dps",
    "cgpshaders/ui2d@ui2dalphaps",
)


def decode_lookup(data):
    if len(data) < HEADER_SIZE + 2 * COUNT.size or data[:4] != b"CPCK":
        raise ValueError("Invalid shader lookup file header")
    header = data[:HEADER_SIZE]
    shader_count, = COUNT.unpack_from(data, HEADER_SIZE)
    start = HEADER_SIZE + COUNT.size
    end = start + shader_count * SHADER_LOOKUP.size
    if end + COUNT.size > len(data):
        raise ValueError("Truncated shader lookup records")
    effect_count, = COUNT.unpack_from(data, end)
    if len(data) != end + COUNT.size + effect_count * FX_LOOKUP.size:
        raise ValueError("Unsupported shader lookup file layout")
    shaders = {row[0]: row for row in SHADER_LOOKUP.iter_unpack(data[start:end])}
    effects = {row[0]: row for row in FX_LOOKUP.iter_unpack(data[end + COUNT.size:])}
    if len(shaders) != shader_count or len(effects) != effect_count:
        raise ValueError("Duplicate shader lookup records")
    return header, shaders, effects


def encode_table(records, entry):
    return COUNT.pack(len(records)) + b"".join(entry.pack(*records[key]) for key in sorted(records))


def add_cache(stock, stock_effects, output, backend, cooked, include_world):
    prefix = "shaders/cache/{}/".format(backend)
    header, shaders, effects = decode_lookup(stock.read(prefix + "lookupdata.bin"))
    current_header, current_shaders, current_effects = decode_lookup((cooked / "lookupdata.bin").read_bytes())
    if current_header != header:
        raise ValueError("{} shader cache versions disagree".format(backend))

    effect_paths = {name: cooked / name for name in UI_EFFECTS}
    if include_world:
        for path in cooked.iterdir():
            if path.is_file() and path.suffix.lower() in {".cfxb", ".cfib"} and path.stat().st_size:
                effect_paths[path.name.lower()] = path
        # Keep program data and its stock lookup records from the same cache.
        written = {prefix + name for name in (*effect_paths, *UI_PROGRAMS, "lookupdata.bin")}
        for archive in (stock, stock_effects):
            if archive is None:
                continue
            for entry in archive.infolist():
                name = entry.filename.replace("\\", "/").lower()
                if name.startswith(prefix) and not name.endswith("/") and name not in written:
                    output.writestr(name, archive.read(entry))
                    written.add(name)

    for name, path in sorted(effect_paths.items()):
        data = path.read_bytes()
        if data[:4] != b"FXB0":
            raise ValueError("Invalid compiled effect {}".format(path))
        output.writestr(prefix + name, data)
        key = crc32(name[:-1].encode("ascii"))
        if key in current_effects:
            effects[key] = current_effects[key]

    for name in UI_PROGRAMS:
        path = cooked / name
        data = path.read_bytes()
        key = crc32((prefix + name).encode("ascii"))
        if data[:4] != b"CPCK" or key not in current_shaders:
            raise ValueError("Missing compiled shader or lookup entry for {}".format(path))
        output.writestr(prefix + name, data)
        shaders[key] = current_shaders[key]

    output.writestr(prefix + "lookupdata.bin", header + encode_table(shaders, SHADER_LOOKUP) + encode_table(effects, FX_LOOKUP))


def main():
    from pathlib import Path

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stock", type=Path, required=True, help="Existing engine ShaderCache.pak")
    parser.add_argument("--stock-effects", type=Path, help="Existing engine ShadersBin.pak for world caches")
    parser.add_argument("--d3d11", type=Path, required=True, help="D3D11 cooker directory including lookupdata.bin")
    parser.add_argument("--vulkan", type=Path, required=True, help="Vulkan cooker directory including lookupdata.bin")
    parser.add_argument("--include-world-effects", choices=("d3d11", "vulkan"), action="append", default=[],
                        help="Include the matching project's cooked world effect descriptions for this backend")
    parser.add_argument("--output", type=Path, required=True, help="Release engine/z_gameui_shadercache.pak")
    args = parser.parse_args()
    if any(source and source.resolve() == args.output.resolve() for source in (args.stock, args.stock_effects)):
        parser.error("The output must be a separate pak")
    with NamedTemporaryFile(prefix="gameui-shaders-", dir=str(args.output.parent), delete=False) as staged:
        temporary = Path(staged.name)
    try:
        with ExitStack() as opened:
            stock = opened.enter_context(ZipFile(args.stock))
            stock_effects = opened.enter_context(ZipFile(args.stock_effects)) if args.stock_effects else None
            output = opened.enter_context(ZipFile(temporary, "w", ZIP_DEFLATED))
            add_cache(stock, stock_effects, output, "d3d11", args.d3d11, "d3d11" in args.include_world_effects)
            add_cache(stock, stock_effects, output, "vulkan", args.vulkan, "vulkan" in args.include_world_effects)
        os.replace(str(temporary), str(args.output))
    finally:
        if temporary.exists():
            temporary.unlink()


if __name__ == "__main__":
    main()

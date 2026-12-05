"""Cook native Metal shader libraries from a CryFX export manifest."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path, PurePosixPath
from tempfile import TemporaryDirectory
from threading import Lock
from zipfile import BadZipFile, ZIP_DEFLATED, ZipFile, ZipInfo

from web_shader_compile import (
    PROFILES, SHADER_CACHE_STAGE_DIRECTORIES, copy_cooked_effects, prepare_source, run_compiler, shader_interface,
    shader_permutation_stems, write_effect_tokens,
)


def publish_shader_file(source, output, permutation):
    names = shader_permutation_stems(permutation)
    if names is None:
        source.replace(output / source.name)
        return source.name

    stem, variant_stem = names
    name = stem
    number = 1
    contents = source.read_bytes()
    while True:
        destination = output / f"{name}{source.suffix}"
        try:
            with destination.open("xb") as product:
                product.write(contents)
            return destination.name
        except FileExistsError:
            if destination.is_file() and destination.read_bytes() == contents:
                return destination.name
        # An existing index can still reference an older program with this name.
        if name == stem and variant_stem != stem:
            name = variant_stem
        else:
            number += 1
            name = f"{variant_stem}-{number}"


def publish_shader_files(shaders, staging, output):
    published = {}
    for permutation, shader in sorted(shaders.items()):
        for field in ("file", "interface"):
            name = shader[field]
            if name not in published:
                source = staging / name
                if source.name != name or not source.is_file():
                    continue
                published[name] = publish_shader_file(source, output, permutation)
            shader[field] = published[name]


def cook_one(variant, output, dxc, converter, publish_lock):
    source = Path(variant["source"]).resolve(strict=True)
    profile = PROFILES[variant["stage"]]
    name = variant["name"]
    with TemporaryDirectory(prefix="metal-shader-", dir=output.parent) as scratch:
        scratch = Path(scratch)
        hlsl = prepare_source(source, variant, scratch, name)
        spirv = scratch / "shader.spv"
        metal = scratch / "shader.metal"
        bindings = scratch / "bindings.json"
        options = [
            "-spirv", "-HV", "2018", "-T", profile, "-E", variant["entry"], "-Zpr",
            "-fvk-t-shift", "128", "all", "-fvk-s-shift", "256", "all", "-fvk-u-shift", "384", "all",
        ]
        if variant["stage"] == "vertex":
            options.append("-fspv-reflect")
        run_compiler(dxc, [*options, "-I", source.parent, "-Fo", spirv, hlsl], name)
        run_compiler(converter, [spirv, variant["entry"], metal, bindings], name)
        info = json.loads(bindings.read_bytes())
        info["stage"] = variant["stage"]
        program = metal.read_bytes()
        interface = shader_interface(spirv.read_bytes())
        info["file"] = hashlib.sha256(program).hexdigest() + ".metal"
        info["interface"] = hashlib.sha256(interface).hexdigest() + ".sif"
        with publish_lock:
            for path, contents in ((info["file"], program), (info["interface"], interface)):
                destination = output / path
                if destination.is_file():
                    continue
                product = scratch / path
                product.write_bytes(contents)
                product.replace(destination)
    return name, info


def link_libraries(index, jobs):
    data = json.loads(index.read_bytes())
    variants = data["shaders"].values()
    modules = {variant["file"] for variant in variants}
    with TemporaryDirectory(prefix="metal-link-", dir=index.parent) as temporary:
        scratch = Path(temporary)

        def compile_module(name):
            source = index.parent / name
            if source.name != name or not source.is_file():
                raise ValueError(f"Invalid Metal shader module: {name}")
            if source.suffix == ".metallib":
                return name, name
            if source.suffix != ".metal":
                raise ValueError(f"Expected a Metal shader source: {name}")
            binary = scratch / source.with_suffix(".metallib").name
            run_compiler("xcrun", ["--sdk", "macosx", "metal", "-std=metal3.1", "-O2",
                                   "-fpreserve-invariance", source, "-o", binary], name)
            filename = hashlib.sha256(binary.read_bytes()).hexdigest() + ".metallib"
            binary.replace(scratch / filename)
            return name, filename

        with ThreadPoolExecutor(max_workers=jobs) as pool:
            binaries = dict(pool.map(compile_module, modules))
        for variant in variants:
            variant["file"] = binaries[variant["file"]]
        publish_shader_files(data["shaders"], scratch, index.parent)
        staged = scratch / index.name
        staged.write_text(json.dumps(data, sort_keys=True), encoding="utf-8")
        staged.replace(index)
    print(f"Linked {len(modules)} Metal shader libraries")


def write_metal_shader_cache(index, destination):
    index, destination = Path(index), Path(destination)
    data = json.loads(index.read_bytes())
    if (not isinstance(data, dict) or data.get("version") != 1 or data.get("effects") != "metalshaders.pak" or
            not isinstance(data.get("shaders"), dict) or not data["shaders"]):
        raise ValueError("The Metal shader cache requires a compiled index and CryFX effects")
    effects = index.parent / data.pop("effects")
    files = {}
    for _, variant in sorted(data["shaders"].items()):
        stage_directory = SHADER_CACHE_STAGE_DIRECTORIES.get(variant.get("stage"), "")
        for field in ("file", "interface"):
            name = variant[field]
            # Indices from older cooks may omit the stage. Keep those files at the cache root.
            variant[field] = files.setdefault(name, f"{stage_directory}/{name}" if stage_directory else name)
    if len(files) != len({name.casefold() for name in files}):
        raise ValueError("Metal shader cache filenames must be unique regardless of case")

    directory = PurePosixPath("shaders/cache/metal")
    destination.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="metal-shader-cache-", dir=destination.parent) as temporary:
        staged = Path(temporary) / destination.name
        with ZipFile(staged, "w") as cache:
            copy_cooked_effects(cache, effects, directory)
            for name, member in sorted(files.items()):
                source = index.parent / name
                if source.name != name or source.suffix not in (".metal", ".metallib", ".sif") or not source.stat().st_size:
                    raise ValueError(f"Invalid Metal shader file: {name}")
                cache.writestr(ZipInfo((directory / member).as_posix()), source.read_bytes())
            cache.writestr(ZipInfo((directory / "shaders.json").as_posix()),
                           json.dumps(data, separators=(",", ":"), sort_keys=True), ZIP_DEFLATED)
        staged.replace(destination)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("output", type=Path, nargs="?")
    parser.add_argument("--dxc", type=Path)
    parser.add_argument("--converter", type=Path)
    parser.add_argument("--link", action="store_true", help="Link a cooked shaders.json to native libraries using Xcode")
    parser.add_argument("--cache-pak", type=Path, help="Write a CryPak Metal shader cache from a cooked shaders.json")
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    if args.cache_pak:
        if args.output or args.dxc or args.converter or args.link:
            parser.error("--cache-pak takes a cooked shaders.json and a destination pak")
        try:
            write_metal_shader_cache(args.manifest, args.cache_pak)
        except (OSError, ValueError, BadZipFile) as error:
            parser.exit(1, f"{error}\n")
        return False
    if args.link:
        if args.output or args.dxc or args.converter:
            parser.error("--link takes the cooked shaders.json and writes its native libraries alongside it")
        try:
            link_libraries(args.manifest.resolve(strict=True), args.jobs)
        except (OSError, ValueError) as error:
            parser.exit(1, f"{error}\n")
        return False
    if not (args.output and args.dxc and args.converter):
        parser.error("Cooking requires an output directory, --dxc and --converter")
    manifest = json.loads(args.manifest.read_bytes())
    variants = manifest["shaders"]
    args.output.mkdir(parents=True, exist_ok=True)
    shaders = {}
    failures = []
    publish_lock = Lock()
    with TemporaryDirectory(prefix="metal-cook-", dir=args.output) as temporary:
        staging = Path(temporary)
        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            futures = [pool.submit(cook_one, variant, staging, args.dxc, args.converter, publish_lock) for variant in variants]
            for future in futures:
                try:
                    name, product = future.result()
                except (OSError, ValueError) as error:
                    failures.append(str(error))
                    continue
                shaders[name] = product
        publish_shader_files(shaders, staging, args.output)

        index = {"version": 1, "shaders": shaders}
        if "cryfxTokenDirectory" in manifest:
            directory = (args.manifest.parent / manifest["cryfxTokenDirectory"]).resolve(strict=True)
            index["effects"] = "metalshaders.pak"
            effects = staging / index["effects"]
            write_effect_tokens(directory, effects, "metal")
            effects.replace(args.output / effects.name)
        staged_index = staging / "shaders.json"
        staged_index.write_text(json.dumps(index, sort_keys=True), encoding="utf-8")
        staged_index.replace(args.output / staged_index.name)
    for failure in failures:
        print(failure)
    print(f"Cooked {len(shaders)} Metal shaders, {len(failures)} failed")
    return bool(failures)


if __name__ == "__main__":
    raise SystemExit(main())

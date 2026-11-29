"""Publish an Emscripten launcher and cooked resource groups as a static site."""

import argparse
from copy import copy
from fnmatch import fnmatchcase
import hashlib
import json
import re
from pathlib import Path, PurePosixPath
import shutil
from tempfile import TemporaryDirectory
from zipfile import BadZipFile, ZIP_DEFLATED, ZIP_STORED, ZipFile
from zlib import compress

from release_project import publish_native_release, read_cry_pak_entry


CHUNK_SIZE = 8 * 1024 * 1024


def relative_resource_path(name):
    if not isinstance(name, str) or not name or "\\" in name:
        raise ValueError(f"Invalid resource path {name!r}")
    relative = PurePosixPath(name)
    if not relative.parts or relative.is_absolute() or ".." in relative.parts or relative.as_posix() != name:
        raise ValueError(f"Invalid resource path {name!r}")
    root_component = relative.parts[0].casefold()
    if root_component == "user" or root_component.startswith(".cry-web-"):
        raise ValueError(f"Resource path is reserved by the WebLauncher: {name}")
    return relative


def resource_path(root, name):
    relative = relative_resource_path(name)
    source = root.joinpath(*relative.parts).resolve(strict=True)
    source.relative_to(root)
    if not source.is_file():
        raise ValueError(f"Resource is not a file: {source}")
    return source


def level_resources(resources, level_pak):
    source = resource_path(resources, level_pak)
    with ZipFile(source) as archive:
        with read_cry_pak_entry(archive, archive.getinfo("resourcelist.txt")) as stream:
            names = stream.read().decode("utf-8-sig").splitlines()
    prefix = PurePosixPath(level_pak).parts[0].lower() + "/"
    paths = {name.strip().replace("\\", "/").lower() for name in names if name.strip()}
    return {name[len(prefix):] if name.startswith(prefix) else name for name in paths}


def build_pak_subset(source, destination, patterns, compression=ZIP_DEFLATED, recorded=()):
    if not isinstance(patterns, list) or (not patterns and not recorded) or any(not isinstance(pattern, str) or not pattern for pattern in patterns):
        raise ValueError(f"{destination.name} requires non-empty member patterns")
    patterns = {pattern.lower() for pattern in patterns}
    wildcards = {pattern for pattern in patterns if any(c in pattern for c in "*?[")}
    exact = patterns - wildcards
    matched = set()
    names = set()
    destination.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(source) as original, ZipFile(destination, "w", compression, allowZip64=False) as subset:
        for entry in original.infolist():
            if entry.is_dir():
                continue
            relative = entry.filename.replace("\\", "/")
            name = relative.lower()
            selections = {pattern for pattern in wildcards if fnmatchcase(name, pattern)}
            if name in exact:
                selections.add(name)
            if not selections and name not in recorded:
                # RC stores streamed DDS mips and alpha planes alongside the base texture.
                if not recorded or re.sub(r"(\.dds)\.(?:\d+a?|a)$", r"\1", name) not in recorded:
                    continue
            relative_resource_path(relative)
            if name in names:
                raise ValueError(f"Duplicate resource {entry.filename} in {source.name}")
            names.add(name)
            matched.update(selections)
            with read_cry_pak_entry(original, entry) as src, subset.open(name, "w") as dst:
                shutil.copyfileobj(src, dst, CHUNK_SIZE)
    if matched != patterns:
        raise ValueError(f"{source.name} has no members matching {', '.join(sorted(patterns - matched))}")
    if not names:
        raise ValueError(f"{source.name} contains no resources selected for {destination.name}")


def map_static_plugins(source, destination, plugin_names):
    remaining = set(plugin_names)
    with ZipFile(source) as original, ZipFile(destination, "w", allowZip64=False) as mapped:
        for entry in original.infolist():
            if entry.is_dir():
                continue
            with read_cry_pak_entry(original, entry) as src:
                if entry.filename.lower() == "game.cryproject":
                    project = json.load(src)
                    for plugin in project.get("require", {}).get("plugins", []):
                        path = plugin.get("path", "").replace("\\", "/").lower()
                        if path in plugin_names:
                            plugin["path"] = plugin_names[path]
                            plugin.pop("platforms", None)
                            remaining.discard(path)
                    mapped.writestr(copy(entry), json.dumps(project, indent=2))
                else:
                    with mapped.open(copy(entry), "w") as dst:
                        shutil.copyfileobj(src, dst, CHUNK_SIZE)
    if remaining:
        raise ValueError(f"No matching project plug-in for {', '.join(sorted(remaining))}")


def validate_groups(groups, startup):
    if not isinstance(groups, dict) or not isinstance(startup, str) or startup not in groups:
        raise ValueError("The layout must specify an existing startup group")
    for name, group in groups.items():
        if not isinstance(group, dict) or not isinstance(group.get("assets"), list):
            raise ValueError(f"Group {name} requires an assets list")
        dependencies = group.get("dependencies", [])
        if not isinstance(dependencies, list) or any(not isinstance(dep, str) or dep not in groups for dep in dependencies):
            raise ValueError(f"Group {name} has an invalid dependency")

    visited = set()
    visiting = set()

    def visit(name):
        if name in visited:
            return
        if name in visiting:
            raise ValueError(f"Resource group dependency cycle at {name}")
        visiting.add(name)
        for dep in groups[name].get("dependencies", []):
            visit(dep)
        visiting.remove(name)
        visited.add(name)

    for name in groups:
        visit(name)


def startup_assets(groups, name, visited):
    if name in visited:
        return
    visited.add(name)
    group = groups[name]
    yield from group["assets"]
    for dependency in group.get("dependencies", []):
        yield from startup_assets(groups, dependency, visited)


def write_chunks(source, asset_dir):
    chunks = []
    size = 0
    with source.open("rb") as stream:
        while block := stream.read(CHUNK_SIZE):
            compressed = compress(block, level=3)
            use_compressed = len(compressed) + 64 < len(block)
            payload = compressed if use_compressed else block
            digest = hashlib.sha256(payload).hexdigest()
            chunk = asset_dir / digest
            if not chunk.is_file():
                chunk.write_bytes(payload)
            record = {"sha256": digest, "bytes": len(block)}
            if use_compressed:
                record.update({"codec": "deflate", "transferBytes": len(payload)})
            chunks.append(record)
            size += len(block)
    return {"bytes": size, "chunks": chunks}


def publish_web(launcher, resources, layout, output, startup_budget, shader_library=None, resident_budget=512 * 1024 * 1024):
    launcher = Path(launcher).resolve(strict=True)
    resources = Path(resources).resolve(strict=True)
    output = Path(output).resolve()
    if launcher.suffix.lower() != ".html":
        raise ValueError("Select the WebLauncher .html build output")
    if output in (launcher.parent, resources) or output in launcher.parents or output in resources.parents:
        raise ValueError("Select a release directory separate from the build and cooked resources")

    layout = json.loads(Path(layout).read_text(encoding="utf-8"))
    if not isinstance(layout, dict) or layout.get("version") != 1:
        raise ValueError("Unsupported resource layout version")
    groups = layout.get("groups")
    startup = layout.get("startup")
    validate_groups(groups, startup)
    launch_arguments = layout.get("launchArguments", [])
    if not isinstance(launch_arguments, list) or any(not isinstance(arg, str) or "\0" in arg for arg in launch_arguments):
        raise ValueError("launchArguments must be an array of command line arguments")
    static_plugins = layout.get("staticPluginNames", {})
    if not isinstance(static_plugins, dict) or any(not isinstance(name, str) or not name for name in static_plugins.values()):
        raise ValueError("staticPluginNames must map project plug-in paths to linked factory names")
    if startup_budget <= 0 or resident_budget < startup_budget:
        raise ValueError("Resource budgets must be positive and the resident budget must cover startup")
    subsets = layout.get("pakSubsets", {})
    if not isinstance(subsets, dict):
        raise ValueError("pakSubsets must map output pak paths to source archives and member patterns")
    paths = {}
    path_keys = set()
    for group in groups.values():
        for name in group["assets"]:
            relative_resource_path(name)
            path = None if name in subsets else resource_path(resources, name)
            if name not in paths:
                key = name.casefold()
                if key in path_keys:
                    raise ValueError(f"Resource paths differ only in case: {name}")
                path_keys.add(key)
                paths[name] = path

    worker_inflated_paks = layout.get("workerInflatedPaks", [])
    if not isinstance(worker_inflated_paks, list) or any(
        not isinstance(name, str) or name not in paths or not name.lower().endswith(".pak")
        for name in worker_inflated_paks
    ):
        raise ValueError("workerInflatedPaks must list pak files used by the resource groups")
    worker_inflated_paks = set(worker_inflated_paks)

    levels = layout.get("levels", {})
    if not isinstance(levels, dict):
        raise ValueError("The level catalog must map cooked level directories to resource groups")
    level_paths = {}
    for folder, group in levels.items():
        pak = f"{folder}/level.pak"
        resource_path(resources, pak)
        if not isinstance(group, str) or group not in groups or pak not in startup_assets(groups, group, set()):
            raise ValueError(f"Resource group for {folder} must include {pak}")
        canonical = folder.lower()
        if canonical in level_paths:
            raise ValueError(f"Level directories differ only in case: {folder}")
        level_paths[canonical] = group

    if shader_library is not None:
        shader_library = Path(shader_library).resolve(strict=True)
        shader_index = shader_library / "shaders.json"
        shader_index_bytes = shader_index.read_bytes()
        shader_data = json.loads(shader_index_bytes)
        if not isinstance(shader_data, dict) or shader_data.get("version") != 1 or not isinstance(shader_data.get("shaders"), dict):
            raise ValueError(f"Invalid WebGPU shader library {shader_index}")
        modules = {"shaders.json"}
        for shader in shader_data["shaders"].values():
            if not isinstance(shader, dict) or not isinstance(shader.get("file"), str) or not shader["file"].endswith(".wgsl"):
                raise ValueError(f"Invalid WebGPU shader module in {shader_index}")
            modules.add(shader["file"])
            if "interface" in shader:
                interface = shader["interface"]
                if not isinstance(interface, str) or not re.fullmatch(r"[0-9a-f]{64}\.sif", interface):
                    raise ValueError(f"Invalid WebGPU shader interface in {shader_index}")
                modules.add(interface)
        if shader_data.get("effects") != "webshaders.pak":
            raise ValueError("The Web shader library needs CryFX effect metadata. Set cryfxTokenDirectory in the shader manifest.")
        effects = "Engine/webshaders.pak"
        if effects.casefold() in path_keys:
            raise ValueError(f"Shader library conflicts with a resource: {effects}")
        paths[effects] = resource_path(shader_library, "webshaders.pak")
        path_keys.add(effects.casefold())
        groups[startup]["assets"].append(effects)
        for module in sorted(modules):
            name = "Engine/Shaders/WebGPU/" + module
            if name.casefold() in path_keys:
                raise ValueError(f"Shader library conflicts with a resource: {name}")
            paths[name] = resource_path(shader_library, module)
            path_keys.add(name.casefold())
            groups[startup]["assets"].append(name)

    output.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="cry-web-release-", dir=output.parent) as temporary:
        if shader_library is not None:
            # A concurrent cook can publish a new index. Package the index that selected these modules.
            index = Path(temporary) / "shaders.json"
            index.write_bytes(shader_index_bytes)
            paths["Engine/Shaders/WebGPU/shaders.json"] = index
        recorded_levels = {}
        for name, subset in subsets.items():
            if name not in paths or not name.lower().endswith(".pak") or not isinstance(subset, dict):
                raise ValueError(f"Invalid or unused pak subset {name}")
            source = resource_path(resources, subset.get("source"))
            destination = Path(temporary) / "subsets" / relative_resource_path(name)
            compression = ZIP_STORED if name in worker_inflated_paks else ZIP_DEFLATED
            recorded = ()
            if "levelResourceList" in subset:
                level_pak = subset["levelResourceList"]
                if not isinstance(level_pak, str) or level_pak not in paths:
                    raise ValueError(f"{name} must reference a packaged level pak")
                if level_pak not in recorded_levels:
                    recorded_levels[level_pak] = level_resources(resources, level_pak)
                recorded = recorded_levels[level_pak]
            build_pak_subset(source, destination, subset.get("members", []), compression, recorded)
            paths[name] = destination

        if static_plugins:
            if "config.pak" not in paths:
                raise ValueError("Static plug-in mapping requires config.pak")
            destination = Path(temporary) / "config.pak"
            map_static_plugins(paths["config.pak"], destination, {
                path.replace("\\", "/").lower(): name for path, name in static_plugins.items()
            })
            paths["config.pak"] = destination

        for name in sorted(worker_inflated_paks - subsets.keys()):
            destination = Path(temporary) / "stored" / relative_resource_path(name)
            build_pak_subset(paths[name], destination, ["*"], ZIP_STORED)
            paths[name] = destination

        startup_names = set(startup_assets(groups, startup, set()))
        startup_size = sum(paths[name].stat().st_size for name in startup_names)
        if startup_size > startup_budget:
            raise ValueError(f"Startup needs {startup_size} bytes, exceeding its {startup_budget} byte budget")
        for group in groups.keys() - {startup}:
            resident = startup_names.union(startup_assets(groups, group, set()))
            resident_size = sum(paths[name].stat().st_size for name in resident)
            if resident_size > resident_budget:
                raise ValueError(f"{group} needs {resident_size} resident resource bytes, exceeding its {resident_budget} byte budget")

        stage = Path(temporary) / "package"
        assets = stage / "assets"
        assets.mkdir(parents=True)
        shutil.copy2(launcher, stage / "index.html")
        for suffix in (".js", ".wasm"):
            build_file = launcher.with_suffix(suffix)
            shutil.copy2(build_file, stage / build_file.name)
        shutil.copy2(launcher.with_name("AssetWorker.js"), stage / "AssetWorker.js")

        files = {name: write_chunks(path, assets) for name, path in paths.items()}
        startup_chunks = {
            chunk["sha256"]: chunk.get("transferBytes", chunk["bytes"])
            for name in startup_names for chunk in files[name]["chunks"]
        }
        manifest = {
            "version": 1, "startup": startup, "groups": groups, "files": files,
            "levels": level_paths, "startupBytes": startup_size,
            "startupTransferBytes": sum(startup_chunks.values()), "residentBudget": resident_budget,
            "launchArguments": launch_arguments,
        }
        (stage / "packages.json").write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        publish_native_release(str(stage), str(output))
    return len(paths), startup_size


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--launcher", type=Path, required=True)
    parser.add_argument("--resources", type=Path, required=True)
    parser.add_argument("--layout", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--shaders", type=Path, help="Directory containing the compiled WGSL shader library")
    parser.add_argument("--startup-budget", type=int, required=True, help="Maximum startup resource bytes")
    parser.add_argument("--resident-budget", type=int, default=512 * 1024 * 1024, help="Maximum resident resource bytes")
    args = parser.parse_args()
    try:
        count, startup = publish_web(args.launcher, args.resources, args.layout, args.output, args.startup_budget,
                                     args.shaders, args.resident_budget)
        print(f"Published {count} resources, {startup} bytes needed before startup")
    except (OSError, ValueError, BadZipFile) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()

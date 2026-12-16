"""Cook and install the Windows D3D11 shader cache used by native GameSDK builds."""

from contextlib import ExitStack
from copy import copy
import hashlib
import json
import os
import re
import shutil
import struct
from tempfile import NamedTemporaryFile, TemporaryDirectory
from zipfile import BadZipFile, ZIP_DEFLATED, ZIP_STORED, ZipFile
from zlib import crc32

from build_gameui_shader_pak import decode_lookup
from shader_cache_host import ENGINE, run_shader_cache_gen


PREFIX = "shaders/cache/d3d11/"
MANIFEST = PREFIX + "cook.json"
DEFAULT_REQUESTS = os.path.join(ENGINE, "Code", "GameSDK", "Resources", "D3D11ShaderList.txt")
REQUEST = re.compile(r"<2>[\w@$]+(?:\([^)]*\)){6}\((?:VS|PS|CS|GS|HS|DS)\)", re.I)
PROGRAM = re.compile(PREFIX + r"cg[cdghpv]shaders/[^/]+(?:/[^/]+)?$")
PROGRAM_HEADER = struct.Struct("<4siiI")
EFFECT_HEADER = struct.Struct("<4sIHHIIII")
SHADER_PAKS = ("ShaderCache.pak", "ShadersBin.pak", "ShaderCacheStartup.pak", "z_gameui_shadercache.pak")
DDGI_PROGRAMS = {PREFIX + "cgcshaders/deferredshading@tiledstaticddgi" + suffix + "cs"
                 for suffix in ("", "pair", "volumes", "probeplacement")}


def read_requests(paths=None):
    requests = set()
    for path in paths or (DEFAULT_REQUESTS,):
        with open(path, encoding="utf-8-sig") as source:
            for row in source:
                request = row.strip()
                if not request or request.startswith("//"):
                    continue
                if request.startswith("[ShaderList_PC.txt]"):
                    request = request[len("[ShaderList_PC.txt]"):]
                if REQUEST.fullmatch(request) is None:
                    raise ValueError(f"Invalid D3D11 shader request in {path}: {row.strip()}")
                requests.add(request)
    if not requests:
        raise ValueError("The D3D11 shader request list is empty")
    return sorted(requests)


def files_under(root):
    return sorted(os.path.join(directory, name) for directory, _, files in os.walk(root) for name in files)


def packaged_source_crcs(engine_output, game_shaders):
    prefix = "shaders/hwscripts/cryfx/"
    with ZipFile(os.path.join(engine_output, "Shaders.pak")) as archive:
        sources = {entry.filename.replace("\\", "/").lower(): entry.CRC for entry in archive.infolist()}
    crcs = {name[len(prefix):]: checksum for name, checksum in sources.items() if name.startswith(prefix)}
    for path in files_under(os.path.join(game_shaders, "HWScripts", "CryFX")):
        if path.lower().endswith((".cfx", ".cfi")):
            with open(path, "rb") as source:
                crcs[os.path.basename(path).lower()] = crc32(source.read())
    return crcs


def cache_key(host, requests, game_shaders=None):
    digest = hashlib.sha256("\n".join(requests).encode("utf-8"))
    shader_dir = os.path.join(ENGINE, "Engine", "Shaders")
    host_dir = os.path.dirname(host)
    inputs = [__file__, os.path.join(os.path.dirname(__file__), "shader_cache_host.py"),
              host, os.path.join(host_dir, "CrySystem.dll"), os.path.join(host_dir, "CryRenderD3D11.dll")]
    inputs += files_under(os.path.join(shader_dir, "HWScripts"))
    inputs += [os.path.join(shader_dir, name) for name in sorted(os.listdir(shader_dir)) if name.endswith(".ext")]
    if game_shaders is not None and os.path.isdir(game_shaders):
        inputs += files_under(game_shaders)
    for path in inputs:
        digest.update(os.fspath(path).encode("utf-8"))
        with open(path, "rb") as source:
            digest.update(hashlib.sha256(source.read()).digest())
    return digest.hexdigest()


def validate_cache(path, expected_key=None, source_crcs=None):
    """Verify bytecode directories against their lookup records, not just the PAK filename."""
    try:
        with ZipFile(path) as archive:
            manifest = json.loads(archive.read(MANIFEST))
            if not isinstance(manifest, dict) or manifest.get("version") != 1 or (expected_key and manifest.get("inputs") != expected_key):
                raise ValueError("the cache was built for different shader inputs")
            _, lookup, _ = decode_lookup(archive.read(PREFIX + "lookupdata.bin"))
            effect_crcs = {}
            for name in archive.namelist():
                if not name.startswith(PREFIX) or not name.endswith((".cfxb", ".cfib")):
                    continue
                with archive.open(name) as effect:
                    signature, token_crc, _, _, _, _, _, source_crc = EFFECT_HEADER.unpack(effect.read(EFFECT_HEADER.size))
                if signature != b"FXB0":
                    raise ValueError(f"invalid CryFX tokens in {name}")
                relative = name[len(PREFIX):]
                if source_crcs is not None and source_crcs.get(relative[:-1]) != source_crc:
                    raise ValueError(f"CryFX source checksum for {relative[:-1]} differs from the packaged cache. "
                                     "Cook Shaders.pak with the same shader sources and Resource Compiler.")
                effect_crcs[relative] = token_crc
            if not effect_crcs:
                raise ValueError("the CryFX tokens are missing")
            variants = 0
            programs = 0
            missing_ddgi = DDGI_PROGRAMS.copy()
            for entry in archive.infolist():
                if PROGRAM.fullmatch(entry.filename) is None or entry.is_dir():
                    continue
                with archive.open(entry) as shader:
                    signature, _, count, directory = PROGRAM_HEADER.unpack(shader.read(PROGRAM_HEADER.size))
                if signature != b"CPCK" or count <= 0 or not PROGRAM_HEADER.size <= directory < entry.file_size:
                    raise ValueError(f"invalid program resource {entry.filename}")
                record = lookup.get(crc32(entry.filename.encode("ascii")))
                if record is None or not 0 < record[1] <= count or record[2] != directory:
                    raise ValueError(f"inconsistent lookup data for {entry.filename}")
                effect = entry.filename[len(PREFIX):].split("/", 1)[1].split("@", 1)[0] + ".cfxb"
                if record[3] != effect_crcs.get(effect):
                    raise ValueError(f"CryFX token checksum for {entry.filename} does not match its lookup record")
                # Each DDGI kernel is used both with and without screen-space reflections
                # (including probe capture), with two GI flag combinations per path.
                if count >= 4:
                    missing_ddgi.discard(entry.filename)
                programs += 1
                variants += count
            if missing_ddgi:
                raise ValueError("Missing D3D11 DDGI variants: " + ", ".join(sorted(missing_ddgi)))
            if not programs or programs != manifest["programs"] or variants != manifest["variants"]:
                raise ValueError("the compiled program or variant count does not match the cache manifest")
            damaged = archive.testzip()
            if damaged:
                raise ValueError(f"corrupt archive entry {damaged}")
            return variants
    except (BadZipFile, KeyError, OSError, ValueError, struct.error) as error:
        raise ValueError(f"Invalid D3D11 shader cache at {path}: {error}") from error


def write_cache(cache, output, key):
    directory = os.path.dirname(os.path.abspath(output))
    os.makedirs(directory, exist_ok=True)
    with NamedTemporaryFile(dir=directory, prefix=".d3d11-", delete=False) as file:
        staged = file.name
    try:
        programs = 0
        variants = 0
        # CryPak can seek directly to the entries in an already compressed CPCK program.
        with ZipFile(staged, "w", ZIP_STORED, allowZip64=False) as archive:
            for path in files_under(cache):
                name = PREFIX + os.path.relpath(path, cache).replace("\\", "/").lower()
                if PROGRAM.fullmatch(name):
                    with open(path, "rb") as shader:
                        header = shader.read(PROGRAM_HEADER.size)
                    if len(header) < PROGRAM_HEADER.size:
                        continue
                    _, _, count, _ = PROGRAM_HEADER.unpack(header)
                    if count <= 0:
                        continue
                    programs += 1
                    variants += count
                elif not name.endswith((".cfxb", ".cfib", "/lookupdata.bin")):
                    continue
                archive.write(path, name)
            archive.writestr(MANIFEST, json.dumps({"version": 1, "inputs": key, "programs": programs, "variants": variants}))
        validate_cache(staged, key)
        os.replace(staged, output)
    finally:
        if os.path.exists(staged):
            os.unlink(staged)


def build_cache(host, requests, output, game_shaders=None, key=None):
    host = os.path.abspath(host)
    key = key or cache_key(host, requests, game_shaders)
    with TemporaryDirectory(prefix="cry-d3d11-") as temporary:
        result = run_shader_cache_gen(host, requests, "d3d11", temporary, game_shaders)
        lines = result.stdout.decode(errors="replace").splitlines()
        summary = next((line for line in reversed(lines) if line.startswith("Combinations:")), "")
        if result.returncode or not re.search(r"Compiled: [1-9]\d*", summary):
            raise ValueError("ShaderCacheGen did not compile D3D11 shaders\n" + "\n".join(lines[-24:]))
        write_cache(os.path.join(temporary, "user", "shaders", "cache", "d3d11"), output, key)


def install_cache(engine_output, cache, read_entry, source_crcs=None):
    """Replace the D3D11 entries together so old archives cannot shadow the new lookup."""
    validate_cache(cache, source_crcs=source_crcs)
    with ZipFile(cache) as cooked:
        for filename in SHADER_PAKS:
            destination = os.path.join(engine_output, filename)
            install = filename == "ShaderCache.pak"
            if not os.path.exists(destination) and not install:
                continue
            with NamedTemporaryFile(dir=engine_output, prefix=".shader-pak-", delete=False) as file:
                staged = file.name
            try:
                with ExitStack() as opened:
                    old = opened.enter_context(ZipFile(destination)) if os.path.exists(destination) else None
                    archive = opened.enter_context(ZipFile(staged, "w", ZIP_DEFLATED, allowZip64=False))
                    if old is not None:
                        for entry in old.infolist():
                            name = entry.filename.replace("\\", "/").lower()
                            if name.startswith((PREFIX, "shadercache/d3d11/")) or entry.is_dir():
                                continue
                            with read_entry(old, entry) as source, archive.open(copy(entry), "w") as output:
                                shutil.copyfileobj(source, output)
                    if install:
                        for entry in cooked.infolist():
                            with cooked.open(entry) as source, archive.open(copy(entry), "w") as output:
                                shutil.copyfileobj(source, output)
                os.replace(staged, destination)
            finally:
                if os.path.exists(staged):
                    os.unlink(staged)
    return validate_cache(os.path.join(engine_output, SHADER_PAKS[0]), source_crcs=source_crcs)

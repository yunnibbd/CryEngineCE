"""Precompile recorded Windows Vulkan shader requests in an isolated directory."""
import argparse
import os
from pathlib import Path
import re
import struct
import sys

from shader_cache_host import ENGINE, run_shader_cache_gen

REQUEST = re.compile(r"<2>(?P<program>[\w@$]+)(?:\([^)]*\)){5}\([0-9a-f]+\)\((?P<stage>VS|PS|CS|GS|HS|DS)\)\([A-Za-z0-9+/]*={0,2}\)", re.I)
PROGRAM = re.compile(r"cg[cdghpv]shaders/[^/]+(?:/[^/]+)?$", re.I)
HEADER = struct.Struct("<4siiI")


def read_requests(paths):
    requests = set()
    for path in paths:
        with path.open(encoding="utf-8-sig") as source:
            for line in source:
                line = line.strip()
                if not line or line.startswith("//"):
                    continue
                if line.startswith("[ShaderList_PC.txt]"):
                    line = line[len("[ShaderList_PC.txt]"):]
                if not REQUEST.fullmatch(line):
                    raise ValueError("Invalid shader request in {}: {}".format(path, line))
                requests.add(line)
    if not requests:
        raise ValueError("No Vulkan shader requests were supplied")
    return sorted(requests)


def check_programs(cache, requests):
    expected = set()
    for request in requests:
        match = REQUEST.fullmatch(request)
        stage = match.group("stage")[0].lower()
        expected.add("cg{}shaders/{}".format(stage, match.group("program").lower()))
    programs = variants = 0
    for filename in cache.rglob("*"):
        relative = filename.relative_to(cache).as_posix()
        if not filename.is_file() or not PROGRAM.fullmatch(relative):
            continue
        with filename.open("rb") as source:
            header = source.read(HEADER.size)
        if len(header) != HEADER.size:
            raise ValueError("Truncated program: " + str(filename))
        magic, _, count, directory = HEADER.unpack(header)
        if magic != b"CPCK" or count < 0:
            raise ValueError("Invalid program: " + str(filename))
        if not count:
            continue  # The engine creates empty resource containers as well.
        if not HEADER.size <= directory < filename.stat().st_size:
            raise ValueError("Invalid program directory: " + str(filename))
        programs += 1
        variants += count
        expected.discard(relative.lower())
    if expected:
        raise ValueError("Missing compiled Vulkan programs: " + ", ".join(sorted(expected)))
    if not programs or not (cache / "lookupdata.bin").is_file():
        raise ValueError("The Vulkan shader host did not produce a usable cache: " + str(cache))
    return programs, variants


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--shader-list", type=Path, required=True, action="append",
                        help="Recorded Vulkan shaderlist.txt. May be repeated.")
    parser.add_argument("--work", type=Path, required=True, help="New directory for the private shader cook.")
    parser.add_argument("--host", type=Path, default=Path(ENGINE) / "bin/win_x64/ShaderCacheGen.exe")
    parser.add_argument("--game-shaders", type=Path, help="Optional game-specific CryFX source directory.")
    args = parser.parse_args()
    try:
        requests = read_requests(args.shader_list)
        work = args.work.resolve()
        work.mkdir(parents=True, exist_ok=False)
        result = run_shader_cache_gen(str(args.host.resolve()), requests, "vulkan", str(work),
                                      str(args.game_shaders.resolve()) if args.game_shaders else None)
        log = work / "ShaderCacheGen.stdout.log"
        log.write_bytes(result.stdout)
        if result.returncode:
            raise ValueError("ShaderCacheGen exited with {}. See {}".format(result.returncode, log))
        cache = work / "user" / "shaders" / "cache" / "vulkan"
        programs, variants = check_programs(cache, requests)
        print("Vulkan precache: {} requested, {} program files, {} saved variants".format(
            len(requests), programs, variants))
        print("Cache directory: " + str(cache))
        print("Compiler log: " + str(log))
        return 0
    except (OSError, ValueError) as error:
        print(str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())

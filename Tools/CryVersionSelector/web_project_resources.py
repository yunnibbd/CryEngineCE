"""Build the resource set of an opt-in, cooked Web project."""

from collections import deque
from fnmatch import fnmatchcase
import json
from pathlib import PurePosixPath
import posixpath
import re
import struct
from xml.etree import ElementTree as ET
from zipfile import ZipFile

from release_project import read_cry_pak_entry


# Only these families are optional. Unclassified renderer resources and shared passes stay available.
# Patterns apply to the base texture; the selection also covers its streamed mips and alpha plane.
EFFECTS = {
    "rain": (("engineassets/textures/rain/*",), ("deferredrain",), ("r_Rain",)),
    "snow": (("engineassets/textures/frozen/*", "engineassets/textures/snowflakes.dds"),
             ("deferredsnow",), ("r_Snow",)),
    "screenFrost": (("engineassets/textures/screenfrost*.dds", "engineassets/textures/frost_refl2.dds"), (), ()),
    "breakableGlass": (("engineassets/textures/glass_decalatlas_*.dds",), (), ("g_glassSystemEnable",)),
    "characters": ((), ("humanskin", "hair", "eye"), ()),
    "vegetation": ((), ("vegetation",), ()),
    "gpuParticles": ((), ("gpuparticles", "gpuphysicsparticlefluid"), ()),
}
ASSET_PATH = re.compile(r"(?:%engine%/)?((?:engineassets|gameui|fonts)/[^\x00\r\n\"'<>|;]+?\.(?:dds|tif|mtl|cgf|cfx|xml|uiwidget|uistyle|uicanvas|ttf))\b", re.I)
RELATIVE_PATH = re.compile(r"""(?:^|[\x00"'])([^\x00\r\n"'<>:|;]+\.(?:dds|tif|mtl|uiwidget|uistyle|uicanvas))(?=[\x00"']|$)""", re.I)
DESKTOP_SHADER_DIRS = ("shaders/cache/d3d11/", "shaders/cache/d3d12/", "shaders/cache/vulkan/")
TEXT_ASSETS = (".uicanvas", ".uiwidget", ".uistyle")


def base_asset(name):
    name = name.strip().replace("\\", "/").lower()
    if name.startswith("%engine%/"):
        name = name[len("%engine%/"):]
    return re.sub(r"\.tif$|\.dds\.(?:\d+a?|a)$", ".dds", name)


def string_list(value, name):
    if not isinstance(value, list) or any(not isinstance(s, str) or not s.strip() for s in value):
        raise ValueError(f"projectResources.{name} must be an array of non-empty strings")
    return value


def xml_strings(data):
    # The RC keeps XML attribute values, tags and text as UTF-8 in the CryXmlB string table.
    if data.startswith(b"CryXmlB\0"):
        if len(data) < 44:
            raise ValueError("Truncated CryXmlB header")
        start, size = struct.unpack_from("<II", data, 36)
        if start < 44 or start + size > len(data):
            raise ValueError("Invalid CryXmlB string table")
        return data[start:start + size].decode("utf-8")
    if data.startswith((b"\xff\xfe", b"\xfe\xff")):
        return data.decode("utf-16")
    return data.decode("utf-8-sig", errors="replace")


def filter_preload(data, omitted):
    """Remove omitted textures from the *cooked* renderer preload list, preserving entry flags."""
    if data.startswith(b"CryXmlB\0"):
        xml_strings(data)  # Validate the string table before accessing the node offsets.
        _, nodes, count, _, _, children, child_count, pool, pool_size = struct.unpack_from("<9I", data, 8)
        # XMLBinary::Node in the RC has 32-bit indices and four bytes of trailing padding.
        if not count or nodes + 28 * count > children or children + 4 * child_count > len(data):
            raise ValueError("Invalid CryXmlB texture preload nodes")
        n = struct.unpack_from("<H", data, nodes + 10)[0]
        first = struct.unpack_from("<I", data, nodes + 20)[0]
        if first + n > child_count:
            raise ValueError("Invalid CryXmlB texture preload children")
        output = bytearray(data)
        kept = 0
        for i in range(n):
            child = struct.unpack_from("<I", data, children + 4 * (first + i))[0]
            if child >= count:
                raise ValueError("Invalid CryXmlB texture preload index")
            offset = struct.unpack_from("<I", data, nodes + 28 * child + 4)[0]
            end = data.find(b"\0", pool + offset, pool + pool_size)
            if end < 0:
                raise ValueError("Invalid CryXmlB texture path")
            if base_asset(data[pool + offset:end].decode("utf-8")) not in omitted:
                struct.pack_into("<I", output, children + 4 * (first + kept), child)
                kept += 1
        struct.pack_into("<H", output, nodes + 10, kept)
        return bytes(output)
    root = ET.fromstring(data)
    for entry in list(root.findall("entry")):
        if base_asset(entry.text or "") in omitted:
            root.remove(entry)
    return ET.tostring(root, encoding="utf-8")


def limit_dds_mips(data, max_size):
    """Keep the smaller mip levels of a complete, block-compressed DX10 DDS."""
    if len(data) < 148 or data[:8] != b"DDS |\0\0\0" or data[84:88] != b"DX10":
        return data
    height, width, pitch, depth, mips = struct.unpack_from("<5I", data, 12)
    flags = struct.unpack_from("<I", data, 36)[0]
    dxgi, dimension, misc, layers, _ = struct.unpack_from("<5I", data, 128)
    faces = 6 if misc & 4 else 1
    if (not width or not height or not 1 <= mips <= 32 or max(width, height) <= max_size
            or dimension != 3 or depth > 1 or pitch or layers not in (1, faces)
            or flags & (0x80000 | 0x200000)):  # Cry DDS tiling or split mip data.
        return data
    if dxgi in (70, 71, 72, 79, 80, 81):  # BC1 and BC4.
        block_size = 8
    elif dxgi in (*range(73, 79), *range(82, 85), *range(94, 100)):
        block_size = 16
    else:
        return data
    sizes = []
    skip = 0
    for mip in range(mips):
        level_width, level_height = max(1, width >> mip), max(1, height >> mip)
        sizes.append(((level_width + 3) // 4) * ((level_height + 3) // 4) * block_size)
        if max(level_width, level_height) > max_size:
            skip += 1
    face_size = sum(sizes)
    end = 148 + faces * face_size
    if not 0 < skip < mips or end > len(data):
        return data
    extension = data[end:]
    if extension not in (b"", b"CExtCEnd"):
        return data  # An attached alpha image or other metadata may depend on the original dimensions.
    header = bytearray(data[:148])
    struct.pack_into("<II", header, 12, max(1, height >> skip), max(1, width >> skip))
    struct.pack_into("<I", header, 28, mips - skip)
    # Keep the new base and all remaining mips in the DDS. CryF's byte at 116 is bNumPersistentMips.
    if header[124:128] == b"FYRC":
        header[116] = mips - skip
    offset = sum(sizes[:skip])
    faces_data = [data[148 + face * face_size + offset:148 + (face + 1) * face_size] for face in range(faces)]
    return bytes(header) + b"".join(faces_data) + extension


class ProjectResources:
    def __init__(self, options, recorded):
        if not isinstance(options, dict) or "enabledEffects" not in options:
            raise ValueError("Project resource profiles require projectResources.enabledEffects in the Web layout")
        enabled = set(string_list(options["enabledEffects"], "enabledEffects"))
        if enabled - EFFECTS.keys():
            raise ValueError("Unknown Web effects: " + ", ".join(sorted(enabled - EFFECTS.keys())))
        self.patterns = []
        self.unused_shaders = set()
        self.cvars = {}
        for effect, (textures, shaders, cvars) in EFFECTS.items():
            if effect in enabled:
                continue
            self.patterns.extend(textures)
            self.unused_shaders.update(shaders)
            self.cvars.update(dict.fromkeys(cvars, "0"))
        omit = [base_asset(p) for p in string_list(options.get("omitEngineTextures", []), "omitEngineTextures")]
        if any(not p.startswith("engineassets/") for p in omit):
            raise ValueError("projectResources.omitEngineTextures must select paths under EngineAssets")
        self.patterns.extend(omit)
        limits = options.get("engineTextureMaxDimension", {})
        if not isinstance(limits, dict) or any(
                not base_asset(name).startswith("engineassets/") or not base_asset(name).endswith(".dds") or
                type(size) is not int or size < 4 for name, size in limits.items()):
            raise ValueError("projectResources.engineTextureMaxDimension must map EngineAssets DDS paths to sizes of at least 4")
        self.texture_limits = {base_asset(name): size for name, size in limits.items()}
        self.keep = [base_asset(p) for p in string_list(options.get("keepEngineAssets", []), "keepEngineAssets")]
        self.references = {base_asset(name) for name in recorded}
        self.unused_shaders.difference_update(PurePosixPath(s).stem for s in self.references if s.endswith(".cfx"))
        text = options.get("fontCharacters", "")
        if not isinstance(text, str):
            raise ValueError("projectResources.fontCharacters must be a string")
        self.characters = set(text)

    def inspect(self, name, data, localized=False):
        text = xml_strings(data)
        normalized = text.replace("\\", "/")
        references = {base_asset(m[1]) for m in ASSET_PATH.finditer(normalized)}
        if name.endswith((".mtl",) + TEXT_ASSETS):
            parent = posixpath.dirname(name)
            for value in RELATIVE_PATH.findall(normalized):
                if not value.startswith(("%", "/")):
                    references.add(base_asset(posixpath.normpath(posixpath.join(parent, value))))
        self.references.update(references)
        if name.endswith(".mtl"):
            # RC XML stores attribute values as separate NUL-terminated strings.
            if data.startswith(b"CryXmlB\0"):
                values = text.split("\0")
            else:
                values = re.findall(r"""\bshader\s*=\s*["']([^"']+)""", text, re.I)
            self.unused_shaders.difference_update(s.casefold() for s in values)
        if name.endswith("shaderslist.txt"):
            self.unused_shaders.difference_update(m[1].lower() for m in re.finditer(r"(?:^|>)([\w$]+)@", text, re.M))
        if name.endswith(TEXT_ASSETS) or localized or "localization/" in name:
            if not data.startswith(b"CryXmlB\0") and name.endswith(TEXT_ASSETS + (".xml",)):
                tree = ET.fromstring(data)
                text = "".join(value for node in tree.iter() for value in (*node.attrib.values(), node.text or ""))
            elif name.endswith(".json"):
                text = json.dumps(json.loads(text), ensure_ascii=False)
            self.characters.update(c for c in text if ord(c) >= 128)
        return references

    def inspect_project(self, paths):
        for name, path in paths.items():
            if name.lower().startswith("engine/") or not path:
                continue
            if not name.lower().endswith(".pak"):
                if self.is_description(name.lower()):
                    self.inspect(name.lower(), path.read_bytes())
                continue
            with ZipFile(path) as pak:
                localized = "localization/" in name.lower()
                for entry in pak.infolist():
                    member = entry.filename.lower().replace("\\", "/")
                    if self.is_description(member) or (localized and member.endswith((".txt", ".csv", ".json"))):
                        with read_cry_pak_entry(pak, entry) as stream:
                            self.inspect(member, stream.read(), localized)

    @staticmethod
    def is_description(name):
        return name.endswith(TEXT_ASSETS + (".xml", ".mtl", ".cryasset", ".lua", ".cfg", ".env", ".lyr",
                                             "resourcelist.txt", "shaderslist.txt")) or (
            "localization/" in name and name.endswith((".txt", ".csv", ".json")))

    def omitted_textures(self, pak):
        entries = {e.filename.replace("\\", "/").lower(): e for e in pak.infolist() if not e.is_dir()}
        for pattern in self.keep:
            matches = {name for name in entries if fnmatchcase(name, pattern)}
            if not matches:
                raise ValueError(f"engine.pak has no resource matching {pattern}")
            self.references.update(base_asset(n) for n in matches)
        # Follow referenced engine materials and widgets as well as direct level references.
        queue = deque(self.references.intersection(entries))
        visited = set()
        while queue:
            name = queue.popleft()
            if name in visited or not self.is_description(name) or name == "engineassets/defaulttextures.xml":
                continue
            visited.add(name)
            with read_cry_pak_entry(pak, entries[name]) as stream:
                dependencies = self.inspect(name, stream.read())
            queue.extend(dependencies.intersection(entries) - visited)
        textures = {base_asset(name) for name in entries if base_asset(name).endswith(".dds")}
        return {name for name in textures - self.references if any(fnmatchcase(name, p) for p in self.patterns)}

    def limit_texture_mips(self, pak, omitted):
        entries = {e.filename.replace("\\", "/").lower(): e for e in pak.infolist() if not e.is_dir()}
        with_alpha = {base_asset(name) for name in entries if re.search(r"\.dds\.(?:\d+)?a$", name)}
        replacements = {}
        for name, size in self.texture_limits.items():
            if name not in entries or name in omitted or name in with_alpha:
                continue
            with read_cry_pak_entry(pak, entries[name]) as stream:
                original = stream.read()
            resized = limit_dds_mips(original, size)
            if resized is not original:
                replacements[name] = resized
        return replacements


def subset_chinese_font(source, destination, characters):
    try:
        from fontTools import subset
        from fontTools.ttLib import TTFont
    except ImportError as error:
        raise ValueError("The project-text Web font requires fontTools in the packaging Python (python -m pip install fonttools).") from error
    required = {ord(c) for c in characters if 0x3400 <= ord(c) <= 0x9fff or 0x20000 <= ord(c) <= 0x3134f}
    if not required:
        raise ValueError("No Chinese text in project UI or localization. Set projectResources.fontCharacters or select the full Chinese font.")
    with TTFont(source, recalcTimestamp=False) as font:
        missing = required - font.getBestCmap().keys()
        if missing:
            raise ValueError("Cooked Chinese font has no glyph for " + ", ".join(f"U+{u:04X}" for u in sorted(missing)))
        options = subset.Options()
        options.name_IDs = ["*"]  # Keep the source font's attribution and licence.
        subsetter = subset.Subsetter(options=options)
        subsetter.populate(unicodes=set(map(ord, characters)).union(range(32, 127), range(0x3000, 0x3040),
                                                                    range(0xff01, 0xff60), {0xfffd}))
        subsetter.subset(font)
        font.save(destination)

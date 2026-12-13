#!/usr/bin/env python3
"""Validate DeCoF's optional GoldSrc texture override pack (standard library only)."""
import argparse
import os
import struct
import sys
from collections import defaultdict

SUPPORTED = {
    ".bmp", ".cut", ".dds", ".gif", ".ico", ".cur", ".jpg", ".jpe",
    ".jpeg", ".lbm", ".lif", ".lmp", ".mdl", ".mng", ".pcd", ".pcx",
    ".pic", ".pix", ".png", ".pbm", ".pgm", ".ppm", ".pnm", ".psd",
    ".pxr", ".sgi", ".bw", ".rgb", ".rgba", ".tga", ".tif", ".tiff",
    ".wal", ".xpm",
}
TIERS = ("highest", "high", "medium", "low")
MAX_FILE_BYTES = 64 * 1024 * 1024
MAX_DIMENSION = 8192


def dimensions(path, ext):
    """Read dimensions from common formats without decoding image pixels."""
    with open(path, "rb") as f:
        head = f.read(32)
        if ext == ".png" and head[:8] == b"\x89PNG\r\n\x1a\n":
            return struct.unpack(">II", head[16:24])
        if ext == ".gif" and head[:3] == b"GIF":
            return struct.unpack("<HH", head[6:10])
        if ext == ".bmp" and head[:2] == b"BM":
            size = struct.unpack("<I", head[14:18])[0]
            if size == 12:
                return struct.unpack("<HH", head[18:22])
            if size >= 40:
                w, h = struct.unpack("<ii", head[18:26])
                return abs(w), abs(h)
        if ext == ".dds" and head[:4] == b"DDS ":
            h, w = struct.unpack("<II", head[12:20])
            return w, h
        if ext == ".tga" and len(head) >= 18:
            # TGA has no fixed magic. Validate the header fields before
            # trusting the dimensions, otherwise arbitrary files can look valid.
            image_type = head[2]
            color_map_type = head[1]
            w, h = struct.unpack("<HH", head[12:16])
            pixel_depth = head[16]
            valid_type = image_type in (1, 2, 3, 9, 10, 11)
            valid_depth = pixel_depth in (8, 15, 16, 24, 32)
            if (color_map_type in (0, 1) and valid_type and valid_depth
                    and w and h and (image_type not in (1, 9) or color_map_type == 1)
                    and (image_type not in (2, 3, 10, 11) or color_map_type == 0)):
                return w, h
        if ext in (".jpg", ".jpe", ".jpeg") and head[:2] == b"\xff\xd8":
            f.seek(2)
            while True:
                byte = f.read(1)
                if not byte:
                    break
                if byte != b"\xff":
                    continue
                while byte == b"\xff":
                    byte = f.read(1)
                marker = byte[0] if byte else 0
                if marker in (0xD8, 0xD9) or 0xD0 <= marker <= 0xD7:
                    continue
                raw = f.read(2)
                if len(raw) != 2:
                    break
                length = struct.unpack(">H", raw)[0]
                if length < 2:
                    break
                if marker in (0xC0, 0xC1, 0xC2, 0xC3, 0xC5, 0xC6, 0xC7,
                              0xC9, 0xCA, 0xCB, 0xCD, 0xCE, 0xCF):
                    data = f.read(5)
                    if len(data) == 5:
                        h, w = struct.unpack(">HH", data[1:5])
                        return w, h
                    break
                f.seek(length - 2, os.SEEK_CUR)
    return None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("textures", help="path to the game's textures directory")
    parser.add_argument("--max-dimension", type=int, default=MAX_DIMENSION,
                        help="warn when either image dimension exceeds this value")
    parser.add_argument("--max-file-mb", type=int, default=64,
                        help="maximum accepted file size in MiB")
    args = parser.parse_args()

    root = os.path.abspath(args.textures)
    if not os.path.isdir(root):
        parser.error("textures directory does not exist: " + root)

    errors, warnings, checked = [], [], 0
    tier_files = defaultdict(dict)
    for current, dirs, files in os.walk(root):
        dirs.sort()
        files.sort()
        rel_dir = os.path.relpath(current, root)
        parts = rel_dir.replace("\\", "/").split("/")
        tier = parts[-1].lower() if parts else ""
        if tier in TIERS:
            map_name = "/".join(parts[:-1])
            tier_files[map_name][tier] = {}

        for filename in files:
            full = os.path.join(current, filename)
            ext = os.path.splitext(filename)[1].lower()
            rel = os.path.relpath(full, root).replace("\\", "/")
            if ext not in SUPPORTED:
                warnings.append("%s: extension is not in the game's DevIL list" % rel)
                continue
            checked += 1
            size = os.path.getsize(full)
            if size == 0:
                errors.append("%s: empty file" % rel)
                continue
            if size > args.max_file_mb * 1024 * 1024:
                errors.append("%s: file exceeds %d MiB" % (rel, args.max_file_mb))
            try:
                dims = dimensions(full, ext)
            except (OSError, struct.error) as exc:
                errors.append("%s: unreadable or truncated image header (%s)" % (rel, exc))
                continue
            if dims:
                width, height = dims
                if not width or not height:
                    errors.append("%s: invalid zero-sized image" % rel)
                elif width > args.max_dimension or height > args.max_dimension:
                    warnings.append("%s: %dx%d exceeds the %d px recommendation" %
                                    (rel, width, height, args.max_dimension))
                if width and height and (width & (width - 1) or height & (height - 1)):
                    warnings.append("%s: %dx%d is non-power-of-two; test on target GPUs" %
                                    (rel, width, height))
            else:
                warnings.append("%s: dimensions not inspected (format/header unsupported)" % rel)

            if tier in TIERS:
                key = filename.lower()
                tier_files["/".join(parts[:-1])][tier][key] = dims

    for map_name, tiers in sorted(tier_files.items()):
        names = set().union(*(set(files) for files in tiers.values()))
        for name in sorted(names):
            previous = None
            previous_tier = None
            for tier_name in TIERS:
                dims = tiers.get(tier_name, {}).get(name)
                if not dims:
                    continue
                pixels = dims[0] * dims[1]
                if previous is not None and pixels > previous:
                    warnings.append("%s/%s: %s tier (%dx%d) is larger than %s tier; consider reducing it" %
                                    (map_name, name, tier_name, dims[0], dims[1], previous_tier))
                previous = pixels
                previous_tier = tier_name

    print("Texture pack: %s" % root)
    print("Supported image files checked: %d" % checked)
    for message in errors:
        print("ERROR: " + message)
    for message in warnings:
        print("WARN:  " + message)
    print("Result: %d error(s), %d warning(s)" % (len(errors), len(warnings)))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())

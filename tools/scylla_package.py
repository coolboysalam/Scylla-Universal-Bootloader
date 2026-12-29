"""Prepare Scylla SD update packages. No direct device writes."""
import argparse
import pathlib
import struct
import zlib
import hashlib
import json

BASE = 0x08020000
MAX_IMAGE = 786400

def manifest(data):
    if not 10 <= len(data) <= MAX_IMAGE:
        raise ValueError("Invalid application size")
    sp, pc = struct.unpack_from("<II", data)
    if sp & 7 or not (0x20000000 < sp <= 0x20020000 or 0x24000000 < sp <= 0x24050000):
        raise ValueError("Invalid initial stack pointer")
    if not pc & 1 or not BASE + 8 <= (pc & ~1) < BASE + len(data):
        raise ValueError("Application is not linked for 0x08020000")
    body = struct.pack("<7I", 0x53435931, 1, BASE, len(data), zlib.crc32(data), 0x434f4d54, 0)
    return body + struct.pack("<I", zlib.crc32(body))

def package(source, destination):
    source, destination = pathlib.Path(source), pathlib.Path(destination)
    with source.open("rb") as f:
        data = f.read(MAX_IMAGE + 1)
    record = manifest(data)
    # New directory only: do not overwrite an existing update package.
    destination.mkdir(parents=False, exist_ok=False)
    (destination / "FIRMWARE.BIN").write_bytes(data)
    (destination / "FIRMWARE.MAN").write_bytes(record)
    return {"size": len(data), "base": hex(BASE), "crc32": f"{zlib.crc32(data):08X}", "sha256": hashlib.sha256(data).hexdigest()}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("firmware", type=pathlib.Path)
    parser.add_argument("output_directory", type=pathlib.Path)
    args = parser.parse_args()
    try:
        print(json.dumps(package(args.firmware, args.output_directory), indent=2))
    except (OSError, ValueError) as exc:
        parser.exit(1, f"ERROR: {exc}\n")

if __name__ == "__main__":
    main()

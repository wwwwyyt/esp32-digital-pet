#!/usr/bin/env python3
import hashlib
import json
import sys
from pathlib import Path


def main() -> int:
    if len(sys.argv) not in (5, 6):
        print("usage: make_manifest.py <tag> <repo> <firmware.bin> <manifest.json> [firmware-url]")
        return 2

    tag = sys.argv[1]
    repo = sys.argv[2]
    firmware = Path(sys.argv[3])
    output = Path(sys.argv[4])
    url = sys.argv[5] if len(sys.argv) == 6 else None

    version = tag[1:] if tag.startswith("v") else tag
    data = firmware.read_bytes()
    if url is None:
        url = f"https://github.com/{repo}/releases/download/{tag}/firmware.bin"
    manifest = {
        "version": version,
        "url": url,
        "size": len(data),
        "sha256": hashlib.sha256(data).hexdigest(),
    }
    output.write_bytes((json.dumps(manifest, ensure_ascii=False, indent=2) + "\n").encode("utf-8"))
    print(json.dumps(manifest, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

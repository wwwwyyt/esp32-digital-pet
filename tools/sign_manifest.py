#!/usr/bin/env python3
import base64
import subprocess
import sys
from pathlib import Path


def main() -> int:
    if len(sys.argv) != 4:
        print("usage: sign_manifest.py <manifest.json> <private-key.pem> <manifest.sig>")
        return 2

    manifest = Path(sys.argv[1])
    private_key = Path(sys.argv[2])
    output = Path(sys.argv[3])

    if not manifest.is_file():
        print(f"manifest not found: {manifest}")
        return 1
    if not private_key.is_file():
        print(f"private key not found: {private_key}")
        return 1

    result = subprocess.run(
        ["openssl", "dgst", "-sha256", "-sign", str(private_key), str(manifest)],
        check=True,
        capture_output=True,
    )
    output.write_bytes(base64.b64encode(result.stdout) + b"\n")
    print(f"signature written: {output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

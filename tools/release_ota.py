#!/usr/bin/env python3
'''
构建、生成清单并签名
结果物默认位于 ota 目录下，用于上传至 gitcode 仓库的 tag 为 ota 的发行版

使用案例：

1. 一键构建、生成清单并签名
python tools/release_ota.py --version 0.1.7

2. 指定私钥路径
python tools/release_ota.py --version 0.1.7 --key "D:\path\ota-signing-key.pem"

3. 修改输出目录
python tools/release_ota.py --version 0.1.7 --out build\ota-next

4. 修改清单中的 url
python tools/release_ota.py --version 0.1.7 --url "https://gitcode.com/wwwwyyt/esp32-digital-pet/releases/download/ota/firmware.bin"

为了保持发布过程可控，脚本不会自动：

- 修改 CHANGELOG.md
- 提交或推送 Git
- 上传 GitCode Release 资产

所以完整发布流程仍是：

1. 修改 CHANGELOG.md

2. python tools/release_ota.py --version <x.y.z>

3. git commit / git push origin main / git push gitcode main

4. 把 ota/firmware.bin、ota/manifest.json、ota/manifest.sig 上传到 GitCode 的 ota Release
'''
import base64
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_URL = "https://gitcode.com/wwwwyyt/esp32-digital-pet/releases/download/ota/firmware.bin"
DEFAULT_KEY = Path.home() / ".config" / "esp32-digital-pet" / "ota-signing-key.pem"


def run(command: list[str], cwd: Path = ROOT, env: dict[str, str] | None = None) -> None:
    subprocess.run(command, cwd=cwd, env=env, check=True)


def find_pio() -> str:
    configured = os.environ.get("PIO")
    if configured:
        return configured
    found = shutil.which("pio")
    if found:
        return found
    candidates = [
        Path.home() / ".platformio" / "penv" / "Scripts" / "pio.exe",
        Path.home() / ".platformio" / "penv" / "bin" / "pio",
    ]
    for candidate in candidates:
        if candidate.is_file():
            return str(candidate)
    raise FileNotFoundError("PlatformIO not found; set PIO to the pio executable")


def verify_signature(manifest: Path, signature: Path, key: Path, public_key: Path | None) -> None:
    with tempfile.TemporaryDirectory() as tmp:
        tmp_dir = Path(tmp)
        if public_key is None:
            candidate = key.with_name(key.stem + ".pub.pem")
            if candidate.is_file():
                public_key = candidate
            else:
                public_key = tmp_dir / "ota-signing-key.pub.pem"
                run(["openssl", "pkey", "-in", str(key), "-pubout", "-out", str(public_key)])

        signature_der = tmp_dir / "manifest.sig.der"
        signature_der.write_bytes(base64.b64decode(signature.read_bytes()))
        run([
            "openssl", "dgst", "-sha256", "-verify", str(public_key),
            "-signature", str(signature_der), str(manifest),
        ])


def main() -> int:
    import argparse

    parser = argparse.ArgumentParser(description="Build, manifest, sign, and verify an OTA release")
    parser.add_argument("--version", help="Release version; updates version.txt when provided")
    parser.add_argument("--key", type=Path, default=DEFAULT_KEY, help="ECDSA P-256 private key")
    parser.add_argument("--public-key", type=Path, help="Optional public key used to verify the signature")
    parser.add_argument("--url", default=DEFAULT_URL, help="Firmware URL written to the manifest")
    parser.add_argument("--out", type=Path, default=Path("ota"), help="Output directory relative to the repository")
    args = parser.parse_args()

    version = args.version
    if version is None:
        version = (ROOT / "version.txt").read_text(encoding="utf-8").strip()
    if version.startswith("v"):
        version = version[1:]

    key = args.key.expanduser()
    if not key.is_file():
        print(f"private key not found: {key}")
        return 1

    if args.version is not None:
        (ROOT / "version.txt").write_text(version + "\n", encoding="utf-8", newline="\n")

    build_env = os.environ.copy()
    build_env["PET_FW_VERSION"] = version
    print(f"Building firmware version {version}...")
    run([find_pio(), "run", "-e", "esp32c3"], env=build_env)

    firmware = ROOT / ".pio" / "build" / "esp32c3" / "firmware.bin"
    if not firmware.is_file():
        print(f"firmware not found: {firmware}")
        return 1

    out_dir = args.out if args.out.is_absolute() else ROOT / args.out
    out_dir.mkdir(parents=True, exist_ok=True)
    output_firmware = out_dir / "firmware.bin"
    manifest = out_dir / "manifest.json"
    signature = out_dir / "manifest.sig"
    shutil.copy2(firmware, output_firmware)

    print("Generating manifest...")
    run([
        sys.executable, str(ROOT / "tools" / "make_manifest.py"),
        version, "wwwwyyt/esp32-digital-pet",
        str(output_firmware), str(manifest), args.url,
    ])

    print("Signing manifest...")
    run([
        sys.executable, str(ROOT / "tools" / "sign_manifest.py"),
        str(manifest), str(key), str(signature),
    ])

    print("Verifying signature...")
    public_key = args.public_key.expanduser() if args.public_key else None
    verify_signature(manifest, signature, key, public_key)

    firmware_sha = hashlib.sha256(output_firmware.read_bytes()).hexdigest()
    print(f"Version: {version}")
    print(f"Firmware: {output_firmware} ({output_firmware.stat().st_size} bytes)")
    print(f"SHA-256: {firmware_sha}")
    print(f"Manifest: {manifest}")
    print(f"Signature: {signature}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

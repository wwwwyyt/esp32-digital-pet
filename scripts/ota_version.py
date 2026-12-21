Import("env")

import os
import subprocess
from pathlib import Path

version = os.environ.get("PET_FW_VERSION", "").strip()

if not version:
    try:
        tag = subprocess.check_output(
            ["git", "describe", "--tags", "--exact-match"],
            stderr=subprocess.DEVNULL,
        ).decode().strip()
        if tag.startswith("v"):
            version = tag[1:]
    except Exception:
        version = ""

if not version:
    version_path = Path("version.txt")
    if version_path.exists():
        version = version_path.read_text(encoding="utf-8").strip()

if not version:
    version = "0.1.0"

env.Append(CPPDEFINES=[("PET_FW_VERSION", '\\"%s\\"' % version)])
print("Firmware version: %s" % version)

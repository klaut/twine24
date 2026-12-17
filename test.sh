#!/bin/sh
set -eu
cd "$(dirname "$0")"
python3 build.py
sh tests/twine24.sh
python3 tools/make_reader.py
cp build/twine24.pack build/v16/twine24.pack
python3 - <<'CHECK'
from pathlib import Path
import hashlib
for line in Path("tests/trio-v16.sha256").read_text().splitlines():
    digest, name = line.split("  ")
    for base in (Path("."), Path("build/v16")):
        if digest != hashlib.sha256((base / name).read_bytes()).hexdigest():
            raise SystemExit(f"Unexpected release build for {base / name}")
print("Rebuilt v16 pack and reader match the release files.")
CHECK
node tests/catalog.mjs

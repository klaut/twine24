#!/bin/sh
set -eu
cd "$(dirname "$0")"
python3 build.py
sh tests/twine24.sh
python3 tools/make_reader.py
# Keep the private test build separate from the public beta at the repo root.
cp build/twine24.pack build/v13/twine24.pack
python3 - <<'CHECK'
from pathlib import Path
import hashlib
base = Path("build/v13")
for line in Path("tests/snare-v13.sha256").read_text().splitlines():
    digest, name = line.split("  ")
    if digest != hashlib.sha256((base / name).read_bytes()).hexdigest():
        raise SystemExit(f"Unexpected test build for {name}")
print("Snare test pack and reader match their reference checksums.")
CHECK

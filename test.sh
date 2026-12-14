#!/bin/sh
set -eu
cd "$(dirname "$0")"
python3 build.py
sh tests/twine24.sh
python3 tools/make_reader.py
# Check both published files against a clean rebuild and the tested v14 hashes.
cmp build/twine24.pack twine24.pack
cmp build/v14/Twine24-Report.html Twine24-Report.html
cp build/twine24.pack build/v14/twine24.pack
python3 - <<'CHECK'
from pathlib import Path
import hashlib
base = Path("build/v14")
for line in Path("tests/snare-v14.sha256").read_text().splitlines():
    digest, name = line.split("  ")
    if digest != hashlib.sha256((base / name).read_bytes()).hexdigest():
        raise SystemExit(f"Unexpected test build for {name}")
print("Published v14 pack and reader match the tested files.")
CHECK

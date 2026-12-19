#!/bin/sh
set -eu
cd "$(dirname "$0")"
python3 build.py
sh tests/twine24.sh
python3 tools/make_reader.py
cp build/twine24.pack build/v18/twine24.pack
python3 - <<'CHECK'
from pathlib import Path
import hashlib
import os

# The reader embeds Open Field's transport. The installer gained fault
# categories after 0.54 shipped. Pin both variants to their exact inputs.
door = Path(os.environ.get("OPEN_FIELD", "vendor/open-field")) / "builder/door.mjs"
legacy = hashlib.sha256(door.read_bytes()).hexdigest() == (
    "0d6eba22481068416fc96aa48cde7818dec5303f6df51f2e5f3291aa59a0cf25"
)
for line in Path("tests/trio-v18.sha256").read_text().splitlines():
    digest, name = line.split("  ")
    for base in (Path("."), Path("build/v18")):
        expected = digest
        if legacy and name == "Twine24-Report.html" and base == Path("build/v18"):
            expected = "13404835f491ff80620552613512adf2ef30398bdf2fb6a89bfb334c70acf581"
        if expected != hashlib.sha256((base / name).read_bytes()).hexdigest():
            raise SystemExit(f"Unexpected release build for {base / name}")
print("Twine24 v18 and its reader match the expected hashes for this SDK.")
CHECK
node tests/catalog.mjs

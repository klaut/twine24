#!/bin/sh
set -eu
clang++ -std=c++17 -O1 -Isrc -g -fsanitize=address,undefined -fno-sanitize-recover=all tests/twine24.cpp -o build/twine24-test
build/twine24-test
python3 - <<'PY'
import build
host=build.OUT/'host'
host.mkdir(exist_ok=True)
build.recipe('twine24',host)
src=(host/'twine24.cpp').read_text()
(host/'card.inc').write_text(src.split('\n',1)[1])
PY
python3 tests/presets.py
clang++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all tests/field.cpp -o build/field-test
build/field-test
# The upstream rasterizer uses signed shifts, as defined in C++20.
clang++ -std=c++20 -O1 -Isrc -I"${OPEN_FIELD:-vendor/open-field}/module" -g \
 -fsanitize=address,undefined -fno-sanitize-recover=all tests/preview.cpp -o build/preview
build/preview --screens

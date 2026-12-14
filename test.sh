#!/bin/sh
set -eu
cd "$(dirname "$0")"
python3 build.py
cmp build/twine24.pack twine24.pack
sh tests/twine24.sh
python3 tools/make_reader.py
cmp build/v12/Twine24-Report.html Twine24-Report.html

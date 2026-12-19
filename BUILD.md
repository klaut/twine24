# Build Twine24 v18

Run `./test.sh` to rebuild the pack and report reader in `build/v18/` and check both against the files at the root. The v18 reader also accepts v10 through v17 reports.

For the three-slot check, keep a copy of v17’s generated assembly. Run `python3 tests/trio.py --three /path/to/bfin-elf-run /path/to/v17/build/twine24.s`. It renders 3, 6, 9 and 18 overlapping voices in slots 6, 8 and 1, then compares every sample against isolated v17 voice code. The simulator has no Field mixer or stock effects.

Replace `--three` with `--fm` to run the three FM banks together. The test plays every patch, changes Bright and Speed while notes are held and compares the stereo output with the reference build.

Leave out `--three` for the all-model and Virtual Analog checks. This exercises six voices, moving Timbre, width and AUX changes, and high notes. It compares the stereo samples before the Field’s mixer and measures engine time on the simulator. Models 01–19 and 21–24 must match the v17 audio. Model 20 has a separate reference because this build corrects the string decay. The separate FM test in `tests/field.cpp` changes banks after key-up and checks for the next genuine strike.

The current build is listed in [SHA256SUMS](SHA256SUMS). Run `shasum -a 256 -c SHA256SUMS` from the repository root to check the files. The root file stays in place during tests. Generated files go under `build/`.

## Building from source

For the published v17 release, [download the pack](https://github.com/klaut/twine24/releases/download/v17/twine24.pack) and follow the [install steps](README.md#install-and-play). Open Field takes care of its own base pack.

Use Git, Python 3.10 or newer, Clang++ with C++20, Node 22 or newer and the Open Field Blackfin toolchain. These instructions use Open Field 0.54 and the published base 82. The other supported SDK versions are listed in `build.py`. No OP-1 firmware, device files or hardware connection are required.

```sh
mkdir -p vendor
git clone https://github.com/LaP0573/open-field.git vendor/open-field
git -C vendor/open-field checkout --detach 9328c93ce66992c788d198e51949fb460acd4a22
git clone https://github.com/etcetc000/open-xy.git vendor/open-field/open-xy
git -C vendor/open-field/open-xy checkout --detach f10f6bdc397b2766bb02ee68041687fcc478bdd1
python3 vendor/open-field/open-xy/sdk.py toolchain fetch
git clone --no-checkout --filter=blob:none https://github.com/pichenettes/eurorack.git vendor/eurorack
git -C vendor/eurorack sparse-checkout set braids plaits rings
git -C vendor/eurorack checkout --detach f4cfa7697095a28d292bff758beb51deb49b5a86
git -C vendor/eurorack submodule update --init stmlib
./test.sh
node tests/catalog.mjs
```

`python3 build.py` builds only the synth. It generates tables, parameter metadata, the model bank and engine recipe in a temporary build folder. It checks the released base file against the selected SDK’s manifest, checks required exports and registration, and rejects stock patch entries. The test script checks the local files and the rebuild against the v18 checksums. It leaves a copy of the recipe and 24 sound files in `build/host/` for inspection.

The pack uses level 10, 17,984 bytes of working memory per voice and a listening stage at the master output. That stage marks the block boundary for timing. It does not read or change the signal. The 40,000-cycle declaration is the SDK maximum. Individual synthesis calls can exceed it. See [Open Field timing rules](https://github.com/LaP0573/open-field/blob/4c3f408cb63a356295971354ff3aa857a8bae1c3/docs/level-9.md#the-cost-you-declare).

For the optional Blackfin simulator comparison, see [Snare measurements](tests/SNARE.md). Use a full Git clone so the script can read the v13 reference source.

## Player guides

After the core tests, install FFmpeg with MP3 encoding and use Python 3.12 with [the guide requirements](tools/guide-requirements.txt). The following commands use uv.

```sh
uv run --python 3.12 --with-requirements tools/guide-requirements.txt python tools/guide_data.py
uv run --python 3.12 --with-requirements tools/guide-requirements.txt python tools/print_guide.py
python3 tools/make_player.py
python3 tools/catalog_manual.py
node tests/catalog.mjs
```

Edit [the control descriptions and audio examples](docs/models.txt) and run the commands above to update the guides. The installer uses the short [manual](manual.md). Open Field displays up to four columns, so the Plaits LED shares a column with the Twine24 model. The script also updates the README table and the [control reference](docs/sounds.md). Both guides and the PDF use the T1 labels from the pack. The screen generator uses Twine24 and Open Field's public paint routines, with simulated timing values in the status examples. The audition driver generates the paired clips on a desktop from the real voice code. It uses a short fade and the same gain for all clips.

To run the two browser tests, install Playwright Core and set CHROME to the absolute path of a Chromium-family executable. Run `node tests/player.mjs` and `node tests/reader.mjs`. The tests require no physical MIDI device.

## Catalog validation

The [Open Field listing](https://github.com/LaP0573/open-field/blob/main/catalog/packs/twine24.json) follows `main`. Its version number, 16, is the minimum accepted version. Run `node tests/catalog.mjs` to check the pack, release notes and all 24 model names with the installer’s own parsers. The [local copy of the listing](docs/twine24.json) shows the minimum version used to check updates.

## A note for anyone rebuilding Open Field

You can build Twine24 without rebuilding Open Field. The build script checks the published `base.pack` from the Open Field checkout and uses it to verify that the functions Twine24 calls are available. The base stays in that checkout.

On this Mac, rebuilding the base from the 0.54 release commit produced a file 52 bytes larger than the published one. The cause is unknown. We used the published file from the installer for every pack check. Twine24 v18 rebuilt byte for byte with both the release SDK and the installer revision above.

The report reader includes Open Field’s USB log code. The installer added a more specific transfer error after 0.54 shipped. The test checks the reader against the expected hash for the version of that code in your checkout.


## Visual screens

After the tests, use a Python environment with the packages in `tools/guide-requirements.txt`. The sound guide also uses ffmpeg.

```sh
python3 tools/guide_data.py
python3 tools/print_guide.py
python3 tools/make_player.py
python3 tools/catalog_manual.py
```

The web player renders T1 with the same code as the pack. To refresh the display module with Zig, run `sh tools/site_panel.sh`. This only affects the website. The audio examples and their knob movements stay in `docs/site`.

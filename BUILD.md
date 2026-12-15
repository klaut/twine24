# Build Twine24 v15

Run `./test.sh` to rebuild the pack and report reader in `build/v15/` and check both against the files at the root. The v15 reader also accepts v10 through v14 reports.

To compare Virtual Analog against a freshly built copy of v14, run `python3 tests/trio.py /path/to/bfin-elf-run /path/to/v14/build/twine24.s`. This exercises six voices, moving Timbre, width and AUX changes, and high notes. It compares the stereo samples before the Field’s mixer and measures engine time on the simulator. The separate FM test in `tests/field.cpp` changes banks after key-up and checks for the next genuine strike.

The repository root holds the installable 464,348-byte pack. Its SHA-256 is `a0fe5675c0f3869e50141962d1a267428006c8e503bd072ac9cd0198ef83bffd`. The root file stays in place during tests. Generated files go under `build/`.

## Building from source

If you just want to play, [download the pack](https://github.com/klaut/twine24/releases/download/v15-beta/twine24.pack) and follow the [install steps](README.md#install-and-play). Open Field takes care of its own base pack.

Use Git, Python 3.10 or newer, Clang++ with C++17, Node 22 or newer and the Open Field Blackfin toolchain. I tested these steps on an Apple silicon Mac. The commands below select the versions used for the beta. No OP-1 firmware, device files or hardware connection are required.

```sh
mkdir -p vendor
git clone https://github.com/LaP0573/open-field.git vendor/open-field
git -C vendor/open-field checkout --detach 4c3f408cb63a356295971354ff3aa857a8bae1c3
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

`python3 build.py` builds only the synth. It generates tables, parameter metadata, the model bank and engine recipe in a temporary build folder. It invokes the upstream card builder, verifies the released base 76 file against its manifest, checks required exports and registration, and rejects stock patch entries. The test script checks the published files and the rebuild against the v15 checksums. It leaves a copy of the recipe and 24 sound files in `build/host/` for inspection.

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

The [Open Field listing](https://github.com/LaP0573/open-field/blob/main/catalog/packs/twine24.json) follows `main`. Its version number, 14, is the minimum accepted version. Run `node tests/catalog.mjs` to check the pack, release notes and all 24 model names with the installer’s own parsers. The [local copy of the listing](docs/twine24.json) mirrors the upstream entry.

## A note for anyone rebuilding Open Field

You can build Twine24 without rebuilding Open Field. The build script checks the published `base.pack` from the Open Field checkout and uses it to verify that the functions Twine24 calls are available. The base stays in that checkout.

When I separately rebuilt Open Field on an Apple silicon Mac, my copy of base 76 was 24 bytes larger than the release (596,445 versus 596,421 bytes). Three upstream tests caught that difference. The recorded inputs and the other 17 build outputs matched. I haven’t found the cause. The Twine24 build produced the exact file in the release.

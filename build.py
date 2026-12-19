"""Build Twine24 from pinned sources with the Open Field SDK."""

import hashlib
import json
import math
import os
import re
import subprocess as sp
import sys
import tempfile
from pathlib import Path

import plaits_data

ROOT = Path(__file__).resolve().parent
OF = Path(os.environ.get("OPEN_FIELD", ROOT / "vendor/open-field")).resolve()
MI = ROOT / "vendor/eurorack"
OUT = ROOT / "build"
SDK_RELEASES = {
    "4c3f408cb63a356295971354ff3aa857a8bae1c3": (76, "0.50"),
    "a5d46203dd5187777137c0f19181d7e1fa56fecb": (77, "0.51"),
    "789ebd1231be9c07b0d95767aa5393101bf393ae": (79, "0.52"),
    "8d344622a32afdff0f9839d565d50fd87c120534": (81, "0.53"),
    # The updated installer and pack tools use the same released base.
    "fe8798b72abfe8eb54187adfa84e8b64581f657d": (81, "0.53"),
    # 0.54 release and the installer with Twine24 in Synths and Dice in Beta.
    "597f77f4b7b68a01ebd33bc182ddbd01a482eba3": (82, "0.54"),
    "9328c93ce66992c788d198e51949fb460acd4a22": (82, "0.54"),
}
MI_REV = "f4cfa7697095a28d292bff758beb51deb49b5a86"
ST_REV = "e3bd7c9cc00e4364166f9905c0509b6ffd0535ec"
XY_REV = "f10f6bdc397b2766bb02ee68041687fcc478bdd1"
# Label, maximum and starting value. Minimum is zero except for the 1-based model selector.
PACKS = {
    "twine24": (
        "engine",
        "MACRO OSC",
        [
            ("model", 24, 9),
            ("harmonics", 100, 50),
            ("timbre", 100, 50),
            ("morph", 100, 50),
            ("aux", 100, 0),
            ("width", 100, 0),
            ("tune", 48, 24),  # -24 to +24 semitones, 24 is unison
            ("level", 100, 95),
        ],
    ),
}


def verify(repo, expected):
    if (
        sp.check_output(["git", "rev-parse", "HEAD"], cwd=repo, text=True).strip()
        != expected
    ):
        raise RuntimeError(f"{repo}: expected {expected}")
    sp.run(["git", "diff", "--quiet", "HEAD", "--"], cwd=repo, check=True)


def tables():
    def extract(module, label):
        text = (MI / module / "resources.cc").read_text()
        data = re.search(r"\b" + label + r"\[\] = \{([^}]+)\}", text)[1]
        return [float(x) for x in data.split(",") if x.strip()]

    def table(name, values):
        numbers = [str(round(x)) for x in values]
        return (
            "static const int "
            + name
            + "[] = {\n"
            + "".join(
                "  " + ",".join(numbers[i : i + 12]) + ",\n"
                for i in range(0, len(numbers), 12)
            )
            + "};\n"
        )

    result = "// Derived from the pinned MI tables. See NOTICES.md.\n"
    for label in ("wav_sine", "ws_tri_fold", "ws_sine_fold"):
        data = extract("braids", label)
        assert len(data) >= 257
        result += table(label, data)
    result += table("sine", [x * 32767 for x in extract("plaits", "lut_sine")[:513]])
    ratios = extract("plaits", "lut_fm_frequency_quantizer")[:129]
    result += table("ratio", [2 ** (v / 12) * 4096 for v in ratios])
    # Modulator note minus two octaves, as in FMEngine::Render.
    result += table(
        "tame",
        [
            max(0, min(1, 1 - (69 + 12 * math.log2(max(1, i) * 32 / 440) - 96) * 0.025))
            ** 2
            * 32767
            for i in range(1380)
        ],
    )
    result += table(
        "atten_sin",
        [
            max(
                0,
                min(
                    32767,
                    32767 - 6 * 128 * (69 + 12 * math.log2(max(1, i) * 32 / 440) - 92),
                ),
            )
            for i in range(1380)
        ],
    )
    result += table(
        "atten_tri",
        [
            max(
                0,
                min(
                    32767,
                    32767 - 7 * 128 * (69 + 12 * math.log2(max(1, i) * 32 / 440) - 80),
                ),
            )
            for i in range(1380)
        ],
    )
    stiffness = extract("rings", "lut_stiffness")
    decades = extract("rings", "lut_4_decades")
    result += table("stretch", [stiffness[round(i * 2.56)] * 4096 for i in range(101)])
    result += table("quality", [500 * decades[round(i * 2.56)] for i in range(101)])
    result += table(
        "decays", [32767 * math.exp(-math.pi / (i * 64 + 64)) for i in range(4096)]
    )
    result += table("probability", [(i / 50) ** 2 * 16777216 for i in range(51)])
    result += table("speed", [1024 * 2 ** ((i - 24) / 12) for i in range(49)])
    result += table(
        "window", [32767 * (i / 256) ** 2 * (3 - 2 * i / 256) for i in range(257)]
    )
    (OUT / "tables.h").write_text(result)


def model_presets(folder, params):
    # Plaits keeps one set of physical knob positions across model changes.
    # Start each model at noon on all three macros, with a shared Field
    # envelope and T2 Volume. Only the model and browser name differ.
    sounds = []
    for model, (_, title, *_) in enumerate(plaits_data.rows, 1):
        label = f"{model:02d} {title.lower()}"
        # Encode values inside the intended return bins of the base's
        # integer knob mapping (ceil of the Q16 scale, then truncate).
        raw = []
        for param in params:
            span = param["high"] - param["low"]
            target = model if param["name"] == "model" else param["start"]
            value = target - param["low"]
            unit = (span * 65536 + 32766) // 32767
            word = (value * 32767 + span - 1) // span
            assert (word * unit >> 16) == value
            raw.append(word)
        sound = {
            "op1f_engine": "twine24",
            "name": label,
            "type": "dsynth",
            "synth_version": 3,
            "octave": 0,
            "knobs": raw,
            "adsr": [64, 7162, 32767, 10240, 4000, 4800, 4000, 24576],
            "fx_active": False,
            "fx_type": "delay",
            "fx_params": [10000, 12000, 8000, 16000, 0, 0, 0, 0],
            "lfo_active": False,
            "lfo_type": "value",
            "lfo_params": [9280, 32606, 1296, 9200, 0, 0, 0, 0],
        }
        filename = f"model{model:02d}.json"
        (folder / filename).write_text(json.dumps(sound, separators=(",", ":")))
        sounds.append({"name": label, "file": filename})
    return sounds


def recipe(name, folder):
    kind, title, knobs = PACKS[name]
    ask = {"kind": kind, "name": name, "shown": "visible"}
    if kind == "engine":
        ask.update(
            render="render",
            stereo=True,
            voice_bytes=17984,
            voice_align=32,
            reset=None,
            sounds=[],
            cycles=40000,
        )
    if kind != "sequencer":
        ask["params"] = [
            {"name": k, "low": 0, "high": m, "start": v} for k, m, v in knobs
        ]
    if name == "twine24":
        ask["params"][0]["low"] = 1
        ask["sounds"] = model_presets(folder, ask["params"])
    card = {
        "level": 10,
        "frame": "draw",
        "pick": None,
        "pictures": False,
        "input": "turn_hint" if name == "twine24" else ("knob" if kind != "engine" else None),
        "asks": [ask],
    }
    if name == "twine24":
        card["asks"].append(
            {
                "kind": "stage",
                "name": "twine_meter",
                "point": "master_out",
                "cycles": 4000,
                "listens": True,
                "memory": None,
                "process": "meter_end",
            }
        )
    card["asks"].append({
        "kind": "options", "name": name, "changed": None,
        "options": [{"name": "Display", "choices": ["Classic", "Visual"], "first": 0}],
    })
    src = folder / (name + ".cpp")
    asm = folder / (name + "_card.s")
    specs = "".join(f'{{"{k}", {m}, {v}}},' for k, m, v in knobs)
    src.write_text(f'''#include "build_r6e_card.h"
#include "../../src/{name}.h"
#define CARD op1f_card_{name}
#define DSP {name}
#define TITLE "{name.upper()}    /    {title}"
#define KIND_{kind.upper()}
#define MULTI {int(name == "twine24")}
static const struct Knob {{const char* label; int top, start;}} knobs[] = {{{specs}}};
#include "../../src/field.h"
''')
    data = {
        "name": name,
        "version": 18,
        "interface": 1,
        "build": "build_mi_" + name,
        "sources": [str(src), str(asm)],
        "sum": True,
        "card": card,
    }
    path = folder / (name + ".json")
    path.write_text(json.dumps(data, indent=2))
    return path, asm


def build():
    sdk = sp.check_output(["git", "rev-parse", "HEAD"], cwd=OF, text=True).strip()
    if sdk not in SDK_RELEASES:
        raise RuntimeError("Select a pinned Open Field SDK from SDK_RELEASES")
    for repo, rev in [
        (OF, sdk),
        (OF / "open-xy", XY_REV),
        (MI, MI_REV),
        (MI / "stmlib", ST_REV),
    ]:
        verify(repo, rev)
    sys.path.insert(0, str(OF / "tools"))
    import pack_build

    base = (OF / "builder/base.pack").read_bytes()
    manifest = json.loads((OF / "builder/base-pack.json").read_text())
    if (
        (manifest["version"], manifest["release"]) != SDK_RELEASES[sdk]
        or len(base) != manifest["bytes"]
        or hashlib.sha256(base).hexdigest() != manifest["sha256"]
    ):
        raise RuntimeError("The base must match the pinned SDK release")
    header = pack_build.parse(base)[0]
    exports = dict(header["lists"]["exports"])
    OUT.mkdir(exist_ok=True)
    tables()
    plaits_data.build(MI, OUT)

    def pack(*args):
        return sp.check_output(
            [sys.executable, "-I", "tools/pack_build.py", *args], cwd=OF, text=True
        )

    with tempfile.TemporaryDirectory(dir=OUT) as td:
        folder = Path(td)
        recipes = []
        for name in PACKS:
            path, asm = recipe(name, folder)
            pack("card", "--recipe", path, "--out", asm)
            recipes.extend(["--recipe", path])
        log = pack(
            "build3",
            *recipes,
            "--profile",
            "profiles/op1f-1.7.3.json",
            "--build-dir",
            folder,
            "--out-dir",
            folder,
        )
        for line in log.splitlines():
            if line.startswith("wrote "):
                print(line.split("/")[-1])
        for name in PACKS:
            file = folder / (name + ".pack")
            meta = pack_build.parse(file.read_bytes())[0]
            if (
                meta["name"] != name
                or meta["entries"]
                or meta["os_id"] != header["os_id"]
            ):
                raise RuntimeError(
                    f"Unexpected pack identity or patch request in {name}"
                )
            missing = [
                key
                for key, needed in meta["lists"]["imports"]
                if needed and key not in exports
            ]
            if missing:
                raise RuntimeError(f"Missing base exports for {name}: {missing}")
            options = pack_build.ask_tables(file.read_bytes())[-1]
            if (options[0] != 10 or options[4] is not None or
                    options[3][4]["options"] != [("Display", 1, 2, 0, 0, ["Classic", "Visual"])]):
                raise RuntimeError("Expected a pack Display option starting in Classic")
            info = pack("check", "--pack", file)
            count = 3
            if f"{count} ask(s): {PACKS[name][0]} '{name}'" not in info:
                raise RuntimeError(f"Unexpected pack registration for {name}")
            if name == "twine24" and ("listens" not in info or "op1f_log" not in info):
                raise RuntimeError("Missing diagnostic listener or logger")
            if name == "twine24" and "24 sound(s)" not in info:
                raise RuntimeError("Missing model presets")
            (OUT / (name + ".txt")).write_text(info)
            (folder / (name + ".cpp.s")).replace(OUT / (name + ".s"))
            file.replace(OUT / file.name)
    checks = "".join(
        hashlib.sha256((OUT / (k + ".pack")).read_bytes()).hexdigest()
        + "  "
        + k
        + ".pack\n"
        for k in PACKS
    )
    (OUT / "SHA256SUMS").write_text(checks)


if __name__ == "__main__":
    build()

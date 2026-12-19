"""Read the linked engine's own sound table and feed its decoded knobs to field.cpp."""

import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import build
import plaits_data

sys.path.insert(0, str(build.OF / "tools"))
import pack_build

data = (build.OUT / "twine24.pack").read_bytes()
assert pack_build.card_in(data)["version"] == 18
engine, meter, display = pack_build.ask_tables(data)
assert display[0] == 10 and display[3][4]["options"] == [("Display", 1, 2, 0, 0, ["Classic", "Visual"])]
assert engine[4] is None and meter[4] is None
kind, name, _, _, extra = engine[3]
assert kind == 8 and name == "twine24"
params = extra["params"]
assert [p[0] for p in params] == [
    "model",
    "harmonics",
    "timbre",
    "morph",
    "aux",
    "width",
    "tune",
    "level",
]
assert [p[3] for p in params] == [9, 50, 50, 50, 0, 0, 24, 95]
assert len(extra["sounds"]) == len(plaits_data.rows) == 24


def decode(word, param):
    # Open Field 0.50 ratio() and value_of() with the 0..32767 dsynth rows.
    assert type(word) is int and 0 <= word <= 32767
    _, low, high, _ = param
    whole, rem = divmod(high - low, 32767)
    fraction = -(-(rem << 16) // 32767)
    return min(high, low + word * whole + (word * fraction >> 16))


rows = []
for number, (label, text) in enumerate(extra["sounds"], 1):
    assert label == f"{number:02d} {plaits_data.rows[number - 1][1].lower()}"
    assert re.fullmatch(r"[a-z0-9 _-]{1,23}", label) and len(text.encode()) <= 2048
    patch = json.loads(text)
    assert patch.pop("name") == label and patch["op1f_engine"] == name
    assert patch["synth_version"] == 3 and patch["type"] == "dsynth"
    assert patch["octave"] == 0 and not patch["fx_active"] and not patch["lfo_active"]
    assert patch["adsr"] == [64, 7162, 32767, 10240, 4000, 4800, 4000, 24576]
    words = patch["knobs"]
    assert len(words) == 8
    values = list(map(decode, words, params))
    assert values == [number, 50, 50, 50, 0, 0, 24, 95], (label, values)
    del words[0]
    if number == 1:
        first = patch
    assert patch == first
    rows.append("    {" + ", ".join(map(str, values)) + "},")
(build.OUT / "host" / "presets.inc").write_text(
    "static const int presets[][8] = {\n" + "\n".join(rows) + "\n};\n"
)
print(
    "All 24 linked presets select the intended model with neutral controls and octave 0"
)

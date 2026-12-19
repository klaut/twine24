import base64
import json
import subprocess

from guide_data import OUT, ROOT, models


def encode(p):
    return (
        "data:"
        + ("image/png" if p.suffix == ".png" else "audio/mpeg")
        + ";base64,"
        + base64.b64encode(p.read_bytes()).decode()
    )


def payload(x):
    return json.dumps(x, separators=(",", ":")).replace("<", r"\u003c")


for d in models:
    n = d["n"]
    for label, key in [("t1", "normal"), ("shift", "shift"), ("demo", "try")]:
        d[label] = encode(OUT / f"{n}-{key}.png")
    for label, key in [("preset", "normal"), ("variation", "try")]:
        d[label] = encode(OUT / f"{n}-{key}.mp3")
# Use the same selection and damping readouts as the T1 screen.
for d in models:
    raw = d["target"][:]
    if int(d["n"]) in (20, 21):
        raw[2] = 100 - raw[2]
    data = " ".join(map(str, [0, int(d["n"]), *raw, 0, 0, 24, 95])) + "\n"
    readings = subprocess.check_output([OUT / "preview", "--readings"], input=data, text=True)
    d["target"] = [int(x) for x in readings.split()]
    assert len(d["target"]) == 3
examples = [
    [encode(OUT / f"19-{key}.png"), label]
    for key, label in [
        ("normal", "v18 · No reading yet. Tap a note."),
        ("pending", "v18 ... · The latest reading is waiting to be saved."),
        ("logged", "v18 LOG · Give the Field a few seconds to save your reading."),
    ]
]
page = (
    (ROOT / "tools/player.html")
    .read_text()
    .replace("MARK_DATA", encode(ROOT / "pictures/twine24.png"))
    .replace("DATA_HERE", payload(models))
    .replace("STATES_HERE", payload(examples))
)
(ROOT / "Twine24-Sounds.html").write_text(page)

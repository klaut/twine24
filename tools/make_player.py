import base64
import json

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
examples = [
    [encode(OUT / f"19-{key}.png"), label]
    for key, label in [
        ("normal", "v14 · No reading yet. Tap a note."),
        ("pending", "v14 ... · The latest reading is waiting to be saved."),
        ("logged", "v14 LOG · Give the Field a few seconds to save your reading."),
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

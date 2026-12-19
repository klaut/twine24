"""Build the screenshots and audio examples from Twine24's actual voice and page."""

import array
import math
import re
import subprocess as sp
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from build import OF
from plaits_data import rows

OUT = ROOT / "build" / "guide"
OUT.mkdir(parents=True, exist_ok=True)
entries = [
    l.split("|")
    for l in (ROOT / "docs/models.txt").read_text().splitlines()
    if l and not l.startswith("#")
]
assert len(rows) == len(entries) == 24
presets = [
    list(map(int, re.findall(r"\d+", l)))
    for l in (ROOT / "build/host/presets.inc").read_text().splitlines()[1:25]
]
models = []
for i, (
    (_, name, *labels),
    (n, _original, sound, a, b, c, aux, note, target, listen),
) in enumerate(zip(rows, entries), 1):
    assert int(n) == i and presets[i - 1] == [i, 50, 50, 50, 0, 0, 24, 95]
    models.append(
        {
            "n": n,
            "name": name,
            "labels": labels,
            "knobs": [a, b, c],
            "aux": aux,
            "note": note,
            "target": list(map(int, target.split())),
            "listen": listen,
            "sound": sound,
        }
    )
states = ["normal", "shift", "pending", "logged", "over", "room"]


def plaits_map():
    """Pair the Plaits panel LEDs with the models in firmware order."""
    colours = ("Yellow", "Green", "Red")
    return [(f"{colours[i // 8]} {i % 8 + 1}", row[1]) for i, row in enumerate(entries)]


def make():
    from PIL import Image

    for file in ["preview", "audition"]:
        sp.run(
            [
                "clang++",
                "-O2",
                "-std=c++20",
                "-Isrc",
                "-I" + str(OF / "module"),
                "tests/" + file + ".cpp",
                "-o",
                OUT / file,
            ],
            cwd=ROOT,
            check=True,
        )
    lines = []
    clips = []
    shots = []
    for d, params in zip(models, presets):
        i = int(d["n"])
        # The guide lists T1 values. Audio and screen renders take raw Morph.
        target = d["target"][:]
        if i in (20, 21):
            target[2] = 100 - target[2]
        note = 12 * (int(d["note"][1]) + 1)
        for mode in [0, 1, 6, 2, 3, 4, 5] if i == 19 else [0, 1, 6]:
            v = params[:]
            if mode == 6:
                v[1:4] = target
            lines.append(" ".join(map(str, [0 if mode == 6 else mode] + v)))
            shots.append(d["n"] + "-" + (states[mode] if mode != 6 else "try"))
        for vals in [params[1:4], target]:
            clips.append(" ".join(map(str, [i] + vals + [note])))
    raw = sp.check_output([OUT / "preview"], input=("\n".join(lines) + "\n").encode())
    size = 480 * 224 * 3
    assert len(raw) == size * len(lines)
    for j, shot in enumerate(shots):
        Image.frombytes("RGB", (480, 224), raw[j * size : (j + 1) * size]).save(
            OUT / (shot + ".png"), optimize=True
        )
    raw = sp.check_output([OUT / "audition"], input=("\n".join(clips) + "\n").encode())
    size = 1512 * 64 * 2
    assert len(raw) == size * 48
    for j in range(48):
        part = raw[j * size : (j + 1) * size]
        samples = array.array("h", part)
        rms = math.sqrt(sum(x * x for x in samples) / len(samples)) / 32768.0
        assert 0.0004 < rms < 0.67 and max(map(abs, samples)) < 25000
        if j % 2:
            assert part != raw[(j - 1) * size : j * size]
        dest = OUT / f"{1 + j // 2:02}-{'try' if j % 2 else 'normal'}.mp3"
        sp.run(
            [
                "ffmpeg",
                "-loglevel",
                "error",
                "-y",
                "-f",
                "s16le",
                "-ar",
                "44100",
                "-ac",
                "1",
                "-i",
                "pipe:0",
                "-map_metadata",
                "-1",
                "-b:a",
                "160k",
                str(dest),
            ],
            check=True,
            input=part,
        )
    print("Rendered", len(lines), "screens and", len(clips), "clips")


if __name__ == "__main__":
    make()

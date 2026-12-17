"""Compare 24 models and measure six 09 voices against the v15 assembly. No Field mixer or stock synths."""

from pathlib import Path
import sys
import subprocess as sp
import hashlib
import struct

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root))
import build

sys.path.insert(0, str(build.OF / "tools"))
import module_build as cc

out = root / "build/trio"
out.mkdir(exist_ok=True)
sim, baseline = map(Path, sys.argv[1:])


def run(path, name, driver):
    asm = out / "measure.s"
    sp.check_call(
        [
            cc.tool("bfin-elf-g++"),
            *cc.CXX_FLAGS,
            "-I" + str(build.OF / "module"),
            "-S",
            root / "tests" / driver,
            "-o",
            asm,
        ]
    )
    objects = []
    for f in (asm, root / "tests/snare_start.s", path):
        obj = out / (f.stem + ".o")
        sp.check_call([cc.tool("bfin-elf-as"), cc.CPU, "-o", obj, str(f)])
        objects.append(obj)
    unused = "op1f_card_twine24 op1f_log op1f_stage op1f_param_heard op1f_page_stand_in op1f_paint_box op1f_paint_line op1f_paint_text".split()
    exe = out / "trio.elf"
    sp.check_call(
        [
            cc.tool("bfin-elf-ld"),
            "-e",
            "__start",
            "-Ttext=0x10000",
            "-o",
            exe,
            *objects,
            *["--defsym=" + sym + "=0" for sym in unused],
        ]
    )
    data = sp.check_output([sim, exe])
    if driver == "all_models.cpp":
        assert len(data) == 1523712 * 8 + 1920
        return data[:-1920]
    assert len(data) == 96 * 4 * 6 * 1024 + 1920
    for i, label in enumerate(("preset", "Timbre", "stereo", "upper")):
        peak, tails, total, one, count = struct.unpack_from(
            "<5I", data, len(data) - 1920 + i * 24
        )
        print(
            f"{name} {label}: peak {peak} tails peak {tails} tails mean {total // count} single peak {one}",
            flush=True,
        )
    return data[:-1920]


for driver, expected in [
    ("trio.cpp", "c33ff716d0ac060a5ee9e075c4d99b3d93ae6c3f6a895d1bf118b73241ec6e5e"),
    (
        "all_models.cpp",
        "14f5f99dc09259736b5cc194fc38e52487410b820ba9da0c71bdfa7eb91c2673",
    ),
]:
    a = run(baseline, "v15", driver)
    assert hashlib.sha256(a).hexdigest() == expected, "unexpected v15 audio"
    b = run(root / "build/twine24.s", "candidate", driver)
    assert a == b, driver
    print(
        f"{driver}: {len(b) // 8:,} stereo frames match v15. SHA-256 {expected}",
        flush=True,
    )

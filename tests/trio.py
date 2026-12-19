"""Compare 24 models and measure six 09 voices against the reference assembly. No Field mixer or stock synths."""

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
fm = "--fm" in sys.argv
if fm:
    sys.argv.remove("--fm")
three = "--three" in sys.argv
if three:
    sys.argv.remove("--three")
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
    unused = "op1f_card_twine24 op1f_extra_engine_twice op1f_log op1f_stage op1f_param_heard op1f_page_stand_in op1f_page_hold op1f_option op1f_paint_box op1f_paint_line op1f_paint_block op1f_paint_text".split()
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
    if driver == "fm_slots.cpp":
        assert len(data) == 96 * 48 * 1024 + 1920
        rows = [struct.unpack_from("<3I", data, len(data)-1920+i*12) for i in range(96)]
        print(name, "96 FM patches mean", sum(r[0] for r in rows)//(96*48),
              "peak", max(r[1] for r in rows), "E.PIANO 1 mean", rows[32][0]//48,
              "peak", rows[32][1], flush=True)
        return data[:-1920]
    if driver == "three_slots.cpp":
        assert len(data) == 3 * (3+6+9+18) * 64 * 1024 + 1920
        for i in range(12):
            total, peak, single, high, over = struct.unpack_from("<5I", data, len(data)-1920+i*24)
            group = ("01+04+21", "19+23+21", "09+09+09")[i//4]
            n = (3,6,9,18)[i%4]
            print(f"{name} {group} voices {n} mean {total//64} peak {peak} single {single} >500k {high} >90% {over}", flush=True)
        return data[:-1920]
    if driver == "all_models.cpp":
        assert len(data) == 1523712 * 8 + 1920
        for i in range(24):
            mono, peak, count, stereo, high, n = struct.unpack_from(
                "<6I", data, len(data) - 1920 + i * 24
            )
            print(
                f"{name} {i+1:02} mono mean {mono // count} peak {peak} "
                f"stereo mean {stereo // n} peak {high}", flush=True,
            )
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


if fm:
    a = run(baseline, "reference", "fm_slots.cpp")
    b = run(root / "build/twine24.s", "candidate", "fm_slots.cpp")
    assert a == b
    print(f"Three FM slots match, {len(b)//8:,} stereo frames. SHA-256 {hashlib.sha256(b).hexdigest()}")
    sys.exit(0)

if three:
    a = run(baseline, "reference DSP", "three_slots.cpp")
    b = run(root / "build/twine24.s", "candidate", "three_slots.cpp")
    assert a == b
    print(f"Three independent slots match, {len(b)//8:,} stereo frames. SHA-256 {hashlib.sha256(b).hexdigest()}")
    sys.exit(0)

for driver, expected in [
    ("trio.cpp", "c33ff716d0ac060a5ee9e075c4d99b3d93ae6c3f6a895d1bf118b73241ec6e5e"),
    (
        "all_models.cpp",
        "14f5f99dc09259736b5cc194fc38e52487410b820ba9da0c71bdfa7eb91c2673",
    ),
]:
    a = run(baseline, "baseline", driver)
    assert hashlib.sha256(a).hexdigest() == expected, "unexpected reference audio"
    b = run(root / "build/twine24.s", "candidate", driver)
    if driver == "all_models.cpp":
        # The v17 reference uses the previous string DC blocker. Every
        # sample outside model 20 must still match that reference.
        start = (18 * 64 + 288) * 6 * 1024
        end = start + 64 * 6 * 1024
        assert a[:start] == b[:start] and a[end:] == b[end:]
        digest = hashlib.sha256(b[start:end]).hexdigest()
        assert digest == "50e1c71830d6a9579eb2ee4f3a00945c84c36c996682ce5cb71e6205115cbcac"
        print(f"23 models match v17. Model 20 matches corrected string audio. SHA-256 {digest}")
        continue
    assert a == b, driver
    print(
        f"{driver}: {len(b) // 8:,} stereo frames match reference. SHA-256 {expected}",
        flush=True,
    )

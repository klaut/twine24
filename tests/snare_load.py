"""Compare Snare on a Blackfin simulator against v13. Run after test.sh.

Pass a path to the GNU bfin-elf simulator. The reference commit is the
v13 test build. Capture raw PCM from both simulator builds and from
the desktop implementation. No hardware data or device connection needed.
"""

from pathlib import Path
import struct
import subprocess as sp
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root))
import build

sys.path.insert(0, str(build.OF / "tools"))
import module_build as cc

reference = "f50f37570328f924bb133467b12bd0c9b12c37cd"
driver = root / "tests/snare_load.cpp"
sim = Path(sys.argv[1]).resolve()
cases = ("overlap", "chord", "low", "preset", "wide", "sweep", "rapid",
         "pairs", "repeated", "strike", "aux-wake", "width-wake")
result_size = 1920
same = (11466 + 2 * 6 * 288 - 156 + 6 * 288) * 128
frames = same + 2 * 6 * 288 * 128
work = root / "build/snare"
work.mkdir(exist_ok=True)
build.recipe("twine24", work)


def run_cpp(folder):
    exe = work / "host"
    sp.check_call(
        [
            "clang++",
            "-O2",
            "-std=c++17",
            "-DTRACE_PCM",
            "-I" + str(folder / "src"),
            driver,
            "-o",
            exe,
        ]
    )
    return sp.check_output([exe])[:-result_size]


def compile_and_run(folder, name):
    # The v13 baseline uses identical generated lookup tables.
    wrapper = work / (name + ".cpp")
    wrapper.write_text(
        (work / "twine24.cpp")
        .read_text()
        .replace("../../src/", str(folder / "src") + "/")
    )
    objects = []
    for src in (root / "tests/snare_start.s", driver, wrapper):
        asm = src
        if src.suffix == ".cpp":
            asm = work / (src.stem + ".s")
            sp.check_call(
                [
                    cc.tool("bfin-elf-g++"),
                    *cc.CXX_FLAGS,
                    "-DTRACE_PCM",
                    "-I" + str(build.OF / "module"),
                    "-S",
                    "-o",
                    asm,
                    src,
                ]
            )
        obj = work / (src.stem + ".o")
        sp.check_call([cc.tool("bfin-elf-as"), cc.CPU, "-o", obj, asm])
        objects.append(obj)
    exe = work / (name + ".elf")
    # No screen or log calls are made during timed playback.
    unused = "op1f_card_twine24 op1f_extra_engine_twice op1f_log op1f_stage op1f_param_heard op1f_page_stand_in op1f_page_hold op1f_option op1f_paint_box op1f_paint_line op1f_paint_block op1f_paint_text".split()
    sp.check_call(
        [
            cc.tool("bfin-elf-ld"),
            "-e",
            "__start",
            "-Ttext=0x10000",
            "-o",
            exe,
            *objects,
            *["--defsym=" + x + "=0" for x in unused],
        ]
    )
    data = sp.check_output([sim, exe])
    assert len(data) == frames * 8 + result_size
    pcm, measurements = data[:-result_size], data[-result_size:]
    print(name, "scenario mean peak overlap_peak eighth_highest single_voice")
    for i, case in enumerate(cases):
        row = struct.unpack_from("<8I", measurements, 32 * i)
        assert row[0] == i
        print(name, case, round(row[1] / 224), *row[2:6], flush=True)
    return pcm


old = work / "original"
(old / "build").mkdir(parents=True, exist_ok=True)


def git(*args):
    return sp.check_output(["git", *args], cwd=root)


for path in git("ls-tree", "--name-only", "-r", reference, "src").decode().splitlines():
    dest = old / path
    dest.parent.mkdir(exist_ok=True, parents=True)
    dest.write_bytes(git("show", reference + ":" + path))
for name in ["plaits_data.py"]:
    assert (root / name).read_bytes() == git("show", reference + ":" + name)
for name in ["tables.h", "plaits_tables.h"]:
    (old / "build" / name).write_bytes((root / "build" / name).read_bytes())
expected = run_cpp(old)
candidate = run_cpp(root)
assert len(expected) == len(candidate) == frames * 8
assert expected[:same * 8] == candidate[:same * 8]
assert compile_and_run(old, "v13") == expected
assert compile_and_run(root, "v14") == candidate
print(f"All {same:,} stereo frames match v13 outside the two mid-hit AUX/Width tests.")
print(f"Both Blackfin builds match their desktop references for all {frames:,} stereo frames.")

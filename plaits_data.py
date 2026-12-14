"""Build Twine24's immutable Q15/Q12 resources from the verified MI tree."""

import json
import math
import re
import subprocess as sp

MODELS = """virtual_analog_vcf|Filtered analog|Resonance|Cutoff|Shape
phase_distortion|Phase distortion|Ratio|Index|Skew
six_op|Six operator A|Patch|Bright|Speed
six_op|Six operator B|Patch|Bright|Speed
six_op|Six operator C|Patch|Bright|Speed
wave_terrain|Wave terrain|Terrain|Radius|Offset
string_machine|String machine|Chord|Tone+FX|Register
chiptune|Chiptune|Chord|Pattern|Wave
virtual_analog|Virtual analog|Detune|Pulse|Saw
waveshaping|Waveshaping|Shaper|Fold|Asymmetry
fm|Two operator FM|Ratio|Index|Feedback
grain|Granular formants|Ratio|Formant|Shape
additive|Additive|Bumps|Centroid|Slope
wavetable|Wavetable|Bank|Row|Column
chord|Chords|Chord|Inversion|Wave
speech|Speech|Voice|Register|Sound
swarm|Swarm|Spread|Density|Length
noise|Filtered noise|Mode|Clock|Resonance
particle|Particles|Spread|Density|Space / Q
string|Inharmonic string|Material|Bright|Decay
modal|Modal resonator|Structure|Bright|Decay
bass_drum|Bass drum|Hit+Drive|Tone|Decay
snare_drum|Snare drum|Snappy|Tone|Decay
hi_hat|Hi-hat|Noise|Cutoff|Decay"""
rows = [x.split("|") for x in MODELS.splitlines()]


def build(mi, out):
    dsp = mi / "plaits/dsp"

    def src(path):
        return (dsp / path).read_text()

    def body(path, key):
        return re.sub(r"//[^\n]*", "", src(path).split(key, 1)[1].split("};", 1)[0])

    registry = re.findall(r"RegisterInstance\(&([\w]+)_engine_,", src("voice.cc"))
    assert [r[0] for r in rows] == registry and len(rows) == 24
    text = ["// Generated from Plaits. See NOTICES.md.\nnamespace twine24 {"]

    def table(name, values, kind="short"):
        vals = [round(x) for x in values]
        if kind == "short":
            assert min(vals) >= -32768 and max(vals) <= 32767, name
        if name == "native_fir":
            text.append("alignas(4)")
        text.append("static const " + kind + " " + name + "[] = {")
        for i in range(0, len(vals), 16):
            text.append(",".join(map(str, vals[i : i + 16])) + ",")
        text.append("};")

    def strings(name, labels):
        text.append(
            "static const char "
            + name
            + "[]["
            + str(1 + max(map(len, labels)))
            + "] = {"
            + ",".join(map(json.dumps, labels))
            + "};"
        )

    strings("titles", [r[1] for r in rows])
    strings("macros", [v for r in rows for v in r[2:]])
    resources = src("../resources.cc")

    def lut(key):
        return [
            float(v)
            for v in resources.split(" " + key + "[] = {", 1)[1]
            .split("}", 1)[0]
            .split(",")
            if v.strip()
        ]

    def clip(v):
        return min(32767, max(-32767, v))

    def step(hz):
        return hz * 2**32 / 44100

    idx = range(101)
    table("pitch", [4096 * 2 ** (i / 12) for i in range(-48, 97)], "int")
    table("cutoff", [1024 * 2 ** (i / 10) for i in idx], "int")
    table("formant", [step(440 * 2 ** ((24 + 0.84 * i - 69) / 12)) for i in idx], "int")
    table("split", [4096 * 2 ** (-2 + 0.04 * i) for i in idx])
    table("stiff", [4096 * v for v in lut("lut_stiffness")])
    for name, amount in [("skew", 0.49), ("slope", 0.45)]:
        table(
            name,
            [
                4096 / d
                for i in idx
                for d in (0.5 + amount * i / 100, 0.5 - amount * i / 100)
            ],
            "int",
        )
    # Filter and oscillator coefficients for the 44.1 kHz inner loop.
    table("reciprocal", [32767 / (1 + i / 1024) for i in range(1025)])
    table("shift", [clip(32768 * x) for x in lut("lut_svf_shift")])
    table("bridge", [clip(32767 * max(0, (i - 26) / 74)) for i in idx])
    table(
        "ap_gain",
        [-0.618 * 32768 * max(0, i - 26) / (11.1 + max(0, i - 26)) for i in idx],
    )

    # Plaits rates and filter approximations for the four 48 kHz models.
    def warp(i, fast):
        x = i * math.pi / 2048
        g = x * (1 + x * x * (0.326 + 0.1823 * x * x if fast else 0.3736))
        return math.atan(g) / math.pi

    for fast, name in enumerate(("dirty", "fast")):
        table(name + "_warp", [warp(i, fast) * 2**30 for i in range(1025)], "int")
    table(
        "native_tan",
        [min(32767, 32768 * math.tan(math.pi * i / 2048)) for i in range(513)],
    )
    table(
        "one_pole",
        [
            32768 * (1 - 1 / (1 + math.tan(math.pi * warp(i, True))))
            for i in range(1025)
        ],
    )

    def kernel(phase):
        taps = []
        for i in range(16):
            x = i - 7 - phase / 147
            taps.append(
                (math.sin(math.pi * x * 0.91) / (math.pi * x) if x else 0.91)
                * (0.5 + 0.5 * math.cos(math.pi * x / 8))
            )
        return [16384 * v / sum(taps) for v in taps]

    table("native_fir", [c for p in range(147) for c in kernel(p)])
    # Signed central range of the diffuser quantizer. Round toward zero.
    table(
        "short_taps",
        [
            (1 if x >= 0 else -1)
            * (abs(x) & (-1 if abs(x) < 512 else -2 if abs(x) < 1536 else -8))
            for x in range(-2048, 2048)
        ],
    )
    table("particle_damp", [16384 / (0.5 + 2 ** (max(0, i - 50) * 0.2)) for i in idx])
    table("particle_ratio", [4096 * 2 ** (i / 192) for i in range(-768, 769)], "int")
    table(
        "dust_gain",
        [
            2048
            * 0.5
            / math.sqrt(
                261.625565 * 2 ** (6 * (i / 100) ** 2) / 47872.34 / math.sqrt(6)
            )
            for i in idx
        ],
    )
    table("shell_recip", [(1 << 29) // (i << 7) for i in range(256, 512)])
    # The shell drive depends only on sample number since the last
    # trigger. Both recurrences reach exactly zero within two blocks.
    pulse = edge = 0
    shell_edge, shell_overtone = [], []
    for i in range(144):
        pulse = 20480 if i < 47 else 18432 if i == 47 else (pulse * 25941) >> 15
        edge += ((pulse - edge) * 24576) >> 15
        shell_edge.append(4 * (pulse - edge) + ((pulse * 786) >> 15))
        shell_overtone.append((pulse * 3408) >> 15)
    assert not any(shell_edge[85:]) and not any(shell_overtone[85:])
    assert pulse == edge == 0
    assert sum(abs(x - y) for x, y in zip([0] + shell_overtone, shell_overtone)) <= 4260
    table("shell_edge", shell_edge, "int")
    table("shell_overtone", shell_overtone, "int")
    table("dust_freq", [4096 / math.sqrt(max(1, i) / 2048) for i in range(513)], "int")
    table("dust_q", [32768 / math.sqrt(0.5 + 2 ** (max(0, i - 50) * 0.2)) for i in idx])
    density = [
        round(2**32 * (261.625565 * 2 ** (6 * (i / 100) ** 2) / 47872.34) ** 2 / 6)
        for i in idx
    ]
    shifts = [d.bit_length() - 15 for d in density]
    table("dust_shift", shifts)
    table("dust_inverse", [2**30 / (d >> k) for d, k in zip(density, shifts)], "int")
    table(
        "shell_q",
        [2000 * 2 ** (7 * x * (1 + x * (x - 1))) for x in [i * 0.01 for i in idx]],
        "int",
    )
    snare_sine = [
        round(32768 * x / (1 + abs(x)))
        for x in [4 * min(i / 512, 1 - i / 512) - 1.3 for i in range(513)]
    ]
    table("snare_sine", snare_sine)
    # Pre-apply each oscillator's fixed gain after waveform rounding.
    table(
        "snare_mix",
        [((x * 19661) >> 15) * 2 - 3277 for x in snare_sine]
        + [x >> 1 for x in snare_sine],
    )
    table("snare_tilt", [16384 * 2 ** (i / 1200) for i in range(-1200, 701)])
    table(
        "snare_lp_q",
        [16384 / (0.5 + 2 * max(0, min(1, i * 0.011 - 0.05))) for i in idx],
        "int",
    )
    table("string_pitch", [4096 * 2 ** (i / 12) for i in range(-12, 86)], "int")
    table("hat_cut", [step(150 * 2 ** (0.06 * i)) for i in idx], "int")
    table("body_rate", [2**31 / (44100 * 0.02 * 2 ** (0.05 * i)) for i in idx], "int")
    table(
        "sweep_rate",
        [2**31 / (44100 * 0.008 * (1 + 4 * max(i * 0.02 - 1, 0) ** 2)) for i in idx],
        "int",
    )
    table("sync_ratio", [4096 * 2 ** (4 * (i / 100) ** 2) for i in idx], "int")
    table("z_ratio", [4096 * 2 ** (0.08 * i) for i in idx], "int")
    table(
        "z_phase",
        [
            (0.25 + x * 1.5 if x < 0.333 else 0.7495 - (x - 0.33) * 0.75) * 65536
            for x in [i * 0.01 for i in idx]
        ],
        "int",
    )
    quantizer = lut("lut_fm_frequency_quantizer")

    def fm_ratio(i):
        x = i * 1.28
        k = min(127, int(x))
        semitones = quantizer[k] + (x - k) * (quantizer[k + 1] - quantizer[k])
        return 4096 * 2 ** (semitones / 12)

    table("fm_ratios", [fm_ratio(i) for i in idx], "int")
    table(
        "chip_slave",
        [
            4096 * (0.51 + 0.98 * x if x < 0.5 else 1 + 16 * (x - 0.5) ** 2)
            for x in [i * 0.00995 for i in idx]
        ],
    )
    table(
        "svf_damping",
        [
            clip(
                16384 / (0.5 + 48 * (max(0, abs(i * 0.01 - 0.5) - 0.125) * 2.667) ** 4)
            )
            for i in idx
        ],
    )
    table(
        "svf_second",
        [
            clip(
                16384 / (0.5 + 1.2 * (max(0, abs(i * 0.01 - 0.5) - 0.125) * 2.667) ** 4)
            )
            for i in idx
        ],
    )
    table(
        "aa_shape",
        [
            32767 * max(0, min(1, (0.5 - i / 1024) / (0.5 - 0.5 / 16))) ** 3
            for i in range(513)
        ],
    )
    table(
        "aa_fold",
        [
            32767 * max(0, min(1, (0.5 - i / 1024) / (0.5 - 0.5 / 12))) ** 3
            for i in range(513)
        ],
    )

    # Variable saw's notch/triangle transition. Samples delimit a periodic curve.
    def varisaw(i, k):
        m = i * 0.01
        x = k / 256
        pw = max(0.005, min(0.9999, (m + 0.5 if m < 0.5 else 2 - 2 * m) * 1.1))
        tri = x / pw if x < pw else (1 - x) / (1 - pw)
        notch = x if x < pw else 1.2
        v = notch + max(0, min(1, 10 - 21 * m)) * (tri - notch)
        return clip((2 * v - 1) * 0.5 / 1.2 * 32767)

    # Above 47 the waves share one ramp. Only the notch edge moves.
    table("variable_saw", [varisaw(i, k % 256) for i in range(48) for k in range(257)])
    ramp = [round(clip((2 * k / 256 - 1) * 0.5 / 1.2 * 32767)) for k in range(256)]
    edges = []
    for i in range(48, 101):
        row = [round(varisaw(i, k)) for k in range(256)]
        edge = next((k for k in range(256) if row[k] != ramp[k]), 256)
        assert row == ramp[:edge] + [19114] * (256 - edge)
        edges.append(edge)
    table("saw_ramp", ramp)
    table("saw_edge", edges)

    table(
        "soft_clip",
        [
            32767 * x * (27 + x * x) / (27 + 9 * x * x)
            for x in [i / 1024 for i in range(3073)]
        ],
    )
    table(
        "word_rate",
        [3804 * 2 ** ((min(0, i - 40) + max(0, i - 60)) * 0.0375) for i in idx],
    )
    table("wire_decay", [2**31 * 0.0017 * 2 ** (-i / 120) for i in range(601)], "int")
    table(
        "noise_amp", [clip(32767 / math.sqrt(0.5 + 0.5 * 2 ** (0.1 * i))) for i in idx]
    )
    table(
        "cut_rate",
        [2**31 * 0.0025 * 2 ** (-0.03 * i) * 48000 / 44100 for i in idx],
        "int",
    )
    table(
        "snappy_gain",
        [32767 * math.sqrt(max(0, min(1, i * 0.011 - 0.05))) for i in idx],
    )
    table("snare_tail", [2**31 / (48000 * 0.01 * 2 ** (i * 0.05)) for i in idx], "int")
    table(
        "snare_body",
        [
            2**31 / (48000 * 0.015 * 2 ** (6 * x * (1 + x * (x - 1))))
            for x in [i * 0.01 for i in idx]
        ],
        "int",
    )
    table("kick_tone", [4096 * 4 * 2 ** (0.09 * i) for i in idx], "int")
    table("swing", [32767 * (4 * i / 1024) / (1 + 4 * i / 1024) for i in range(1025)])

    def overdrive(i):
        drive = 0.5 + i * 0.005
        pre = 0.5 * drive * (1 - drive**2) + 24 * drive**7
        v = min(3, 0.33 + drive * (2 - drive) * (pre - 0.33))
        return [pre * 1024, 4096 * (27 + 9 * v * v) / (v * (27 + v * v))]

    table("overdrive", [x for i in idx for x in overdrive(i)])
    table(
        "kick_loss",
        [
            min(30000, round(2**20 * math.tau * 48000 / 44100 / (1500 * 2 ** (i / 15))))
            for i in idx
        ],
    )
    det = []

    def smooth(t):
        return t * t * (3 - 2 * t)

    for i in idx:
        f = min(3.9999, abs(i - 50) * 0.081998)
        a = min(3, int(f))
        semi = [0, 7.01, 12.01, 19.01, 24.01]
        n = semi[a] + smooth(smooth(f - a)) * (semi[a + 1] - semi[a])
        det.append(4096 * 2 ** ((n if i >= 50 else -n) / 12))
    table("detune", det)
    table(
        "shapes",
        [
            v
            for name in ["inverse_tan", "inverse_sin", "linear", "bump", "double_bump"]
            for v in lut("lut_ws_" + name)[:257]
        ],
    )
    for key in ("lut_fold", "lut_fold_2"):
        table(key, [clip(v * 32767) for v in lut(key)[1:514]])
    data = lut("wav_integrated_waves")
    assert len(data) == 192 * 132
    waves = [
        [clip((data[j + i + 1] - data[j + i]) * 32) for i in range(128)]
        for j in range(0, len(data), 132)
    ]

    def reg(path):
        vals = list(
            map(
                float,
                re.findall(r"[0-9.]+(?=f)", body(path, "const float registrations[")),
            )
        )
        for j in range(0, len(vals), 6):

            def shape(i, k):
                x = (i * (1 << (k // 2)) % 128) / 128
                return 2 * x - 1 if k % 2 == 0 else (-1 if x < 0.5 else 1)

            waves.append(
                [
                    clip(sum(vals[j + k] * shape(i, k) for k in range(6)) * 32767)
                    for i in range(128)
                ]
            )

    reg("engine2/string_machine_engine.cc")
    reg("engine/chord_engine.cc")
    assert len(waves) == 211
    table("waves", [s for w in waves for s in w + [w[0]]])
    table(
        "chord_waves",
        [
            int(b) * 64 + 8 * int(r) + int(c)
            for b, r, c in re.findall(
                r"WAVE\((\d), (\d), (\d)\)", src("engine/chord_engine.cc")
            )
        ],
    )
    notes = re.findall(r"[0-9.]+(?=f)", body("chords/chord_bank.cc", "#else"))
    assert len(notes) == 44
    table(
        "arp_notes",
        [
            4096 * 2 ** (v / 12)
            for i in range(0, 44, 4)
            for v in sorted(
                float(n) if float(n) <= 12 else float(n) - 12 for n in notes[i : i + 4]
            )
        ],
    )
    table("chords", [4096 * 2 ** (float(n) / 12) for n in notes])

    def sin(x):
        return math.sin(math.tau * x)

    def terrain(b, i, j):
        x, y = i / 32 - 1, j / 32 - 1
        xy = x * y
        if b == 0:
            z = 2 * sin(x * 1.273)
            return (z / (1 + abs(z)) - sin(y * (x + 1.571) * 0.637)) * 0.57
        if b == 1:
            return sin(sin((x + y) * 0.637) / (0.2 + xy * xy) * 0.159)
        if b == 2:
            return sin(sin(2.387 * xy) / (0.35 + xy * xy) * 0.159)
        if b == 3:
            return sin(xy / (2 + abs(5 * (x - 0.25) * (y + 0.25))) * 6.366)
        if b == 4:
            return sin(
                0.159 / (0.17 + abs(y - 0.25))
                + 0.477 / (0.35 + abs((x + 0.5) * (y + 1.5)))
            )
        f = (7 - b) * 64 + i * 63 / 64
        k = int(f)
        a = waves[k][2 * j % 128]
        return (a + (waves[min(k + 1, 191)][2 * j % 128] - a) * (f - k)) / 32768

    table(
        "terrains",
        [
            clip(32767 * terrain(b, i, j))
            for b in range(8)
            for j in range(65)
            for i in range(65)
        ],
    )
    # Translate the six-op routing bytecode into source/dest, add and feedback flags.
    ops = []
    for token in (
        body("fm/algorithms.cc", "Algorithms<6>::opcodes_[32][6] = {")
        .replace("{", "")
        .replace("}", "")
        .split(",")
    ):
        if not token.strip():
            continue
        code = 0
        for part in map(str.strip, token.split("|")):
            assert re.fullmatch(
                r"FB(_SRC|_DST)?|NO_MOD|OUTPUT|(OUT|MOD|ADD)\([012]\)", part
            ), part
            if part in ("FB", "FB_SRC"):
                code |= 8
            if part in ("FB", "FB_DST"):
                code |= 48
            if part == "OUTPUT":
                code |= 4
            if part.startswith("ADD"):
                code |= 4 + int(part[4])
            if part.startswith("OUT("):
                code |= int(part[4])
            if part.startswith("MOD("):
                code |= int(part[4]) << 4
        ops.append(code)
    assert len(ops) == 192 and all((code & 3) < 3 for code in ops)
    for start in range(0, len(ops), 6):
        algorithm = ops[start : start + 6]
        assert sum(1 for code in algorithm if code & 8) == 1
        assert any(code & 3 == 0 for code in algorithm)
    table("routes", ops, "unsigned char")
    patches = []
    names = []
    for b in range(3):
        bank = list(map(int, lut("syx_bank_" + str(b))))
        assert len(bank) == 4096
        for start in range(0, len(bank), 128):
            p = bank[start : start + 128]
            names.append(
                "".join(chr(a) if 32 <= a < 127 else " " for a in p[118:128]).strip()
            )
            patches.extend([p[110] & 31, p[111] & 7])
    strings("patch_names", names)
    table("patches", patches, "unsigned char")
    sp.run(
        [
            "clang++",
            "-std=c++17",
            "-DTEST",
            "-I",
            mi,
            mi.parent.parent / "tools/dx.cpp",
            dsp / "fm/dx_units.cc",
            mi / "stmlib/dsp/units.cc",
            mi / "plaits/resources.cc",
            "-o",
            out / "dx",
        ],
        check=True,
    )
    text.append(sp.check_output([out / "dx"], text=True))
    table("dx_gain", [clip(8192 * 2 ** ((i - 896) / 64)) for i in range(1025)])
    table("dx_release", [256 * 2 ** (-abs(30 - i) * 0.08) for i in idx])
    table("dx_note", [step(440 * 2 ** ((i - 69.5) / 12)) for i in range(128)], "int")
    table("dx_pitch", [4096 * 2 ** (i / 1024) for i in range(1024)])
    table("dx_am", [32767 * (1 - 2 ** (6.4 * (i / 256 - 1))) for i in range(257)])
    table("dx_time", [256 * 2 ** ((50 - i) * 0.08) for i in idx])
    table(
        "lpc_rate",
        [min(2**31 - 1, step(8000 * 2 ** ((i - 50) * 0.03))) for i in idx],
        "int",
    )

    # SemitonesToRatio truncates fractional pitch to a 1/256-semitone table.
    def plaits_note(note):
        return 440 / 47872.34 * 2 ** (math.floor((note - 69) * 256) / 3072)

    table("clock_rate", [2**32 * plaits_note(1.52 * i - 24) for i in idx], "int")
    calibrated = 60 + 12 * math.log2(47872.34 / 48000)
    table(
        "clock_ratio",
        [
            2**22 * plaits_note(calibrated + 0.48 * i - 24) / plaits_note(calibrated)
            for i in idx
        ],
        "int",
    )
    table("particles", density, "int")
    table(
        "grain_rate",
        [max(1, 2**32 * 8.176 * 2 ** (0.1 * i) * 0.025 / 44100) for i in idx],
        "int",
    )
    table(
        "hat_decay",
        [2**31 * 0.003 * 2 ** (-0.07 * i) * 48000 / 44100 for i in idx],
        "int",
    )
    table("noise_damp", [32768 * 2 ** (-0.1 * i) for i in idx], "int")
    table(
        "noise_trim",
        [
            2048 * math.sqrt(48000 / (40 * 440 * 2 ** ((n - 69) / 12)))
            for n in range(128)
        ],
    )
    table("noise_limit", [0.8 * 16384 * 64 / max(i, 64) for i in range(2049)])
    table("modal_quality", [500 * 2 ** (0.797 * i / 6) for i in idx], "int")
    # Decay over 64 samples at 44.1 kHz, indexed by 32 bins per octave.
    table(
        "modal_keep",
        [
            round(32768 * math.exp(-math.pi * 64 * 48000 / 44100 / ((32.5 + k) * 2**octave)))
            for octave in range(18)
            for k in range(32)
        ],
    )
    table(
        "modal_root",
        [
            4096 / (1 + v * (1 + (0.93 if v < 0 else 0.98)))
            for v in lut("lut_stiffness")
        ],
    )
    table("swarm_size", [1024 * 2 ** (0.07 * (100 - i)) for i in idx], "int")
    table("bleed_gain", [32767 / (2 - min(1, 0.02 * i) ** 2) for i in idx])

    # GrainletOscillator::Carrier, sampled across the full shape range.
    def carrier(i, j):
        shape = i * 0.029999
        x = j / 256
        t = 1 - shape % 1
        if shape < 1:
            phase = min(1, x * (1 + t**3 * 15)) + 0.75
        elif shape < 2:
            edge = 0.001 + 0.499 * t**3
            phase = (
                0.5 * x / edge if x < edge else 0.5 + 0.5 * (x - edge) / (1 - edge)
            ) + 0.75
        else:
            phase = min(0.75, 0.25 + x * (0.5 + (1 - t) ** 3 * 14.5))
        return (sin(phase) + 1) * 16383

    # Store only the non-constant part of each window and two terminal
    # samples. Clamping the interpolation index preserves the flat tail.
    windows, starts, ends = [], [], []
    for i in idx:
        row = [round(carrier(i, j)) for j in range(257)]
        while len(row) > 2 and row[-1] == row[-2] == row[-3]:
            row.pop()
        starts.append(len(windows))
        ends.append(len(row) - 2)
        windows.extend(row)
    table("grain_start", starts)
    table("grain_end", ends)
    table("grain_window", windows)
    # Original LPC decoder emits each word once, expanded for random access.
    speech = dsp / "speech"
    sp.run(
        [
            "clang++",
            "-std=c++17",
            "-DTEST",
            "-I",
            mi,
            mi.parent.parent / "tools/words.cpp",
            *sorted(speech.glob("lpc*.cc")),
            mi / "stmlib/dsp/units.cc",
            mi / "stmlib/utils/random.cc",
            mi / "plaits/resources.cc",
            "-o",
            out / "words",
        ],
        check=True,
    )
    frames = list(
        map(
            int,
            re.findall(
                r"-?\d+",
                body(
                    "speech/lpc_speech_synth_phonemes.cc",
                    "kLPCSpeechSynthNumPhonemes] = {",
                ),
            ),
        )
    )
    assert len(frames) == 15 * 12
    starts = []
    banks = []
    for line in sp.check_output([out / "words"], text=True).splitlines():
        if line.startswith("word"):
            if int(line.split()[1]) == len(banks):
                banks.append(len(starts))
            starts.append(len(frames) // 12)
        else:
            frames.extend(map(int, line.split()))
    table("word_banks", banks + [len(starts)])
    table("word_offsets", starts + [len(frames) // 12])
    # Keep the original coefficient precision. The last eight are
    # signed bytes and used to be expanded by 256 in every stored frame.
    table("lpc_front", [v for i, v in enumerate(frames) if i % 12 < 4])
    tail = [v for i, v in enumerate(frames) if i % 12 >= 4]
    assert min(tail) >= -128 and max(tail) <= 127
    table("lpc_tail", tail, "signed char")
    table("pulse", lut("lut_lpc_excitation_pulse")[::32])
    for key in ["naive", "sam"]:
        raw = body("speech/" + key + "_speech_synth.cc", "::phonemes_")
        pairs = re.findall(r"\{ (\d+), (\d+) \}", raw)
        vals = []
        for n, a in pairs:
            freq = 440 * 2 ** ((int(n) - 69) / 12) if key == "naive" else int(n) * 8
            amp = int(a) * 64 if key == "naive" else 16384 * 0.03125 * 1.202 ** int(a)
            vals.extend([step(freq), amp])
        assert len(vals) >= (250 if key == "naive" else 108)
        table(key, vals, "int")
    text.append("}")
    (out / "plaits_tables.h").write_text("\n".join(text) + "\n")

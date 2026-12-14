"""Produce the printable booklet, catalog mark and manual screen strips."""

import math

import pymupdf
from guide_data import OUT, ROOT, models
from PIL import Image
from pypdf import PdfReader
from reportlab.lib.colors import HexColor
from reportlab.pdfbase.pdfmetrics import stringWidth
from reportlab.pdfgen import canvas

W, H = 456, 648
ink = "#172731"
paper = "#F8F7F1"
grey = "#495D67"
rule = "#CBD1CD"
blue = "#2369A0"
gold = "#B27529"
stone = "#818B8B"
orange = "#D9482F"
palette = [blue, gold, stone, orange]
sans, bold, mono = "Helvetica", "Helvetica-Bold", "Courier-Bold"
home = "https://github.com/klaut/twine24"
site = "https://lap0573.github.io/open-field/"
work = ROOT / "tmp/pdfs"
work.mkdir(parents=True, exist_ok=True)
out = ROOT / "output/pdf"
out.mkdir(parents=True, exist_ok=True)
book = out / "Twine24.pdf"


def braid(c, x, y, w):
    c.saveState()
    c.translate(x, y)
    c.scale(w / 400, w / 400)
    c.setLineCap(1)
    # A four-strand standing wave echoes the glyph in the engine's header.
    for k, color in enumerate(palette):
        c.setStrokeColor(HexColor(color))
        c.setLineWidth(7.6)
        p = c.beginPath()
        for j in range(641):
            u = j / 640
            xx = u * 400
            yy = (87 * math.sin((u * 3.0 - 0.5) * math.pi + k * math.pi / 2)) * (
                math.sin(math.pi * u) ** 0.65
            )
            (p.lineTo if j else p.moveTo)(xx, yy)
        c.drawPath(p)
        c.setFillColor(HexColor(color))
        c.circle(140 + 40 * k, -111, 8, fill=1, stroke=0)
    c.restoreState()


tmp = work / "mark.pdf"
c = canvas.Canvas(str(tmp), pagesize=(300, 240), invariant=1)
braid(c, 23, 132, 254)
c.showPage()
c.save()
with pymupdf.open(tmp) as m:
    m[0].get_pixmap(matrix=pymupdf.Matrix(1.5, 1.5), alpha=True).save(
        ROOT / "pictures/twine24.png"
    )
# Each small manual plate is a group of original T1 outputs.
for k in range(8):
    plate = Image.new("RGB", (480, 530), "#303a41")
    for j in range(3):
        with Image.open(OUT / f"{3 * k + j + 1:02}-normal.png") as screen:
            plate.paste(screen, (0, 180 * j))
    plate.save(ROOT / f"pictures/{3 * k + 1:02}-{3 * k + 3:02}.png", optimize=True)
for name, source in [
    ("shift", "19-shift"),
    ("playing", "19-try"),
    ("logged", "19-logged"),
    ("off", "19-over"),
]:
    (ROOT / "pictures" / f"{name}.png").write_bytes(
        (OUT / (source + ".png")).read_bytes()
    )
c = canvas.Canvas(str(book), pagesize=(W, H), invariant=1, pageCompression=1)
c.setAuthor("klaut")
c.setTitle("Twine24  /  A player’s guide to 24 synthesis models")
c.setSubject("Open Field 0.50 • OP-1 Field • Community beta v12")


def rect(x, y, w, h, fill):
    c.setFillColor(HexColor(fill))
    c.rect(x, H - y - h, w, h, stroke=0, fill=1)


def line(y, x=28, end=428):
    rect(x, y, end - x, 0.55, rule)


def text(x, y, s, size=11, font=sans, color=ink, right=False, limit=None):
    width = stringWidth(s, font, size)
    assert (not limit or width < limit) and (
        x >= width if right else x + width <= W - 12
    ), (s, width)
    c.setFillColor(HexColor(color))
    c.setFont(font, size)
    (c.drawRightString if right else c.drawString)(x, H - y, s)


def para(x, y, s, w=398, sz=11.5, lead=15, col=ink, font=sans):
    words = s.split()
    l = ""
    for a in words:
        line1 = (l + " " + a).strip()
        if stringWidth(line1, font, sz) > w:
            text(x, y, l, sz, font, col)
            y += lead
            l = a
        else:
            l = line1
    text(x, y, l, sz, font, col)
    return y


def dot(x, y, color, r=4):
    c.setFillColor(HexColor(color))
    c.circle(x, H - y, r, stroke=0, fill=1)


def shot(name, x, y, w):
    c.drawImage(str(OUT / (name + ".png")), x, H - y - w * 170 / 480, w, w * 170 / 480)


def link(page, x, y, w, h):
    c.linkRect("", page, (x, H - y - h, x + w, H - y), relative=0, thickness=0)


def web(url, x, y, w, h):
    c.linkURL(url, (x, H - y - h, x + w, H - y), relative=0, thickness=0)


def base(key, title, n, section="PLAYER’S GUIDE", colour=blue):
    rect(0, 0, W, H, paper)
    c.bookmarkPage(key)
    c.addOutlineEntry(title, key)
    text(28, 29, "twine24", 15, bold)
    text(428, 28, section, 9, mono, colour, True)
    line(41)
    line(608)
    for j, col in enumerate(palette):
        dot(31 + j * 11, 625, col, 3.15)
    text(83, 628, "MODEL INDEX", 9, mono, blue)
    link("index", 20, 610, 149, 37)
    text(428, 628, f"BETA 12    /    {n:02}     ", 9, mono, grey, True)
    if n > 1:
        link("page" + str(n - 1), 235, 611, 89, 34)
    if n < 32:
        link("page" + str(n + 1), 330, 611, 111, 34)
    c.bookmarkPage("page" + str(n))


def h1(s):
    text(28, 85, s, 31, bold, limit=403)


def caption(y, s):
    text(28, y, s, 9, mono, blue)


def section(y, num, head, body):
    line(y - 20)
    text(28, y, num, 12, mono, blue)
    text(65, y, head, 14, bold)
    return para(65, y + 20, body, 360, 11, 14.5, grey)


def end():
    c.showPage()


rect(0, 0, W, H, paper)
c.bookmarkPage("page1")
c.addOutlineEntry("Twine24", "page1")
text(28, 31, "KLAUT     /     OPEN FIELD", 10, mono, blue)
text(428, 31, "BETA 12", 10, mono, grey, True)
line(45)
text(21, 149, "twine24", 101, bold)
text(28, 182, "A player’s guide to 24 synthesis models", 19, sans)
braid(c, 44, H - 335, 368)
line(472)
text(28, 496, "OP-1 FIELD", 10, mono, blue)
text(428, 496, "OS 1.7.3    /    OPEN FIELD 0.50", 10, mono, grey, True)
for x, num, label, key in [
    (28, "02", "Start here", "install"),
    (174, "04", "Find a sound", "index"),
    (324, "29", "Live controls", "live"),
]:
    text(x, 553, num, 24, bold, blue)
    text(x, 575, label, 13, bold)
    link(key, x - 3, 523, 120, 64)
line(608)
text(28, 628, "Tap a section to jump in.", 10, sans, grey)
text(428, 628, "SIX VOICES   /   STEREO", 9, mono, grey, True)
end()
base("install", "Start here", 2)
h1("First sound")
para(
    28,
    115,
    "Start with the Field’s listening volume low. Use a spare synth slot so you can keep the sound you are working on.",
    392,
    12.2,
    16,
)
section(
    175,
    "01",
    "Add the pack",
    "With Open Field 0.50 already installed, connect via USB on the Open Field page. In Packs choose + and pick twine24.pack from the unzipped beta. Check the pending changes, send and press T1 to confirm. Wait for verification.",
)
section(
    281,
    "02",
    "Restart once more",
    "Let the Field finish starting and give it a few seconds to write the bank. Power it off and back on so the sound browser can see all 24 presets.",
)
section(
    371,
    "03",
    "Play your first note",
    "Enter Synth. Press Shift + a spare slot key (1 to 8), release Shift and turn blue to twine24. Turn ochre to 09 virtual analog. Tap a piano key after each selection to hear the sound.",
)
section(
    471,
    "04",
    "Switch models or reset the sound",
    "On T1, turn blue to change just the model. To return to the starting sound, load its numbered preset again. Shift + T1 picks the engine directly and keeps the slot’s envelope and volume.",
)
text(28, 577, "OPEN FIELD INSTALLER", 10, mono, blue)
web(site, 24, 561, 145, 26)
text(428, 577, "MISSING PRESETS?  /  31", 10, mono, blue, True)
link("help", 280, 561, 154, 26)
end()
base("controls", "Read the screen", 3)
h1("One row at a time")
shot("19-normal", 28, 107, 400)
para(
    28,
    272,
    "T1 shows what each turn will change. Blue picks the model. Ochre, grey and orange shape the sound. The small row shows your Shift values.",
    398,
    11.5,
    15,
)
shot("19-shift", 28, 324, 400)
para(
    28,
    489,
    "Hold Shift. The large dials now control the output blend, stereo width, tuning and engine level. The original values stay visible underneath. Release Shift to return.",
    398,
    11.5,
    15,
)
line(544)
para(
    28,
    566,
    "Every numbered preset starts at 50 / 50 / 50 with Tune 0, Octave 0, main OUT on both sides, Level 95, FX off and LFO off.",
    397,
    11.3,
    15,
    blue,
    bold,
)
end()
base("index", "Model index", 4)
h1("Find a sound")
para(
    28,
    113,
    "Tap a model. The three numbers in TRY THIS follow ochre, grey and orange. Tap MODEL INDEX to return here.",
    392,
    11,
    14,
    grey,
)
for j, d in enumerate(models):
    y = 156 + j * 18.2
    line(y + 5)
    col = palette[j // 8 if j < 16 else 3]
    dot(32, y - 3, col, 3)
    text(44, y, d["n"], 10, mono, grey)
    text(71, y, d["name"], 11, bold)
    tag = [
        "filter",
        "digital",
        "FM bass",
        "FM keys",
        "FM pads",
        "texture",
        "ensemble",
        "steps",
        "oscillators",
        "folding",
        "FM",
        "vowels",
        "harmonics",
        "waves",
        "harmony",
        "words",
        "grains",
        "noise",
        "impacts",
        "pluck",
        "ring",
        "kick",
        "snare",
        "metal",
    ][j]
    text(250, y, tag, 10, sans, grey)
    text(426, y, f"{j + 5:02}", 10, mono, blue, True)
    link("model" + d["n"], 28, y - 13, 400, 18)
end()
for j, d in enumerate(models):
    n = d["n"]
    col = [blue, "#98601C", "#BE4028"][j // 8]
    base(
        "model" + n, n + "   " + d["name"], j + 5, "MODEL    /    " + n + " OF 24", col
    )
    text(28, 83, n, 21, mono, col)
    text(75, 84, d["name"], 28, bold, limit=355)
    text(28, 108, d["sound"], 11.8, sans, grey, limit=406)
    shot(n + "-normal", 28, 124, 400)
    for k, (label, words) in enumerate(zip(d["labels"], d["knobs"])):
        y = 289 + k * 23
        line(y + 7)
        dot(33, y - 4, palette[k + 1])
        text(46, y, label, 10.5, bold)
        text(120, y, words, 10.2, sans, ink, limit=306)
    text(29, 360, "AUX", 10, mono, col)
    text(120, 360, d["aux"], 10.5, sans)
    shot(n + "-shift", 28, 377, 252)
    text(299, 394, "HOLD SHIFT", 9, mono, blue)
    for k, label in enumerate(
        ["AUX mix   0", "Width     0", "Tune      0", "Level    95"]
    ):
        dot(303, 407 + k * 15, palette[k], 3.3)
        text(315, 410 + k * 15, label, 10, mono, grey)
    line(485)
    text(28, 507, "TRY THIS     /     " + d["note"], 10, mono, col)
    for pos, v in enumerate(d["target"]):
        dot(287 + pos * 53, 503, palette[pos + 1], 3.6)
        text(297 + pos * 53, 507, str(v), 11, mono, ink)
    assert para(28, 533, d["listen"], 398, 12.2, 16) < 600
    end()
base("live", "Live controls", 29)
h1("Shape the output")
shot("19-shift", 28, 108, 400)
for j, (label, s) in enumerate(
    [
        (
            "Blue    /    AUX mix",
            "At 0 you hear OUT. At 100 you hear AUX. Try model 21 to hear just the short strike, or 15 to isolate the root.",
        ),
        (
            "Ochre    /    Width",
            "At 0 the blend is the same on both sides. At 100 you hear OUT on the left and AUX on the right. Use headphones on 07.",
        ),
        (
            "Grey    /    Tune",
            "Each step is one semitone. The range is two octaves either way. At 0 the keyboard pitch passes through unchanged.",
        ),
        (
            "Orange    /    Level",
            "This adjusts the engine before the Field’s envelope. If the whole patch is too quiet, try Shift + orange on T2 for patch Volume.",
        ),
    ]
):
    y = 280 + j * 74
    dot(33, y - 4, palette[j])
    text(47, y, label, 12.3, bold)
    para(47, y + 17, s, 378, 10.9, 14.4, grey)
line(569)
text(
    28, 589, "On models 03 to 05, both outputs carry the same FM sound.", 11, bold, blue
)
end()
base("status", "Reading the meter", 30)
h1("While you play")
para(
    28,
    111,
    "The badge at the top left tracks timing reports. The numbers below are examples. Turn off Shift to see the badge.",
    398,
    11.5,
    15,
    grey,
)
for k, (mode, title, body) in enumerate(
    [
        ("normal", "v12", "No reading yet for this model. Play a note."),
        ("pending", "v12 ...", "The timing has changed since the previous report."),
        (
            "logged",
            "v12 LOG",
            "The latest reading reached the logger. Let the tails fade before collecting.",
        ),
        (
            "over",
            "Switched off",
            "If the unit responds, collect the report before restarting. Record what you were playing.",
        ),
    ]
):
    y = 153 + k * 100
    shot("19-" + mode, 28, y, 225)
    text(268, y + 15, title, 12.6, bold)
    para(268, y + 33, body, 158, 10.5, 13, grey)
line(556)
para(
    28,
    575,
    "1V PK on Particles and Snare is the highest cycle count for one voice since startup. It does not measure loudness or total CPU use.",
    398,
    10.7,
    14,
    blue,
    bold,
)
end()
base("help", "Troubleshooting", 31)
h1("Back to playing")
section(
    126,
    "01",
    "No sound",
    "Check listening volume and play a fresh key. Check Level on T1 with Shift held, then Volume on T2 with Shift held. If you hear only a click on 20 or 21, set AUX mix and Width to 0.",
)
section(
    220,
    "02",
    "No presets",
    "Try Shift + T1 to confirm the engine is present. Restart once after installation. The usual check needs 44 free user preset slots to install 24 and keep 20 free. A custom limit can change this. Open Field skips a twine24 folder you made yourself.",
)
section(
    326,
    "03",
    "No room",
    "If T1 shows no room, review free pack memory. The separate sound library limit governs preset files. Remove unused packs via the installer only after checking your saved sounds.",
)
shot("19-room", 65, 389, 196)
para(
    275,
    409,
    "This sample screen shows the pack memory warning. The dashes mean no peak was measured.",
    150,
    10.5,
    13,
    grey,
)
section(
    504,
    "04",
    "Start once without packs",
    "Hold Help while powering on until the boot screen appears. This skips packs for that start. To remove Twine24, use the installer. Its saved presets can remain on disk.",
)
text(28, 586, "OPEN THE OPEN FIELD USER GUIDE", 9.8, mono, blue)
web("https://github.com/LaP0573/open-field/blob/main/docs/guide.md", 28, 569, 232, 25)
end()
base("test", "Share a test", 32)
h1("Tell us what you hear")
para(
    28,
    115,
    "Play normally. A few notes about a sound you know well are just as useful as a timing report.",
    395,
    12,
    16,
)
section(
    182,
    "01",
    "Describe the sound",
    "Tell us the model number, what you played, the controls you changed and what you heard. Include OS, Open Field version, other packs, effects and play mode if you know them.",
)
section(
    284,
    "02",
    "Optional timing report",
    "Keep the Field on. Disconnect the installer tab. Open Twine24-Report.html locally in Chrome, connect via USB in play mode and choose Read OP-1 & save report. Allow MIDI and SysEx. Or drop a saved logs ZIP onto the reader.",
)
section(
    400,
    "03",
    "Review before sharing",
    "Read the generated text first. Share only the relevant summary. Keep the raw log ZIP and device files private. The reader cannot hear clicks or dropouts.",
)
text(
    28, 504, "REPORT A FINDING    /    GITHUB.COM/KLAUT/TWINE24/ISSUES", 10, mono, blue
)
web(home + "/issues/new/choose", 26, 486, 405, 24)
line(527)
para(
    28,
    550,
    "Twine24 by klaut. An independent adaptation of Emilie Gillet’s Plaits work for Open Field. Controls shown here come from the pack’s desktop renderer. The Field supplies its own keyboard, mixer, envelope, effects and modulation.",
    397,
    10.7,
    14,
    grey,
)
end()
c.save()
assert len(PdfReader(book).pages) == 32
(ROOT / "Twine24.pdf").write_bytes(book.read_bytes())
print(book, book.stat().st_size)

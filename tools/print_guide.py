"""Produce the printable booklet, catalog mark and manual screen strips."""

import math

import pymupdf
from guide_data import OUT, ROOT, models, plaits_map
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
    plate = Image.new("RGB", (480, 692), "#303a41")
    for j in range(3):
        with Image.open(OUT / f"{3 * k + j + 1:02}-normal.png") as screen:
            plate.paste(screen, (0, 234 * j))
    plate.save(ROOT / f"pictures/{3 * k + 1:02}-{3 * k + 3:02}.png", optimize=True)
for name, source in [
    ("off", "19-over"),
    ("shift", "19-shift"),
    ("play-analog", "09-normal"),
    ("play-modal", "21-normal"),
    ("play-shift", "09-shift"),
    ("playing", "19-try"),
    ("logged", "19-logged"),
    ("fm", "04-try"),
]:
    (ROOT / "pictures" / f"{name}.png").write_bytes(
        (OUT / (source + ".png")).read_bytes()
    )
c = canvas.Canvas(str(book), pagesize=(W, H), invariant=1, pageCompression=1)
c.setAuthor("klaut")
c.setTitle("Twine24  /  A guide to Plaits on the OP-1 Field")
c.setSubject("Open Field 0.54 • OP-1 Field • Twine24 v18")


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
    # Preserve the Field's aspect ratio in the page's reserved space.
    height = w * 170 / 480
    width = height * 480 / 224
    c.drawImage(str(OUT / (name + ".png")), x + (w-width)/2, H - y - height, width, height)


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
    text(428, 628, f"V18    /    {n:02}     ", 9, mono, grey, True)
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
text(428, 31, "V18", 10, mono, grey, True)
line(45)
text(21, 149, "twine24", 101, bold)
text(28, 182, "A guide to Plaits on the OP-1 Field", 19, sans)
braid(c, 44, H - 335, 368)
line(472)
text(28, 496, "OP-1 FIELD", 10, mono, blue)
text(428, 496, "OS 1.7.3    /    OPEN FIELD 0.54", 10, mono, grey, True)
for x, num, label, key in [
    (28, "02", "Start here", "install"),
    (174, "04", "Model index", "index"),
    (324, "29", "Shift controls", "live"),
]:
    text(x, 553, num, 24, bold, blue)
    text(x, 575, label, 13, bold)
    link(key, x - 3, 523, 120, 64)
line(608)
text(28, 628, "Tap a section to go to that page.", 10, sans, grey)
text(428, 628, "SIX VOICES   /   STEREO", 9, mono, grey, True)
end()
base("install", "Start here", 2)
h1("Getting started")
para(
    28,
    115,
    "Twine24 is a six-voice port of Mutable Instruments’ Plaits for the OP-1 Field. Each of the 24 models has its own preset.",
    392,
    12.2,
    16,
)
section(
    175,
    "01",
    "Add the pack",
    "Back up your work. Connect the Field by USB and open the Open Field installer. Select Connect, then Packs. Add Twine24, check the changes and send them to the Field.",
)
section(
    281,
    "02",
    "Restart once more",
    "After the Field starts, give it a few seconds to save the presets. Turn it off and on again to make them available in the browser.",
)
section(
    371,
    "03",
    "Load a preset",
    "In Synth, press Shift + 1–8 to choose a slot. Release Shift. Turn blue to twine24 and ochre to the preset you want. Press T1 to edit the sound.",
)
section(
    471,
    "04",
    "Edit the sound",
    "Turn ochre, grey and orange to shape the sound. Turn blue to try another model with the same settings. To start over, reload the preset.",
)
text(28, 577, "GET TWINE24.PACK", 10, mono, blue)
web(home + "/releases/download/v18/twine24.pack", 24, 561, 104, 26)
text(153, 577, "OPEN FIELD INSTALLER", 10, mono, blue)
web(site, 148, 561, 130, 26)
text(428, 577, "MISSING PRESETS?  /  31", 10, mono, blue, True)
link("help", 280, 561, 154, 26)
end()
base("controls", "Read the screen", 3)
h1("The four knobs on T1")
shot("19-normal", 28, 107, 400)
para(
    28,
    272,
    "Blue selects the model. Ochre, grey and orange correspond to Harmonics, Timbre and Morph on Plaits. On 19 Particles, their labels are Spread, Density and Space / Q.",
    398,
    11.5,
    15,
)
shot("19-shift", 28, 324, 400)
link("live", 28, 323, 400, 210)
para(
    28,
    489,
    "Hold Shift to adjust AUX mix, Width, Tune and Level. Release Shift to return to the model controls.",
    398,
    11.5,
    15,
)
line(544)
para(
    28,
    566,
    "Use T2 for the envelope, T3 for effects and T4 for the LFO. Each preset starts with Tune at 0. Patch, chord and pattern numbers show their position in the list.",
    397,
    11.3,
    15,
    blue,
    bold,
)
end()
base("index", "Plaits to Twine24", 4)
h1("Plaits to Twine24")
para(28, 108, "Models 01–08 were introduced in Plaits 1.2. Models 09–24 are the original 16.", 400, 11, 14)
para(28, 128, "On T1, turn blue to select a model. Tap a model name below for details.", 400, 11, 14)
para(28, 148, "The first column gives the Plaits LED colour and position, counting from the top.", 400, 10.6, 14, grey)
mapping = plaits_map()
columns = (28, 98, 229, 295, 358)
for k, (x, title) in enumerate(zip(columns, ("Plaits LED", "Twine24", "Ochre", "Grey", "Orange"))):
    if k:
        dot(x + 3, 171, palette[k - 1], 3)
        x += 11
    text(x, 175, title, 10.3, bold)
line(181)
for j, d in enumerate(models):
    y = 194 + j * 16.9 + (j // 8) * 4
    led, _ = mapping[j]
    col = ["#905609", "#217350", "#B83828"][j // 8]
    if j % 8 == 0:
        rect(28, y - 12, 400, 1.4, col)
    line(y + 5)
    text(columns[0], y, led, 10.2, bold, col, limit=63)
    text(columns[1], y, d["n"] + " " + d["name"], 10.2, bold, limit=126)
    for x, label in zip(columns[2:], d["labels"]):
        text(x, y, label, 10.3, sans, limit=61)
    link("model" + d["n"], 28, y - 12, 400, 16.9)
end()
for j, d in enumerate(models):
    n = d["n"]
    col = ["#996118", "#28745A", "#C13E2B"][j // 8]
    base(
        "model" + n, n + "   " + d["name"], j + 5, "MODEL    /    " + n + " OF 24", col
    )
    text(28, 83, n, 21, mono, col)
    text(75, 84, d["name"], 28, bold, limit=355)
    led, original = mapping[j]
    text(28, 108, f"Plaits  /  {led}  /  {original}", 11.5, sans, grey, limit=406)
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
    text(299, 394, "HOLD SHIFT  /  p. 29", 9, mono, blue)
    link("live", 28, 377, 400, 94)
    for k, label in enumerate(
        ["AUX mix   0", "Width     0", "Tune      0", "Level    95"]
    ):
        dot(303, 407 + k * 15, palette[k], 3.3)
        text(315, 410 + k * 15, label, 10, mono, grey)
    line(485)
    for x, k, colour, knob, label in zip(
        (28, 166, 304), (1, 2, 3), ("Ochre", "Grey", "Orange"),
        ("Harmonics", "Timbre", "Morph"), d["labels"]
    ):
        dot(x + 4, 505, palette[k], 4)
        text(x + 15, 509, colour, 12, bold)
        text(x, 535, label, 13, bold, limit=120)
        text(x, 554, "Plaits  /  " + knob, 10, sans, grey, limit=120)
    end()
base("live", "Shift controls", 29)
h1("Hold Shift on T1")
shot("19-shift", 28, 108, 400)
for j, (label, s) in enumerate(
    [
        (
            "Blue    /    AUX mix",
            "Blends the main output (OUT) and the second output (AUX). With Width at 0, set AUX mix to 0 for OUT, 50 for an equal mix or 100 for AUX.",
        ),
        (
            "Ochre    /    Width",
            "Sets the stereo separation. At 0, both channels use the same mix. At 100, OUT goes to the left channel and AUX to the right.",
        ),
        (
            "Grey    /    Tune",
            "Transposes by up to 24 semitones in either direction. Set Tune to 0 for the original pitch.",
        ),
        (
            "Orange    /    Level",
            "Sets the synth volume. The default is 95. To adjust the preset volume separately, hold Shift on T2 and turn orange.",
        ),
    ]
):
    y = 280 + j * 74
    dot(33, y - 4, palette[j])
    text(47, y, label, 12.3, bold)
    para(47, y + 17, s, 378, 10.9, 14.4, grey)
line(569)
text(
    28, 589, "On 03, 04 and 05, OUT and AUX play the same FM sound.", 11, bold, blue
)
end()
base("status", "Screen labels", 30)
h1("Reading the screen")
para(
    28,
    111,
    "The icon marks Twine24. The model number and name are at the top. Look for v18 and the report status on the right. Models 03–05 show the FM patch name below the graphic.",
    398,
    11.5,
    15,
    grey,
)
for k, (mode, title, body) in enumerate(
    [
        ("04-try", "FM patch", "Turn ochre to select a patch. It takes effect on the next note. The selected patch here is E.PIANO 1."),
        ("19-normal", "v18", "Play a note to start timing this model."),
        ("19-pending", "v18 ...", "Twine24 is collecting timing data. Release the keys and wait for LOG."),
        (
            "19-logged",
            "v18 LOG",
            "The report is ready. Give the Field a few seconds to save it before you open the reader.",
        ),
    ]
):
    y = 153 + k * 100
    shot(mode, 28, y, 225)
    text(268, y + 15, title, 12.6, bold)
    para(268, y + 33, body, 158, 10.5, 13, grey)
line(556)
text(28, 574, "Classic view", 11, bold)
para(
    28,
    590,
    "Press Shift + COM, then T1. Open PACKS. Turn ochre to twine24 and click it. Turn orange to set Display to Classic. Choose Visual to switch back.",
    398,
    10.5,
    13,
    grey,
)
end()
base("help", "Troubleshooting", 31)
h1("Troubleshooting")
section(
    126,
    "01",
    "No sound",
    "Check the main volume. Hold Shift on T1 to check Level, then hold Shift on T2 to check Volume. On 20 or 21, set AUX mix and Width to 0 to use the main output.",
)
section(
    220,
    "02",
    "No presets",
    "If Twine24 appears under Shift + T1, restart the Field. Open Field normally needs 44 free preset slots to install 24 presets and leave 20 free. It skips a twine24 folder you created yourself.",
)
section(
    326,
    "03",
    "The note stops too soon",
    "On 20 and 21, turn orange clockwise for a longer ring. Damp falls from 100 to 0. T2 Release sets the fade after key-up.",
)
section(
    424,
    "04",
    "Not enough space",
    "Check the available pack memory in the installer. Preset slots are counted separately. Back up your sounds before removing a pack.",
)
section(
    512,
    "05",
    "Start the Field without packs",
    "Hold Help while switching on the Field. Release it when the startup screen appears. This skips packs for one start. You can remove Twine24 in the installer.",
)
text(28, 586, "OPEN FIELD USER GUIDE", 9.8, mono, blue)
web("https://github.com/LaP0573/open-field/blob/main/docs/guide.md", 28, 569, 232, 25)
end()
base("test", "Share a test", 32)
h1("Report a problem")
para(
    28,
    115,
    "Describe what happened and what you were doing at the time. A timing report is optional.",
    395,
    12,
    16,
)
section(
    182,
    "01",
    "List your settings",
    "Include the model number, the settings you changed and any effects or sequencer you used.",
)
section(
    284,
    "02",
    "Download the optional report reader",
    "Leave the USB cable connected and disconnect the installer tab. Open Twine24-Report.html in Chrome and select Read OP-1 & save report. Allow MIDI access if asked. You can also drop a saved log ZIP onto the reader.",
)
section(
    400,
    "03",
    "Review before sharing",
    "Review twine24-v18-results.txt before sharing it. Keep the original logs private. Mention any clicks or gaps separately. The report doesn’t include audio.",
)
text(
    28, 504, "SEND FEEDBACK    /    GITHUB.COM/KLAUT/TWINE24/ISSUES", 10, mono, blue
)
web(home + "/issues/new/choose", 26, 486, 405, 24)
web(home + "/releases/download/v18/Twine24-Report.html", 64, 268, 265, 23)
line(527)
para(
    28,
    550,
    "Twine24 by klaut is a port of Emilie Gillet’s Plaits. It uses the Field’s keyboard, envelope, effects and modulation. It doesn’t support CV inputs, drone mode or custom Plaits data.",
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

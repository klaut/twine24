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
    ("fm", "04-try"),
]:
    (ROOT / "pictures" / f"{name}.png").write_bytes(
        (OUT / (source + ".png")).read_bytes()
    )
c = canvas.Canvas(str(book), pagesize=(W, H), invariant=1, pageCompression=1)
c.setAuthor("klaut")
c.setTitle("Twine24  /  A guide to Plaits on the OP-1 Field")
c.setSubject("Open Field 0.50 • OP-1 Field • Community beta v14")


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
    text(428, 628, f"BETA 14    /    {n:02}     ", 9, mono, grey, True)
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
text(428, 31, "BETA 14", 10, mono, grey, True)
line(45)
text(21, 149, "twine24", 101, bold)
text(28, 182, "A guide to Plaits on the OP-1 Field", 19, sans)
braid(c, 44, H - 335, 368)
line(472)
text(28, 496, "OP-1 FIELD", 10, mono, blue)
text(428, 496, "OS 1.7.3    /    OPEN FIELD 0.50", 10, mono, grey, True)
for x, num, label, key in [
    (28, "02", "Start here", "install"),
    (174, "04", "Find a sound", "index"),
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
h1("Play your first sound")
para(
    28,
    115,
    "Twine24 is a port of Mutable Instruments’ Plaits for the OP-1 Field. Back up your sounds and choose a synth slot you’re happy to change.",
    392,
    12.2,
    16,
)
section(
    175,
    "01",
    "Add the pack",
    "With Open Field 0.50 installed, connect the Field by USB. Open the installer below and click Connect. In Packs, click + and choose twine24.pack. Check the changes, send them and press T1 to confirm. Wait for the installer to finish.",
)
section(
    281,
    "02",
    "Restart once more",
    "When the Field starts up, give it a few seconds to save the sounds. Turn it off and back on so you can browse all 24 presets.",
)
section(
    371,
    "03",
    "Play your first note",
    "Press Synth. Hold Shift and press a sound key from 1 to 8. Let go of Shift. Turn blue to twine24 and ochre to 09 virtual analog. Tap a piano key to hear it.",
)
section(
    471,
    "04",
    "Switch models or reset the sound",
    "Turn blue on T1 to change models and keep the other knob settings. To start over, load the numbered preset again. To keep another synth’s envelope, volume and effects, press Shift + T1 and choose twine24.",
)
text(28, 577, "GET TWINE24.PACK", 10, mono, blue)
web(home + "/releases/download/v14-beta/twine24.pack", 24, 561, 104, 26)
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
    "Turn blue to 19 Particles. Hold a key. Ochre spreads the drops apart in pitch, grey sets how often you hear them and orange adds echoes below 50. The large labels show what each knob does.",
    398,
    11.5,
    15,
)
shot("19-shift", 28, 324, 400)
link("live", 28, 323, 400, 210)
para(
    28,
    489,
    "Hold Shift on T1. Blue blends the two sounds, ochre sets stereo width, grey changes the pitch and orange sets the level. Release Shift and grey controls Density again. See page 29 for the four Shift controls.",
    398,
    11.5,
    15,
)
line(544)
para(
    28,
    566,
    "Try the examples on pages 5 to 28 with Shift released. Start with the numbered preset. C4 is middle C and C3 is the C one octave below it.",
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
    "Tap a name to go to its controls and playing example. If you use Plaits, count the coloured lights from the top. The third red light is 19 Particles.",
    392,
    11,
    14,
    grey,
)
for x, title in [(31, "NO."), (71, "MODEL"), (250, "SOUND"), (336, "PLAITS LED"), (405, "PAGE")]:
    text(x, 147, title, 8.3, mono, blue)
line(152)
for j, d in enumerate(models):
    y = 166 + j * 18.2
    line(y + 5)
    bank, row = divmod(j, 8)
    col = [gold, "#28745A", "#C13E2B"][bank]
    led = ["Yellow", "Green", "Red"][bank]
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
    text(336, y, f"{led} {row + 1}", 10, bold, col)
    text(426, y, f"{j + 5:02}", 10, mono, blue, True)
    link("model" + d["n"], 28, y - 13, 400, 18)
end()
for j, d in enumerate(models):
    n = d["n"]
    col = ["#996118", "#28745A", "#C13E2B"][j // 8]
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
    text(299, 394, "HOLD SHIFT  /  p. 29", 9, mono, blue)
    link("live", 28, 377, 400, 94)
    for k, label in enumerate(
        ["AUX mix   0", "Width     0", "Tune      0", "Level    95"]
    ):
        dot(303, 407 + k * 15, palette[k], 3.3)
        text(315, 410 + k * 15, label, 10, mono, grey)
    line(485)
    text(28, 507, "TRY THIS   /   " + d["note"], 10, mono, col)
    for pos, (name, v) in enumerate(zip(["Ochre", "Grey", "Orange"], d["target"])):
        x = 172 + 85 * pos
        dot(x, 503, palette[pos + 1], 3.6)
        text(x + 9, 507, name, 10.5, bold)
        text(x + 48, 507, str(v), 11, mono, ink)
    assert para(28, 533, d["listen"], 398, 12.2, 16) < 600
    end()
base("live", "Shift controls", 29)
h1("Hold Shift on T1")
shot("19-shift", 28, 108, 400)
for j, (label, s) in enumerate(
    [
        (
            "Blue    /    AUX mix",
            "Try 20 Inharmonic string with Width at 0. Set AUX mix to 0 to hear the ringing string (OUT), 100 for just the pluck (AUX) or 50 for a blend of both.",
        ),
        (
            "Ochre    /    Width",
            "At 0 you hear the same blend in both ears. At 100 you hear OUT on the left and AUX on the right. Try this on 07 String machine with headphones.",
        ),
        (
            "Grey    /    Tune",
            "Leave Tune at 0 for normal pitch. Turn grey up to 12 to play an octave higher. Each step is one semitone, up to two octaves either way.",
        ),
        (
            "Orange    /    Level",
            "Level sets how loud Twine24 plays. Presets start at 95. If the whole preset is quiet, check the main volume, then hold Shift on T2 and turn orange to raise Volume.",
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
    "Let go of Shift on T1. On FM models 03 to 05, look at the top right for the patch name. The top left shows when a test reading is ready.",
    398,
    11.5,
    15,
    grey,
)
for k, (mode, title, body) in enumerate(
    [
        ("04-try", "Choosing an FM sound", "On 03, 04 and 05, turn ochre to pick a patch, then play a new note. Here 04 is set to E.PIANO 1."),
        ("19-normal", "v14", "You haven’t played this model yet. Tap a key to get the first reading."),
        ("19-pending", "v14 ...", "The latest reading is still pending. Let the note fade and wait a moment."),
        (
            "19-logged",
            "v14 LOG",
            "The Field has a new reading. Give it a few seconds to save before you open the reader.",
        ),
    ]
):
    y = 153 + k * 100
    shot(mode, 28, y, 225)
    text(268, y + 15, title, 12.6, bold)
    para(268, y + 33, body, 158, 10.5, 13, grey)
line(556)
para(
    28,
    575,
    "On Particles and Snare, 1V PK shows the most processing time one voice has used since startup. You can ignore it while playing.",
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
    "Tap a piano key while browsing. Turn up the main volume a little. Hold Shift to check Level on T1 and Volume on T2. If you only hear a click on 20 or 21, set AUX mix and Width to 0 and hold the key.",
)
section(
    220,
    "02",
    "No presets",
    "If Shift + T1 shows twine24, try one more restart. You normally need 44 free preset slots. The Field uses 24 and leaves 20 free. A custom limit can change this. Open Field skips a twine24 folder you made yourself.",
)
section(
    326,
    "03",
    "The note stops too soon",
    "On 20 Inharmonic string or 21 Modal resonator, turn Decay up on T1. Hold the key to hear the full note. If you want it to keep ringing after you lift your finger, increase Release on T2.",
)
section(
    424,
    "04",
    "No room",
    "Check the available pack memory in the installer. The Field counts preset slots separately. Back up your sounds before removing a pack.",
)
section(
    512,
    "05",
    "Start once without packs",
    "Hold Help while switching on until the startup screen appears. This skips packs for one start. To remove Twine24, use the installer. Its saved presets can stay on disk.",
)
text(28, 586, "OPEN FIELD USER GUIDE", 9.8, mono, blue)
web("https://github.com/LaP0573/open-field/blob/main/docs/guide.md", 28, 569, 232, 25)
end()
base("test", "Share a test", 32)
h1("Tell me what you hear")
para(
    28,
    115,
    "A sentence or two about how a sound played on your Field is enough. You can send a timing report too if you like.",
    395,
    12,
    16,
)
section(
    182,
    "01",
    "Describe the sound",
    "What did you play? A useful example might be “On 21, I held middle C. Changing Decay from 15 to 88 made the bell ring much longer.” Mention any effects you used.",
)
section(
    284,
    "02",
    "Download the optional report reader",
    "Keep the Field on and connected by USB. Disconnect the installer tab. Open Twine24-Report.html in Chrome and click Read OP-1 & save report. Allow MIDI access if asked. You can also drop a saved log ZIP onto the reader.",
)
section(
    400,
    "03",
    "Review before sharing",
    "Read twine24-v14-results.txt before sharing it. Keep the original logs private. Mention any clicks or gaps you heard. Those won’t show up in the report.",
)
text(
    28, 504, "SEND FEEDBACK    /    GITHUB.COM/KLAUT/TWINE24/ISSUES", 10, mono, blue
)
web(home + "/issues/new/choose", 26, 486, 405, 24)
web(home + "/releases/download/v14-beta/Twine24-Report.html", 64, 268, 265, 23)
line(527)
para(
    28,
    550,
    "Twine24 by klaut is based on Emilie Gillet’s Plaits. The screens in this guide come from the pack’s display code. The Field adds its own keyboard, mixer, envelope, effects and modulation.",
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

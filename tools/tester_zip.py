"""Make a small tester download using only the explicitly listed release files."""

from hashlib import sha256
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

root = Path(__file__).resolve().parents[1]
out = root / "dist"
out.mkdir(exist_ok=True)
name = "Twine24-v15-beta"
files = [
    "START HERE.txt",
    "twine24.pack",
    "Twine24.pdf",
    "Twine24-Sounds.html",
    "Twine24-Report.html",
    "TESTING.md",
    "LICENSE",
    "NOTICES.md",
]


def digest(p):
    return sha256(p.read_bytes()).hexdigest()


assert (
    digest(root / "twine24.pack")
    == "a0fe5675c0f3869e50141962d1a267428006c8e503bd072ac9cd0198ef83bffd"
)


def sums(paths):
    return "".join(digest(p) + "  " + p.name + "\n" for p in paths)


(root / "SHA256SUMS").write_text(sums([root / f for f in files]))
files.append("SHA256SUMS")
archive = out / (name + ".zip")
with ZipFile(archive, "w") as z:
    for f in files:
        item = ZipInfo(name + "/" + f, (2026, 12, 15, 0, 0, 0))
        item.external_attr = 0o100644 << 16
        item.compress_type = ZIP_DEFLATED
        z.writestr(item, (root / f).read_bytes())
with ZipFile(archive) as z:
    assert z.testzip() is None and len(z.namelist()) == len(files)
    for f in files:
        assert z.read(name + "/" + f) == (root / f).read_bytes()
(out / "SHA256SUMS").write_text(sums([archive] + [root / f for f in files[1:5]]))
print(archive, archive.stat().st_size)

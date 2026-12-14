"""Bundle an offline Twine24 report reader with Open Field's read-only log methods."""

import json
import os
import re
from pathlib import Path

root = Path(__file__).resolve().parents[1]
of = Path(os.environ.get("OPEN_FIELD", root / "vendor/open-field"))
target = root / "build/v14"
target.mkdir(exist_ok=True)
door = (of / "builder/door.mjs").read_text()
# Use the pinned implementation of the framing, pacing, read and retry
# rules. Omit the installation, file transfer and reboot operations.
door = (
    door[: door.index("  // The identity request, after the pace")]
    + door[
        door.index("  canLogs() {") : door.index(
            "  // The log files of the unit's last three starts"
        )
    ]
    + "}\n"
    + door[
        door.index("export function logContinues") : door.index(
            "export function makeZip("
        )
    ]
)
door = re.sub(r"^export ", "", door, flags=re.MULTILINE)
names = "MessageQueue,DoorClient,CMD,STATUS,checkMessage,checkLogName,logContinues,isOp1PortName,crc32,LOG_MAX_FILES,LOG_MAX_SIZE"
door = "const D = (()=>{\n" + door + "\nreturn {" + names + "};})();"
tables = (root / "build/plaits_tables.h").read_text()


def labels(key, count):
    row = next(line for line in tables.splitlines() if " " + key + "[]" in line)
    words = re.findall(r'"([^"]*)"', row)
    assert len(words) == count
    return json.dumps(words)


source = Path(__file__).parent
text = (source / "reader.html").read_text()
text = text.replace("/*OPEN_FIELD*/", door)
text = text.replace("/*LOGIC*/", (source / "reader.js").read_text())
text = text.replace("/*LICENSE*/", (of / "LICENSE").read_text().strip())
text = text.replace("/*MODELS*/", labels("titles", 24))
text = text.replace("/*MACROS*/", labels("macros", 72))
assert text.count("</script>") == 1 and "async commit(" not in text
(target / "Twine24-Report.html").write_text(text)

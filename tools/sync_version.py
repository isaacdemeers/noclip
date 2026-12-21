"""Synchronise display strings and MIDI identity with VERSION."""
import argparse
import re
from pathlib import Path

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--check", action="store_true")
args = parser.parse_args()
version = (root / "VERSION").read_text().strip()
pattern = r"(?:0|[1-9][0-9]*)"
if not re.fullmatch(rf"{pattern}\.{pattern}\.{pattern}", version) or max(map(int, version.split("."))) > 127:
    parser.error("VERSION must be X.Y.Z with each MIDI byte in 0..127")
for file in ("README.md", "firmware/src/ui.c", "firmware/src/main.c", "web/editor.html", "web/test_web.mjs"):
    path = root / file
    original = path.read_text()
    updated, count = re.subn(r"NOCLIP \d+\.\d+\.\d+", "NOCLIP " + version, original)
    if not count:
        parser.error(f"Missing version in {file}")
    if file == "firmware/src/main.c":
        updated, count = re.subn(r"(?m)^( +)\d+, \d+, \d+, 0, 0xF7};",
                                 lambda m: m[1] + version.replace(".", ", ") + ", 0, 0xF7};", updated)
        if count != 1:
            parser.error("Expected one MIDI identity")
    if original != updated:
        if args.check:
            parser.error(f"{file} differs from VERSION, run python3 tools/sync_version.py")
        path.write_text(updated)

#!/usr/bin/env python3
"""Lint for UI code built on ktechpit-style.

  scripts/ui_lint.py <dir or file>...

Fails on:
  - spacing written as a raw number: setSpacing(6), addSpacing(12), setContentsMargins(8, ...).
    Use the tokens (gap::, pad::, size::) or scaled(px) so the layout follows the text size.
    0 and 1 are allowed.
  - a QDialogButtonBox, whose button order follows the platform: use the sheet's foot.
  - an em dash or en dash anywhere.
"""
import pathlib
import re
import sys

CALL = re.compile(
    r"\b(setSpacing|addSpacing|setContentsMargins|setHorizontalSpacing|setVerticalSpacing|"
    r"setFixedHeight|setFixedWidth|setMinimumHeight|setMinimumWidth)\s*\(")
NUMBER = re.compile(r"(?<![\w.])(\d+)(?![\w.])")
SOURCES = {".cpp", ".h", ".hpp"}
TEXTS = SOURCES | {".md", ".txt", ".cmake", ".py", ".sh", ".svg"}
DASHES = ("\u2014", "\u2013")


def arguments(text, start):
    depth = 1
    i = start
    while i < len(text) and depth:
        if text[i] == "(":
            depth += 1
        elif text[i] == ")":
            depth -= 1
        i += 1
    return text[start:i - 1]


def without_calls(args):
    """Drops what is inside scaled(...) and other calls: only bare numbers count."""
    out = []
    depth = 0
    for ch in args:
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        elif depth == 0:
            out.append(ch)
    return "".join(out)


def lint(path):
    faults = []
    text = path.read_text(encoding="utf-8", errors="replace")
    for number, line in enumerate(text.splitlines(), 1):
        if any(dash in line for dash in DASHES):
            faults.append(f"{path}:{number}: an em dash or en dash")
    if path.suffix not in SOURCES:
        return faults
    for match in CALL.finditer(text):
        line = text.count("\n", 0, match.start()) + 1
        bare = without_calls(arguments(text, match.end()))
        raw = [n for n in NUMBER.findall(bare) if int(n) > 1]
        if raw:
            faults.append(f"{path}:{line}: {match.group(1)} with a raw {', '.join(raw)}: use a token or scaled()")
    for number, line in enumerate(text.splitlines(), 1):
        if "QDialogButtonBox" in line:
            faults.append(f"{path}:{number}: QDialogButtonBox: use the sheet's foot (Cancel, then the main button)")
    return faults


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    faults = []
    count = 0
    for root in argv[1:]:
        root = pathlib.Path(root)
        files = [root] if root.is_file() else sorted(p for p in root.rglob("*") if p.is_file())
        for path in files:
            if path.suffix in TEXTS and path.name != "ui_lint.py":
                count += 1
                faults += lint(path)
    for fault in faults:
        print(fault)
    print(f"{count} files checked, {len(faults)} faults")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

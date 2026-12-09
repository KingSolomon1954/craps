#!/usr/bin/env python3
#
# -----------------------------------------------------------------
#
# Generates the third-party notices file shipped in the release tarball
# from the published licenses pages, so the texts are kept in one place.
#
# Reads docs/src/licenses/licenses.rst for the order and the groups, and
# the page of each component for its text. Components in the groups named
# on the command line are included, all others (the build and test tools)
# are left out.
#
# usage: gen-notices.py LICENSES_DIR VERSION OUTPUT [GROUP ...]
#
# The default groups are "In the Game" and "In the Static Linux Edition".
#
# -----------------------------------------------------------------

import os
import re
import sys

DEFAULT_GROUPS = ["In the Game", "In the Static Linux Edition"]
RULE = "=" * 72


def die(msg):
    sys.stderr.write("gen-notices: %s\n" % msg)
    sys.exit(1)


def parse_index(path):
    """Returns [(group, [(label, page)...])...] in file order."""
    groups = []
    lines = open(path, encoding="utf-8").read().split("\n")
    i = 0
    while i < len(lines):
        # A section title is a line followed by a line of '=' signs.
        if (i + 1 < len(lines) and lines[i].strip()
                and re.fullmatch(r"=+", lines[i + 1].strip() or "x")):
            groups.append((lines[i].strip(), []))
            i += 2
            continue
        m = re.match(r"\*\s+:doc:`(.+?)<(.+?)>`", lines[i])
        if m and groups:
            groups[-1][1].append((m.group(1).strip(), m.group(2).strip()))
        i += 1
    return groups


def page_text(path):
    """The page body as plain text, without rst page markup."""
    lines = open(path, encoding="utf-8").read().split("\n")
    out = []
    i = 0
    while i < len(lines):
        ln = lines[i]
        if ln.strip() == ":orphan:":
            i += 1
            continue
        out.append(ln.rstrip())
        i += 1
    # Drop the title and its underline, the notice has its own heading.
    while out and not out[0].strip():
        out.pop(0)
    if len(out) >= 2 and re.fullmatch(r"[=\-~^*#]+", out[1].strip() or "x"):
        out = out[2:]
    while out and not out[0].strip():
        out.pop(0)
    while out and not out[-1].strip():
        out.pop()
    return "\n".join(out)


def main(argv):
    if len(argv) < 4:
        die("usage: gen-notices.py LICENSES_DIR VERSION OUTPUT [GROUP ...]")
    lic_dir, version, output = argv[1], argv[2], argv[3]
    wanted = argv[4:] or DEFAULT_GROUPS

    groups = parse_index(os.path.join(lic_dir, "licenses.rst"))
    if not groups:
        die("no groups found in licenses.rst")
    names = [g for g, _ in groups]
    for w in wanted:
        if w not in names:
            die("group \"%s\" not found, have: %s" % (w, ", ".join(names)))

    parts = [
        "THIRD-PARTY NOTICES",
        "",
        "Royal Craps %s contains the following third-party software." % version,
        "Royal Craps itself is licensed under the MIT License, see LICENSE.",
        "",
    ]
    count = 0
    for group, items in groups:
        if group not in wanted:
            continue
        for label, page in items:
            f = os.path.join(lic_dir, page + ".rst")
            if not os.path.isfile(f):
                die("page for \"%s\" is missing: %s" % (label, f))
            parts += [RULE, label, RULE, "", page_text(f), ""]
            count += 1
    if count == 0:
        die("nothing to write")

    text = "\n".join(parts).rstrip() + "\n"
    with open(output, "w", encoding="utf-8") as fh:
        fh.write(text)
    print("gen-notices: %d components written to %s" % (count, output))


main(sys.argv)

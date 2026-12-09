#!/usr/bin/env python3
#
# -----------------------------------------------------------------
#
# The curated changelog, etc/changelog.md. See ReleaseProcessSpec.md
# section 10. The owner writes entries under "## Unreleased" as work goes
# in. A release turns that section into "## X.Y.Z (YYYY-MM-DD)".
#
#   changelog.py check FILE
#       Exit 0 when the Unreleased section has at least one entry.
#   changelog.py roll FILE VERSION DATE
#       Renames Unreleased to "VERSION (DATE)" and adds an empty
#       Unreleased above it. Changes FILE. Refuses an empty Unreleased and
#       a version that already has a section.
#   changelog.py notes FILE [VERSION]
#       Prints the text of a section, without its heading. Default is the
#       Unreleased section.
#
# An entry is any line in the section that is not blank and not a "###"
# sub heading or an HTML comment.
#
# Python standard library only.
#
# -----------------------------------------------------------------

import re
import sys

HEAD = re.compile(r"^## (.*?)\s*$")


def split(text):
    """Returns (preamble, [(title, body_lines)]). A section starts at a
    line beginning "## " and runs to the next one."""
    lines = text.split("\n")
    pre, secs, cur = [], [], None
    for ln in lines:
        m = HEAD.match(ln)
        if m:
            cur = (m.group(1), [])
            secs.append(cur)
        elif cur is None:
            pre.append(ln)
        else:
            cur[1].append(ln)
    return pre, secs


def entries(body):
    out, in_comment = [], False
    for ln in body:
        s = ln.strip()
        if in_comment:
            in_comment = "-->" not in s
            continue
        if s.startswith("<!--"):
            in_comment = "-->" not in s
            continue
        if s and not s.startswith("###"):
            out.append(s)
    return out


def is_unreleased(title):
    return title.strip().lower() == "unreleased"


def find(secs, version):
    for t, b in secs:
        if version is None:
            if is_unreleased(t):
                return b
        elif t == version or t.startswith(version + " "):
            return b
    return None


def read(path):
    with open(path, encoding="utf-8") as f:
        return f.read()


def trimmed(body):
    b = list(body)
    while b and not b[0].strip():
        b.pop(0)
    while b and not b[-1].strip():
        b.pop()
    return "\n".join(b)


def main():
    a = sys.argv[1:]
    if len(a) < 2:
        sys.exit(__doc__)
    cmd, path = a[0], a[1]
    text = read(path)
    pre, secs = split(text)

    if cmd == "check":
        body = find(secs, None)
        if body is None:
            sys.exit("changelog: no \"## Unreleased\" section in %s" % path)
        if not entries(body):
            sys.exit("changelog: the Unreleased section of %s is empty. "
                     "Describe what changed for players." % path)
        return

    if cmd == "notes":
        version = a[2] if len(a) > 2 else None
        body = find(secs, version)
        if body is None:
            sys.exit("changelog: no section for %s" % (version or "Unreleased"))
        print(trimmed(body))
        return

    if cmd == "roll":
        if len(a) != 4:
            sys.exit("usage: changelog.py roll FILE VERSION DATE")
        version, date = a[2], a[3]
        body = find(secs, None)
        if body is None:
            sys.exit("changelog: no \"## Unreleased\" section in %s" % path)
        if not entries(body):
            sys.exit("changelog: the Unreleased section is empty, nothing to release")
        if find(secs, version) is not None:
            sys.exit("changelog: %s already has a section" % version)
        out = []
        for t, b in secs:
            if is_unreleased(t):
                out += ["## Unreleased", "", "## %s (%s)" % (version, date)]
            else:
                out += ["## " + t]
            out += b
        new = "\n".join(pre + out)
        if not new.endswith("\n"):
            new += "\n"
        with open(path, "w", encoding="utf-8") as f:
            f.write(new)
        return

    sys.exit(__doc__)


main()

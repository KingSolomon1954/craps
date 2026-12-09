#!/usr/bin/env python3
#
# -----------------------------------------------------------------
#
# Keeps the version list of the published docs (the root of the
# gh-pages branch): versions.json and the index.html built from it.
#
# usage: docs-versions.py ROOT VERSION [--date YYYY-MM-DD] [--replace]
#
#   ROOT      the gh-pages working tree
#   VERSION   X.Y.Z or X.Y.Z-prerelease, no leading "v"
#
# Adds VERSION to ROOT/versions.json (a version already there is an error
# unless --replace), rewrites ROOT/index.html, and prints on stdout the
# version that "latest/" must now hold: the highest stable version, by
# semantic version precedence, not by date. A pre-release never becomes
# latest, and neither does an older patch published after a newer one.
# When there is no stable version yet, nothing is printed.
#
# Python standard library only.
#
# -----------------------------------------------------------------

import argparse
import datetime
import html
import json
import os
import re
import sys

SEMVER = re.compile(r"^(\d+)\.(\d+)\.(\d+)(?:-([0-9A-Za-z.-]+))?$")
SITE_TITLE = "Royal Craps Documentation"


def parse(v):
    m = SEMVER.match(v)
    if not m:
        raise ValueError("not a version: %r" % v)
    return int(m[1]), int(m[2]), int(m[3]), m[4]


def sort_key(v):
    """Semantic version precedence. A pre-release sorts below its release,
    numeric identifiers sort below alphanumeric ones."""
    major, minor, patch, pre = parse(v)
    if pre is None:
        return (major, minor, patch, 1, ())
    ids = tuple((0, int(i), "") if i.isdigit() else (1, 0, i)
                for i in pre.split("."))
    return (major, minor, patch, 0, ids)


def is_pre(v):
    return parse(v)[3] is not None


def newest_stable(entries):
    stable = [e["version"] for e in entries if not e["prerelease"]]
    return max(stable, key=sort_key) if stable else None


def render(entries, latest):
    rows = []
    for e in sorted(entries, key=lambda e: sort_key(e["version"]), reverse=True):
        v = e["version"]
        notes = []
        if v == latest:
            notes.append("latest")
        if e["prerelease"]:
            notes.append("pre-release")
        rows.append(
            '      <tr><td><a href="v%s/">%s</a></td><td>%s</td><td>%s</td></tr>'
            % (html.escape(v), html.escape(v), html.escape(e["date"]),
               html.escape(", ".join(notes))))
    latest_link = ('<p><a href="latest/">Documentation of the latest release'
                   ' (%s)</a></p>' % html.escape(latest)) if latest else \
                  "<p>No stable release has been published yet.</p>"
    return """<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>%(title)s</title>
  <style>
    body { font-family: sans-serif; max-width: 40rem; margin: 3rem auto; padding: 0 1rem; color: #222; }
    table { border-collapse: collapse; width: 100%%; }
    th, td { text-align: left; padding: .4rem .8rem; border-bottom: 1px solid #ddd; }
    th { border-bottom: 2px solid #999; }
  </style>
</head>
<body>
  <h1>%(title)s</h1>
  %(latest)s
  <h2>All versions</h2>
  <table>
    <thead><tr><th>Version</th><th>Published</th><th></th></tr></thead>
    <tbody>
%(rows)s
    </tbody>
  </table>
</body>
</html>
""" % {"title": SITE_TITLE, "latest": latest_link, "rows": "\n".join(rows)}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root")
    ap.add_argument("version")
    ap.add_argument("--date")
    ap.add_argument("--replace", action="store_true")
    a = ap.parse_args()

    try:
        parse(a.version)
    except ValueError as e:
        sys.exit("docs-versions: %s" % e)
    date = a.date or datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d")

    path = os.path.join(a.root, "versions.json")
    entries = []
    if os.path.exists(path):
        with open(path) as f:
            entries = json.load(f)["versions"]

    have = [e for e in entries if e["version"] == a.version]
    if have and not a.replace:
        sys.exit("docs-versions: %s is already in versions.json" % a.version)
    entries = [e for e in entries if e["version"] != a.version]
    entries.append({"version": a.version, "prerelease": is_pre(a.version),
                    "date": have[0]["date"] if have else date,
                    "path": "v%s/" % a.version})
    entries.sort(key=lambda e: sort_key(e["version"]), reverse=True)

    latest = newest_stable(entries)
    with open(path, "w") as f:
        json.dump({"latest": latest, "versions": entries}, f, indent=2)
        f.write("\n")
    with open(os.path.join(a.root, "index.html"), "w") as f:
        f.write(render(entries, latest))
    if latest:
        print(latest)


main()

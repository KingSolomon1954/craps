#!/usr/bin/env bash
#
# -----------------------------------------------------------------
#
# Tests of the release helper scripts: bump-version.bash and
# changelog.py. Needs only bash and python3. Run by "make
# release-test-scripts" and at the start of every release.
#
# -----------------------------------------------------------------

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
BUMP=$SCRIPT_DIR/bump-version.bash
CHLOG=$SCRIPT_DIR/changelog.py
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT

nFail=0 nPass=0
ok()   { nPass=$((nPass+1)); }
bad()  { nFail=$((nFail+1)); echo "  FAIL  $*"; }

# bumps NOW LEVEL PRE EXPECT   ("-" as EXPECT means the bump must be refused)
bumps()
{
    local now=$1 level=$2 pre=$3 want=$4 got rc
    echo "$now" > "$T/v"
    got=$("$BUMP" "$level" "$pre" "$T/v" 2> /dev/null); rc=$?
    if [[ $want == - ]]; then
        if [[ $rc -ne 0 && $(cat "$T/v") == "$now" ]]; then ok
        else bad "$now $level \"$pre\" should be refused (rc=$rc, file=$(cat "$T/v"))"; fi
    else
        if [[ $rc -eq 0 && $got == "$want" && $(cat "$T/v") == "$want" ]]; then ok
        else bad "$now $level \"$pre\" gave \"$got\" rc=$rc, expected $want"; fi
    fi
}

echo "bump-version.bash"
# The table of the spec
bumps 0.1.0      major  rc.1  1.0.0-rc.1
bumps 1.0.0-rc.1 same   rc.2  1.0.0-rc.2
bumps 1.0.0-rc.2 same   ""    1.0.0
bumps 1.0.0      minor  ""    1.1.0
bumps 1.1.0      patch  ""    1.1.1
# More
bumps 1.1.0      patch  rc.1  1.1.1-rc.1
bumps 1.2.3      minor  beta.2 1.3.0-beta.2
bumps 1.2.3      major  ""    2.0.0
bumps 0.9.9      patch  ""    0.9.10
bumps 1.0.0-rc.9 same   rc.10 1.0.0-rc.10
# Refused
bumps 1.0.0      same   rc.1  -          # same needs a pre-release
bumps 1.0.0      same   ""    -
bumps 1.0.0-rc.1 patch  ""    -          # finish the pre-release first
bumps 1.0.0-rc.1 major  rc.2  -
bumps 1.0.0-rc.1 same   rc.1  -          # nothing changes
bumps 1.0.0      patch  rc.01 -          # leading zero
bumps 1.0.0      patch  rc..1 -
bumps 1.0.0      patch  .rc   -
bumps 1.0.0      patch  "rc 1" -
bumps 1.0.0      huge   ""    -
bumps 1.0        patch  ""    -
bumps v1.0.0     patch  ""    -
bumps ""         patch  ""    -
"$BUMP" patch "" "$T/nonexistent" > /dev/null 2>&1 && bad "missing file accepted" || ok
"$BUMP" patch > /dev/null 2>&1 && bad "missing arguments accepted" || ok

echo "changelog.py"
cat > "$T/c.md" <<'EOT'
# Changelog

Intro text.

## Unreleased

### Added
- New thing.
- Another thing.

## 1.0.0 (2026-01-01)

### Added
- Old thing.
EOT
"$CHLOG" check "$T/c.md" && ok || bad "check should pass with entries"

notes=$("$CHLOG" notes "$T/c.md")
[[ $notes == $'### Added\n- New thing.\n- Another thing.' ]] && ok || bad "notes of Unreleased: [$notes]"
notes=$("$CHLOG" notes "$T/c.md" 1.0.0)
[[ $notes == $'### Added\n- Old thing.' ]] && ok || bad "notes of 1.0.0: [$notes]"
"$CHLOG" notes "$T/c.md" 9.9.9 > /dev/null 2>&1 && bad "notes of a missing version" || ok

cp "$T/c.md" "$T/r.md"
"$CHLOG" roll "$T/r.md" 1.1.0 2026-02-02 && ok || bad "roll failed"
want=$'# Changelog\n\nIntro text.\n\n## Unreleased\n\n## 1.1.0 (2026-02-02)\n\n### Added\n- New thing.\n- Another thing.\n\n## 1.0.0 (2026-01-01)\n\n### Added\n- Old thing.'
[[ $(cat "$T/r.md") == "$want" ]] && ok || { bad "roll result:"; cat "$T/r.md"; }
"$CHLOG" check "$T/r.md" > /dev/null 2>&1 && bad "check passed on the fresh empty Unreleased" || ok
"$CHLOG" roll "$T/r.md" 1.2.0 2026-03-03 > /dev/null 2>&1 && bad "rolled an empty Unreleased" || ok
notes=$("$CHLOG" notes "$T/r.md" 1.1.0)
[[ $notes == $'### Added\n- New thing.\n- Another thing.' ]] && ok || bad "notes after roll: [$notes]"

cp "$T/c.md" "$T/d.md"
"$CHLOG" roll "$T/d.md" 1.0.0 2026-02-02 > /dev/null 2>&1 && bad "rolled onto an existing version" || ok

# Only a comment or a sub heading is not an entry.
printf '# C\n\n## Unreleased\n\n### Added\n<!-- todo\n- not real\n-->\n\n## 1.0.0 (2026-01-01)\n- x\n' > "$T/e.md"
"$CHLOG" check "$T/e.md" > /dev/null 2>&1 && bad "comment counted as an entry" || ok
printf '# C\n\n## 1.0.0 (2026-01-01)\n- x\n' > "$T/f.md"
"$CHLOG" check "$T/f.md" > /dev/null 2>&1 && bad "no Unreleased section accepted" || ok

# The real changelog of the repository must be usable.
REPO=$(cd "$SCRIPT_DIR/../.." && pwd)
if [[ -f $REPO/etc/changelog.md ]]; then
    "$CHLOG" notes "$REPO/etc/changelog.md" > /dev/null 2>&1 && ok || bad "etc/changelog.md has no Unreleased section"
fi

echo
echo "$nPass passed, $nFail failed"
[[ $nFail -eq 0 ]]

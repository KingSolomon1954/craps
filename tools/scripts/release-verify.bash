#!/usr/bin/env bash
#
# -----------------------------------------------------------------
#
# Verifies a finished release tarball the way a player would meet it.
# Nothing here trusts the build tree: the tarball is unpacked outside
# it, with an empty environment, and played from there.
#
# usage: release-verify.bash TARBALL
#
# Environment:
#   EXPECT_VERSION   the version the binary must report. Default: the
#                    contents of the tarball's own "version" file. The
#                    release pipeline sets it to the tag without the "v".
#   CNTR_TECH        podman or docker, for the other-distribution runs
#   VERIFY_DISTROS   space separated images to repeat the version and smoke
#                    runs in. Empty skips them.
#   VERIFY_TERMS     TERM values tried in each image
#                    (default: xterm-256color xterm linux)
#   KEEP=1           keep the temporary directory and say where it is
#
# Exit status is 0 when nothing FAILED. See ReleaseProcessSpec.md section 9.
#
# -----------------------------------------------------------------

set -uo pipefail

TARBALL=${1:?usage: release-verify.bash TARBALL}
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
SMOKE="$SCRIPT_DIR/smoke-run.py"
CNTR_TECH=${CNTR_TECH:-$(command -v podman || command -v docker || true)}
VERIFY_DISTROS=${VERIFY_DISTROS-}
VERIFY_TERMS=${VERIFY_TERMS:-"xterm-256color xterm linux"}

nFail=0
pass() { printf '  PASS  %s\n' "$*"; }
fail() { printf '  FAIL  %s\n' "$*"; nFail=$((nFail+1)); }
warn() { printf '  WARN  %s\n' "$*"; }
skip() { printf '  SKIP  %s\n' "$*"; }

[[ -f $TARBALL ]] || { echo "No such file: $TARBALL" >&2; exit 2; }
TARBALL=$(cd "$(dirname "$TARBALL")" && pwd)/$(basename "$TARBALL")
TARDIR=$(dirname "$TARBALL")
base=$(basename "$TARBALL")
TOP=${base%-linux-x86_64.tar.gz}
[[ $TOP != "$base" ]] || { echo "Unexpected file name: $base" >&2; exit 2; }

W=$(mktemp -d "${TMPDIR:-/tmp}/royalcraps-verify.XXXXXX")
cleanup() { if [[ -n ${KEEP:-} ]]; then echo "Kept: $W"; else rm -rf "$W"; fi; }
trap cleanup EXIT

R=$W/$TOP        # the unpacked tarball

# -----------------------------------------------------------------

echo "1. Checksum"
if [[ -f $TARDIR/SHA256SUMS ]]; then
    if ( cd "$TARDIR" && sha256sum --check --status SHA256SUMS ); then
        pass "SHA256SUMS matches $base"
    else
        fail "SHA256SUMS does not match $base"
    fi
else
    fail "no SHA256SUMS next to the tarball"
fi

# -----------------------------------------------------------------

echo "2. Unpack"
if tar -xzf "$TARBALL" -C "$W"; then
    pass "unpacked into a temporary directory outside the build tree"
else
    fail "could not unpack"
    exit 1
fi
tops=$(ls -A "$W" | wc -l)
if [[ $tops -eq 1 && -d $R ]]; then pass "one top directory, $TOP"
else fail "expected exactly one top directory named $TOP"; exit 1; fi

# -----------------------------------------------------------------

echo "3. Layout"
required=(
    bin/royalcraps
    LICENSE version install.sh uninstall.sh
    share/royalcraps/config/sys-config.yaml
    share/royalcraps/config/default-config.yaml
    share/royalcraps/players/players.yaml
    share/royalcraps/tables/tables.yaml
    share/doc/royalcraps/Readme.md
    share/doc/royalcraps/changelog.md
    share/doc/royalcraps/LICENSE
    share/doc/royalcraps/THIRD-PARTY-NOTICES.txt
)
for f in "${required[@]}"; do
    [[ -f $R/$f ]] || fail "missing: $f"
done
for f in bin/royalcraps install.sh uninstall.sh; do
    [[ -x $R/$f ]] || fail "not executable: $f"
done

allowed='^(bin/royalcraps|LICENSE|version|install\.sh|uninstall\.sh|share/royalcraps/(config|players|tables)/[A-Za-z0-9_.-]+\.yaml|share/doc/royalcraps/(Readme\.md|changelog\.md|LICENSE|THIRD-PARTY-NOTICES\.txt))$'
unexpected=$(cd "$R" && find . -type f | sed 's|^\./||' | grep -Ev "$allowed" || true)
if [[ -n $unexpected ]]; then
    fail "unexpected files in the tarball:"
    echo "$unexpected" | sed 's/^/          /'
fi
badOwner=$(tar --numeric-owner -tvzf "$TARBALL" | awk '$2 != "0/0"' | head -3)
[[ -z $badOwner ]] || fail "files not owned by 0/0: $badOwner"
[[ -s $R/share/doc/royalcraps/THIRD-PARTY-NOTICES.txt ]] || fail "notices file is empty"
if grep -q "/craps/latest/\|%2Fcraps%2Flatest%2F" "$R/share/doc/royalcraps/Readme.md"; then
    fail "the packaged Readme still links to latest/ docs"
elif ! grep -q "/craps/v$(cat "$R/version")/" "$R/share/doc/royalcraps/Readme.md"; then
    fail "the packaged Readme does not link to this version's docs"
fi
cmp -s "$R/LICENSE" "$R/share/doc/royalcraps/LICENSE" || fail "the two LICENSE files differ"
if [[ $nFail -eq 0 ]]; then pass "layout is as specified, nothing unexpected"; fi

# -----------------------------------------------------------------

echo "4. The binary is static"
BIN=$R/bin/royalcraps
if file "$BIN" | grep -Eq "statically linked|static-pie linked"; then pass "file: statically linked"
else fail "file does not say statically linked: $(file "$BIN")"; fi
if command -v readelf > /dev/null; then
    if readelf -lW "$BIN" | grep -q INTERP; then fail "has a program interpreter"
    else pass "readelf: no program interpreter"; fi
    if readelf -dW "$BIN" 2> /dev/null | grep -q NEEDED; then fail "has NEEDED libraries"
    else pass "readelf: no NEEDED libraries"; fi
else
    skip "readelf not installed"
fi
if command -v ldd > /dev/null; then
    lddOut=$(ldd "$BIN" 2>&1 || true)   # ldd exits 1 for a static file
    if grep -Eqi "not a dynamic executable|statically linked" <<< "$lddOut"; then pass "ldd: not a dynamic executable"
    else fail "ldd does not call it static: $(head -2 <<< "$lddOut")"; fi
fi

# -----------------------------------------------------------------

echo "5. Version"
expect=${EXPECT_VERSION:-$(cat "$R/version")}
fileVersion=$(cat "$R/version")
[[ $fileVersion == "$expect" ]] || fail "version file says $fileVersion, expected $expect"
got=$(env -i "$BIN" --version 2>&1 | sed 's/\x1b\[[0-9;]*m//g' | head -1)
if [[ $got == "Royal Craps v$expect" ]]; then pass "--version: $got"
else fail "--version says \"$got\", expected \"Royal Craps v$expect\""; fi
if [[ $TOP == "RoyalCraps-$expect" ]]; then pass "file name matches the version"
else fail "file name $TOP does not match version $expect"; fi

# -----------------------------------------------------------------

# Plays one smoke run with a fresh HOME. $1 = label, $2 = binary,
# $3 = TERM. Checks that the game seeded and saved its user area.
smoke()
{
    local label=$1 bin=$2 term=${3:-xterm-256color}
    local h=$W/home-$RANDOM
    mkdir -p "$h"
    if python3 "$SMOKE" --home "$h" --term "$term" -- "$bin" > "$W/smoke.out" 2>&1; then
        pass "$label: reached the table, rolled, quit cleanly (TERM=$term)"
    else
        fail "$label: smoke run failed (TERM=$term)"
        sed 's/^/          /' "$W/smoke.out"
        return
    fi
    [[ -d $h/.config/royalcraps || -d $h/.local/share/royalcraps ]] \
                                              || warn "$label: no user config or data area was created"
    [[ -f $h/.local/state/royalcraps/state.yaml ]] || fail "$label: state.yaml was not saved"
    [[ -f $h/.local/state/royalcraps/royalcraps.log ]] || fail "$label: no log file written"
}

echo "6. Play from the unpacked folder"
if command -v python3 > /dev/null; then
    smoke "unpacked" "$BIN" xterm-256color
else
    skip "python3 not installed"
fi

echo "7. Install, play, uninstall"
if "$R/install.sh" --prefix "$W/inst" > "$W/install.out" 2>&1; then
    pass "install.sh --prefix worked"
    [[ -x $W/inst/bin/royalcraps ]] || fail "installed binary missing"
    if command -v python3 > /dev/null; then
        smoke "installed" "$W/inst/bin/royalcraps" xterm-256color
    fi
    if "$R/uninstall.sh" --prefix "$W/inst" > "$W/uninstall.out" 2>&1; then
        left=$(find "$W/inst" -type f | head -3)
        [[ -z $left ]] && pass "uninstall.sh removed every installed file" \
                       || fail "files left after uninstall: $left"
    else
        fail "uninstall.sh failed"; cat "$W/uninstall.out"
    fi
else
    fail "install.sh failed"; cat "$W/install.out"
fi

# -----------------------------------------------------------------

echo "8. Other distributions"
if [[ -z $VERIFY_DISTROS ]]; then
    skip "VERIFY_DISTROS is empty"
elif [[ -z $CNTR_TECH ]]; then
    skip "no podman or docker"
else
    for img in $VERIFY_DISTROS; do
        # Pull first, quietly. A pull inside "run" prints its progress on the
        # same stream as the version, and a runner starts with no images.
        if ! $CNTR_TECH pull --quiet "$img" > /dev/null 2> "$W/pull.err"; then
            fail "$img: cannot pull the image: $(tail -1 "$W/pull.err")"
            continue
        fi
        got=$($CNTR_TECH run --rm --pull=never --volume "$R":/rc:ro "$img" /rc/bin/royalcraps --version 2>&1 \
              | sed 's/\x1b\[[0-9;]*m//g' | head -1)
        if [[ $got == "Royal Craps v$expect" ]]; then pass "$img: $got"
        else fail "$img: --version said \"$got\""; continue; fi
        for t in $VERIFY_TERMS; do
            h=$W/home-$RANDOM; mkdir -p "$h"
            if python3 "$SMOKE" --inherit-env --term "$t" -- \
                $CNTR_TECH run --rm --pull=never -it -e TERM="$t" -e LANG=C.UTF-8 -e HOME=/tmp/rc-home \
                --volume "$R":/rc:ro "$img" /rc/bin/royalcraps > "$W/smoke.out" 2>&1; then
                pass "$img: smoke run (TERM=$t)"
            else
                fail "$img: smoke run failed (TERM=$t)"
                sed 's/^/          /' "$W/smoke.out"
            fi
        done
    done
fi

echo
if [[ $nFail -gt 0 ]]; then
    echo "NOT VERIFIED: $nFail failure(s)"
    exit 1
fi
echo "VERIFIED: $base"
exit 0

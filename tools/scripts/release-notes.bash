#!/usr/bin/env bash
#
# -----------------------------------------------------------------
#
# Writes the release notes, and for a final release rolls the changelog.
# See ReleaseProcessSpec.md section 10.
#
# usage: release-notes.bash REPO VERSION OUTFILE
#
#   REPO      the repository folder
#   VERSION   the new version, as already written in the version file
#   OUTFILE   where the notes go, _build/release/notes.md
#
# Final release (1.2.0): etc/changelog.md is changed. Unreleased becomes
#   "## 1.2.0 (date)" and an empty Unreleased is added above it. The notes
#   are that section.
# Pre-release (1.2.0-rc.1): etc/changelog.md is left alone. The notes are the
#   Unreleased section, under a line saying it is a pre-release.
#
# Both end with how to check and install the tarball and where the docs are.
#
# Environment:
#   RELEASE_DATE        YYYY-MM-DD for the changelog. Default: today, UTC.
#   GITHUB_REPOSITORY   owner/name for the attestation command.
#                       Default: KingSolomon1954/craps
#
# -----------------------------------------------------------------

set -euo pipefail

REPO=${1:?usage: release-notes.bash REPO VERSION OUTFILE}
VERSION=${2:?}
OUT=${3:?}
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
CHLOG=$REPO/etc/changelog.md
SLUG=${GITHUB_REPOSITORY:-KingSolomon1954/craps}
DATE=${RELEASE_DATE:-$(date -u +%Y-%m-%d)}
SITE=https://kingsolomon1954.github.io/craps

[[ $VERSION =~ ^[0-9]+\.[0-9]+\.[0-9]+(-[0-9A-Za-z.-]+)?$ ]] || { echo "bad version: $VERSION" >&2; exit 1; }
TARBALL=RoyalCraps-$VERSION-linux-x86_64.tar.gz

python3 "$SCRIPT_DIR/changelog.py" check "$CHLOG"

mkdir -p "$(dirname "$OUT")"
{
    if [[ $VERSION == *-* ]]; then
        echo "**Pre-release of ${VERSION%%-*}, for testing. Not for general use.**"
        echo
        python3 "$SCRIPT_DIR/changelog.py" notes "$CHLOG"
    else
        python3 "$SCRIPT_DIR/changelog.py" roll "$CHLOG" "$VERSION" "$DATE"
        python3 "$SCRIPT_DIR/changelog.py" notes "$CHLOG" "$VERSION"
    fi
    cat <<EOT

## Install

Download \`$TARBALL\` and \`SHA256SUMS\` from the assets below, then:

\`\`\`bash
sha256sum --check --ignore-missing SHA256SUMS
tar xzf $TARBALL
cd RoyalCraps-$VERSION
./bin/royalcraps               # play right from the folder, or
./install.sh                   # install: /usr/local as root, otherwise ~/.local
\`\`\`

The game is one static program and needs nothing else on the system.
\`./install.sh --prefix DIR\` installs elsewhere, and \`./uninstall.sh\` removes it.

To check that GitHub built this tarball from this repository:

\`\`\`bash
gh attestation verify $TARBALL --repo $SLUG
\`\`\`

Documentation for this version: $SITE/v$VERSION/
EOT
} > "$OUT"

echo "Release notes written to $OUT"

#!/usr/bin/env bash
#
# -----------------------------------------------------------------
#
# Assembles the release tarball from the static build tree, and writes
# its checksum file. Builds nothing and changes nothing in the repo.
#
# $1 - static tree       _build/release/static   (bin/ and share/ from
#                        "cmake --install", made by release-build-static)
# $2 - output directory  _build/release
# $3 - repo directory
# $4 - project name      RoyalCraps
#
# Environment:
#   SOURCE_DATE_EPOCH   file time stamp inside the tarball. Default: the
#                       time of the last commit, so the same commit gives
#                       the same tarball bytes.
#
# Result in the output directory:
#   RoyalCraps-X.Y.Z-linux-x86_64.tar.gz
#   SHA256SUMS
#
# See ReleaseProcessSpec.md section 7.
#
# -----------------------------------------------------------------

set -euo pipefail

STATIC=$1
OUT=$2
REPO=$3
PROJ=$4

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
VERSION=$(cat "$REPO/version")
TOP=$PROJ-$VERSION
TARBALL=$TOP-linux-x86_64.tar.gz
STAGE=$OUT/stage

[ -x "$STATIC/bin/royalcraps" ] || {
    echo "No static build in $STATIC. Run: make release-build-static" >&2; exit 1; }
[[ $VERSION =~ ^[0-9]+\.[0-9]+\.[0-9]+(-[0-9A-Za-z.-]+)?$ ]] || {
    echo "Bad version in the version file: \"$VERSION\"" >&2; exit 1; }

if [ -z "${SOURCE_DATE_EPOCH:-}" ]; then
    SOURCE_DATE_EPOCH=$(git -C "$REPO" -c safe.directory="$REPO" log -1 --pretty=%ct)
fi

echo "== Staging $TOP"
rm -rf "$STAGE"
mkdir -p "$STAGE/$TOP"
cp -R "$STATIC/bin"   "$STAGE/$TOP/bin"
cp -R "$STATIC/share" "$STAGE/$TOP/share"

cp "$REPO/etc/License"              "$STAGE/$TOP/LICENSE"
cp "$REPO/version"                  "$STAGE/$TOP/version"
cp "$REPO/tools/release/install.sh"   "$STAGE/$TOP/install.sh"
cp "$REPO/tools/release/uninstall.sh" "$STAGE/$TOP/uninstall.sh"

# The packaged Readme links to the docs of this version. The Readme in the
# repository links to latest/, which is right for GitHub's front page.
echo "== Readme links to v$VERSION docs"
sed -i -e "s|/craps/latest/|/craps/v$VERSION/|g" \
       -e "s|%2Fcraps%2Flatest%2F|%2Fcraps%2Fv$VERSION%2F|g" \
    "$STAGE/$TOP/share/doc/royalcraps/Readme.md"
grep -q "/craps/v$VERSION/" "$STAGE/$TOP/share/doc/royalcraps/Readme.md" || {
    echo "Readme has no documentation links to rewrite" >&2; exit 1; }

echo "== Third-party notices"
mkdir -p "$STAGE/$TOP/share/doc/royalcraps"
python3 "$SCRIPT_DIR/gen-notices.py" "$REPO/docs/src/licenses" "$VERSION" \
    "$STAGE/$TOP/share/doc/royalcraps/THIRD-PARTY-NOTICES.txt"

# Same permissions whoever builds it.
find "$STAGE/$TOP" -type d -exec chmod 755 {} +
find "$STAGE/$TOP" -type f -exec chmod 644 {} +
chmod 755 "$STAGE/$TOP/bin/royalcraps" "$STAGE/$TOP/install.sh" \
          "$STAGE/$TOP/uninstall.sh"

echo "== Creating $TARBALL"
rm -f "$OUT/$TARBALL" "$OUT/SHA256SUMS"
tar --sort=name --owner=0 --group=0 --numeric-owner \
    --mtime="@$SOURCE_DATE_EPOCH" --format=gnu \
    -C "$STAGE" -cf - "$TOP" | gzip -n -9 > "$OUT/$TARBALL"

( cd "$OUT" && sha256sum "$TARBALL" > SHA256SUMS )

echo
ls -l "$OUT/$TARBALL"
cat "$OUT/SHA256SUMS"

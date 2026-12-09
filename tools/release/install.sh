#!/bin/sh
#
# Installs Royal Craps from this unpacked folder.
#
#   ./install.sh                  as root: /usr/local   otherwise: ~/.local
#   ./install.sh --prefix DIR     into DIR
#
# You do not have to install. ./bin/royalcraps runs straight from this
# folder. Installing only puts the game on a path of your choosing.
#
# Nothing is put in your own game areas (~/.config/royalcraps,
# ~/.local/share/royalcraps, ~/.local/state/royalcraps). The game creates
# those the first time it runs. uninstall.sh undoes this script.

set -eu

here=$(cd "$(dirname "$0")" && pwd)
prefix=

while [ $# -gt 0 ]; do
    case "$1" in
        --prefix)   [ $# -ge 2 ] || { echo "--prefix needs a directory" >&2; exit 2; }
                    prefix=$2; shift 2 ;;
        --prefix=*) prefix=${1#--prefix=}; shift ;;
        -h|--help)  sed -n '3,14p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *)          echo "Unknown option: $1 (try --help)" >&2; exit 2 ;;
    esac
done

if [ -z "$prefix" ]; then
    if [ "$(id -u)" -eq 0 ]; then prefix=/usr/local; else prefix=$HOME/.local; fi
fi

[ -x "$here/bin/royalcraps" ] || { echo "Run this from the unpacked Royal Craps folder." >&2; exit 1; }

# Make the prefix absolute without requiring that it exists yet.
case "$prefix" in /*) ;; *) prefix=$(pwd)/$prefix ;; esac

manifest=$prefix/share/doc/royalcraps/install-manifest.txt
echo "Installing Royal Craps into $prefix"

mkdir -p "$prefix/bin" "$prefix/share/royalcraps" "$prefix/share/doc/royalcraps"

# Everything below bin/ and share/ in this folder, one file per line.
( cd "$here" && find bin share -type f | sort ) > "$here/.files.$$"

while IFS= read -r f; do
    mkdir -p "$prefix/$(dirname "$f")"
    cp "$here/$f" "$prefix/$f"
    case "$f" in
        bin/*) chmod 755 "$prefix/$f" ;;
        *)     chmod 644 "$prefix/$f" ;;
    esac
done < "$here/.files.$$"

{ cat "$here/.files.$$"; echo "share/doc/royalcraps/install-manifest.txt"; } > "$manifest"
rm -f "$here/.files.$$"

echo "Installed. Run it with:  $prefix/bin/royalcraps"
case ":$PATH:" in
    *":$prefix/bin:"*) ;;
    *) echo "Note: $prefix/bin is not on your PATH." ;;
esac

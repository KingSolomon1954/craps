#!/bin/sh
#
# Removes what install.sh put in.
#
#   ./uninstall.sh                as root: /usr/local   otherwise: ~/.local
#   ./uninstall.sh --prefix DIR   the DIR that was given to install.sh
#
# Your own game files are never touched: the tables, players and
# statistics you made, your settings and the log. They are in
#   ~/.config/royalcraps   ~/.local/share/royalcraps   ~/.local/state/royalcraps
# (or the XDG_CONFIG_HOME, XDG_DATA_HOME and XDG_STATE_HOME equivalents).
# Delete those yourself if you want them gone too.

set -eu

prefix=

while [ $# -gt 0 ]; do
    case "$1" in
        --prefix)   [ $# -ge 2 ] || { echo "--prefix needs a directory" >&2; exit 2; }
                    prefix=$2; shift 2 ;;
        --prefix=*) prefix=${1#--prefix=}; shift ;;
        -h|--help)  sed -n '3,13p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *)          echo "Unknown option: $1 (try --help)" >&2; exit 2 ;;
    esac
done

if [ -z "$prefix" ]; then
    if [ "$(id -u)" -eq 0 ]; then prefix=/usr/local; else prefix=$HOME/.local; fi
fi
case "$prefix" in /*) ;; *) prefix=$(pwd)/$prefix ;; esac

manifest=$prefix/share/doc/royalcraps/install-manifest.txt
if [ ! -f "$manifest" ]; then
    echo "Royal Craps does not appear to be installed in $prefix" >&2
    echo "(no $manifest)" >&2
    exit 1
fi

echo "Removing Royal Craps from $prefix"
while IFS= read -r f; do
    rm -f "$prefix/$f"
done < "$manifest"

# Remove the folders that are now empty, deepest first, stopping at the prefix.
for d in share/royalcraps/config share/royalcraps/players share/royalcraps/tables \
         share/royalcraps share/doc/royalcraps; do
    rmdir "$prefix/$d" 2> /dev/null || true
done

echo "Removed."
echo "Your own game files were left alone: ~/.config/royalcraps,"
echo "~/.local/share/royalcraps and ~/.local/state/royalcraps."

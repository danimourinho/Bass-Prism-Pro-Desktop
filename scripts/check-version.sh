#!/bin/sh
# Checks that every place that names the version says the same thing (the Windows installer recipe is the reference).
#   sh scripts/check-version.sh          (or: sh scripts/check-version.sh 2.7.1  to also compare with a version you type)
set -e
cd "$(dirname "$0")/.."
V=$(sed -n 's/^#define AppVersion "\(.*\)"$/\1/p' scripts/bass-prism-pro.iss)
[ -n "$V" ] || { echo "no version in scripts/bass-prism-pro.iss"; exit 1; }
echo "version: $V"
fails=0
need() {   # need FILE TEXT: FILE must contain TEXT
    if grep -qF -- "$2" "$1"; then echo "ok    $1"; else echo "FAIL  $1 does not say: $2"; fails=$((fails + 1)); fi
}
# the plugin itself: d_version(2, 7, 1) (a missing third number counts as 0)
MAJOR=$(echo "$V" | cut -d. -f1); MINOR=$(echo "$V" | cut -d. -f2); PATCH=$(echo "$V" | cut -d. -f3)
need plugins/bass-prism-pro/BassPrismPlugin.cpp "d_version($MAJOR, $MINOR, ${PATCH:-0})"
need plugins/bass-prism-pro/T3KLink.cpp "BassPrismPro/$V (HLG Audio Labs)"
need scripts/make-mac-installer.sh "VERSION=$V"
need tools/bass-prism-link/Makefile "VERSION = $V"
need README.md "Bass-Prism-Pro-$V-Setup.exe"
need README.md "Bass-Prism-Pro-$V.pkg"
if [ -f "docs/release-notes/$V.md" ]; then echo "ok    docs/release-notes/$V.md"; else echo "FAIL  no release notes: docs/release-notes/$V.md"; fails=$((fails + 1)); fi
if [ -n "$1" ] && [ "$1" != "$V" ]; then echo "FAIL  you typed $1, but the files say $V"; fails=$((fails + 1)); fi
[ "$fails" = 0 ] || { echo "$fails problem(s)"; exit 1; }
echo "all the same"

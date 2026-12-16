#!/bin/sh
# Puts the finished plugins and the install notes in one folder, ready to download.
#   sh scripts/package.sh linux|windows|windows32|macos
set -e
cd "$(dirname "$0")/.."
case "$1" in
    linux)   OUT=dist/Bass-Prism-Pro-Linux-x64 ;;
    windows) OUT=dist/Bass-Prism-Pro-Windows-x64 ;;
    macos)   OUT=dist/Bass-Prism-Pro-macOS ;;
    windows32)
        # 32-bit Windows, for older 32-bit music programs: single-file VST2 and VST3, as old hosts expect
        OUT=dist/Bass-Prism-Pro-Windows-32bit
        rm -rf "$OUT" && mkdir -p "$OUT/VST2" "$OUT/VST3"
        cp bin/bass-prism-pro-vst.dll "$OUT/VST2/bass-prism-pro.dll"
        cp bin/bass-prism-pro.vst3/Contents/x86-win/bass-prism-pro.vst3 "$OUT/VST3/bass-prism-pro.vst3"
        # Bass Prism Pro Link (for Browse TONE3000) sits next to each plugin file: the plugin sets it up by itself
        cp bin/bass-prism-pro-link.exe "$OUT/VST2/bass-prism-pro-link.exe"
        cp bin/bass-prism-pro-link.exe "$OUT/VST3/bass-prism-pro-link.exe"
        cp LICENSE "$OUT/LICENSE.txt"
        cp THIRD-PARTY.txt "$OUT/THIRD-PARTY.txt"
        cp scripts/INSTALL-windows32.txt "$OUT/INSTALL.txt"
        echo "packaged into $OUT"
        ls -R "$OUT"
        exit 0 ;;
    *) echo "usage: package.sh linux|windows|windows32|macos"; exit 1 ;;
esac
rm -rf "$OUT" && mkdir -p "$OUT"
cp -R bin/bass-prism-pro.vst3 "$OUT/"
cp -R bin/bass-prism-pro.clap "$OUT/"
if [ "$1" = macos ]; then
    # free "ad-hoc" signature: lets Apple Silicon Macs load the plugin (this is not Apple notarisation)
    codesign --force --deep --sign - "$OUT/bass-prism-pro.vst3" "$OUT/bass-prism-pro.clap"
    # must work on both Intel (x86_64) and Apple Silicon (arm64) Macs
    for f in "$OUT/bass-prism-pro.vst3/Contents/MacOS/bass-prism-pro" "$OUT/bass-prism-pro.clap/Contents/MacOS/bass-prism-pro"; do
        lipo -info "$f"
        lipo "$f" -verify_arch x86_64 arm64
    done
fi
# Bass Prism Pro Link, the little helper for Browse TONE3000, is already inside the plugin folders (see
# tools/bass-prism-link). Windows: one more copy, to put next to the CLAP file for players who use CLAP only.
if [ "$1" = windows ]; then
    test -f "$OUT/bass-prism-pro.vst3/Contents/Resources/bass-prism-pro-link.exe" || { echo "Bass Prism Pro Link is not in the VST3 folder"; exit 1; }
    cp bin/bass-prism-pro-link.exe "$OUT/bass-prism-pro-link.exe"
fi
if [ "$1" = macos ]; then
    for b in vst3 clap; do
        test -f "$OUT/bass-prism-pro.$b/Contents/Helpers/Bass Prism Pro Link.app/Contents/Info.plist" || { echo "Bass Prism Pro Link is not in the $b"; exit 1; }
    done
fi
cp LICENSE "$OUT/LICENSE.txt"
cp THIRD-PARTY.txt "$OUT/THIRD-PARTY.txt"
cp "scripts/INSTALL-$1.txt" "$OUT/INSTALL.txt"
echo "packaged into $OUT"
ls -R "$OUT"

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
        cp bin/bass-prism-pro-link.exe "$OUT/bass-prism-pro-link.exe"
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
# Bass Prism Pro Link: the little helper for the TONE3000 button (Linux needs none)
[ "$1" = windows ] && cp bin/bass-prism-pro-link.exe "$OUT/bass-prism-pro-link.exe"
[ "$1" = macos ] && cp -R "bin/Bass Prism Pro Link.app" "$OUT/"
cp LICENSE "$OUT/LICENSE.txt"
cp THIRD-PARTY.txt "$OUT/THIRD-PARTY.txt"
cp "scripts/INSTALL-$1.txt" "$OUT/INSTALL.txt"
echo "packaged into $OUT"
ls -R "$OUT"

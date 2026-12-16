#!/bin/sh
# Makes the Mac installer (dist/Bass-Prism-Pro-VERSION.pkg) with Apple's own free tools.
# Run on a Mac after "make" and "sh scripts/package.sh macos" (which signs the plugins for free, "ad-hoc").
set -e
cd "$(dirname "$0")/.."
VERSION=2.7.1
SRC=dist/Bass-Prism-Pro-macOS
WORK=build/mac-installer
rm -rf "$WORK" && mkdir -p "$WORK/vst3" "$WORK/clap" "$WORK/link" "$WORK/resources"
cp -R "$SRC/bass-prism-pro.vst3" "$WORK/vst3/"
cp -R "$SRC/bass-prism-pro.clap" "$WORK/clap/"
cp -R "bin/Bass Prism Pro Link.app" "$WORK/link/"

# one small package per plugin format
# (plus Bass Prism Pro Link, the little helper for Browse TONE3000)
for fmt in vst3 clap link; do
    case $fmt in
        vst3) DEST=/Library/Audio/Plug-Ins/VST3 ;;
        clap) DEST=/Library/Audio/Plug-Ins/CLAP ;;
        link) DEST="/Library/Application Support/HLG Audio Labs/Bass Prism Pro" ;;
    esac
    # always install to the standard folder: never "move" the update to another copy found elsewhere
    pkgbuild --analyze --root "$WORK/$fmt" "$WORK/$fmt.plist"
    plutil -replace 0.BundleIsRelocatable -bool NO "$WORK/$fmt.plist"
    # (the helper app inside the plugin folder too)
    plutil -replace 0.ChildBundles.0.BundleIsRelocatable -bool NO "$WORK/$fmt.plist" 2>/dev/null || true
    pkgbuild --root "$WORK/$fmt" --component-plist "$WORK/$fmt.plist" \
        --identifier "com.hlg-audio-labs.bass-prism-pro.$fmt" --version "$VERSION" \
        --install-location "$DEST" "$WORK/$fmt.pkg"
done

# the installer pages
cp LICENSE "$WORK/resources/LICENSE.txt"
for f in welcome.html conclusion.html; do
    sed "s/VERSION/$VERSION/g" "scripts/mac-installer/$f" > "$WORK/resources/$f"
done
sed "s/VERSION/$VERSION/g" scripts/mac-installer/distribution.xml > "$WORK/distribution.xml"

mkdir -p dist
productbuild --distribution "$WORK/distribution.xml" --resources "$WORK/resources" \
    --package-path "$WORK" "dist/Bass-Prism-Pro-$VERSION.pkg"
echo "made dist/Bass-Prism-Pro-$VERSION.pkg"

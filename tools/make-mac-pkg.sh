#!/bin/bash
# Crea el instalador macOS de Don-Key Acoustic (solo VST3, muestras CC0 embebidas).
# Uso: tools/make-mac-pkg.sh [carpeta-de-build] [carpeta-destino-opcional]
set -euo pipefail
export COPYFILE_DISABLE=1

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${1:-$ROOT_DIR/build}"
NAME="Don Key Acoustic"
PKG_ID="com.donkeyplugins.donkeyacoustic.vst3.pkg"
VERSION="$(sed -nE 's/^project\(DonKeyAcoustic VERSION ([0-9.]+).*/\1/p' "$ROOT_DIR/CMakeLists.txt")"
VST3="$BUILD_DIR/DonKeyAcoustic_artefacts/Release/VST3/$NAME.vst3"
OUT_DIR="$ROOT_DIR/dist"
OUT="$OUT_DIR/Don-Key-Acoustic-$VERSION-macOS.pkg"

[ -d "$VST3" ] || { echo "No existe $VST3 — compila primero."; exit 1; }

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/root/Library/Audio/Plug-Ins/VST3" "$WORK/scripts" "$WORK/resources" "$OUT_DIR"

# 1) Copia limpia del VST3 y firma ad-hoc.
ditto --norsrc --noextattr --noacl "$VST3" "$WORK/root/Library/Audio/Plug-Ins/VST3/$NAME.vst3"
# Elimina archivos AppleDouble (._*) generados por discos externos no-APFS.
find "$WORK/root" -name '._*' -delete
codesign --force --deep --sign - "$WORK/root/Library/Audio/Plug-Ins/VST3/$NAME.vst3"
xattr -cr "$WORK/root" 2>/dev/null || true

# 2) Preinstall: elimina copias previas para evitar duplicados en el DAW.
cat > "$WORK/scripts/preinstall" <<'EOF'
#!/bin/bash
rm -rf "/Library/Audio/Plug-Ins/VST3/Don Key Acoustic.vst3"
USER_NAME="$(stat -f%Su /dev/console 2>/dev/null || true)"
if [ -n "$USER_NAME" ] && [ "$USER_NAME" != "root" ]; then
    rm -rf "/Users/$USER_NAME/Library/Audio/Plug-Ins/VST3/Don Key Acoustic.vst3"
fi
exit 0
EOF
chmod +x "$WORK/scripts/preinstall"

# 3) Paquete componente (no reubicable).
pkgbuild --analyze --root "$WORK/root" "$WORK/component.plist" >/dev/null
/usr/libexec/PlistBuddy -c "Delete :0:BundleIsRelocatable" "$WORK/component.plist" 2>/dev/null || true
/usr/libexec/PlistBuddy -c "Add :0:BundleIsRelocatable bool false" "$WORK/component.plist"
pkgbuild --root "$WORK/root" --component-plist "$WORK/component.plist" \
         --identifier "$PKG_ID" --version "$VERSION" \
         --install-location "/" --scripts "$WORK/scripts" "$WORK/component.pkg" >/dev/null

ICON_PNG="$ROOT_DIR/assets/branding/don-key-icon-256.png"
cp "$ROOT_DIR/LICENSE" "$WORK/resources/License.txt"
cp "$ICON_PNG" "$WORK/resources/background.png"
{
cat <<EOF
Don-Key Acoustic $VERSION
por Manuel Camargo (Don-Key Plugins)

Se instalará "Don Key Acoustic.vst3" en /Library/Audio/Plug-Ins/VST3 (todos los usuarios).
Binario universal (Apple Silicon + Intel), macOS 11 o superior.
Después de instalar, abre tu DAW y vuelve a escanear los plugins VST3.

----------------------------------------
CRÉDITOS Y LICENCIAS
----------------------------------------

EOF
cat "$ROOT_DIR/assets/branding/CREDITS.txt"
} > "$WORK/resources/Welcome.txt"

cat > "$WORK/Distribution.xml" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>Don-Key Acoustic $VERSION</title>
    <background file="background.png" alignment="bottomleft" scaling="none"/>
    <background-darkAqua file="background.png" alignment="bottomleft" scaling="none"/>
    <welcome file="Welcome.txt"/>
    <license file="License.txt"/>
    <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
    <domains enable_localSystem="true" enable_currentUserHome="false" enable_anywhere="false"/>
    <volume-check>
        <allowed-os-versions><os-version min="11.0"/></allowed-os-versions>
    </volume-check>
    <choices-outline><line choice="vst3"/></choices-outline>
    <choice id="vst3" visible="false"><pkg-ref id="$PKG_ID"/></choice>
    <pkg-ref id="$PKG_ID" version="$VERSION" onConclusion="none">component.pkg</pkg-ref>
</installer-gui-script>
EOF

rm -f "$OUT"
productbuild --distribution "$WORK/Distribution.xml" --resources "$WORK/resources" \
             --package-path "$WORK" "$OUT" >/dev/null

# Icono oficial de Don-Key en el archivo .pkg (Finder).
set_donkey_icon() {
    COPYFILE_DISABLE= osascript - "$ICON_PNG" "$1" <<'APPLESCRIPT' >/dev/null 2>&1 || true
use framework "AppKit"
on run argv
    set img to current application's NSImage's alloc()'s initWithContentsOfFile:(item 1 of argv)
    if img is not missing value then
        current application's NSWorkspace's sharedWorkspace()'s setIcon:img forFile:(item 2 of argv) options:0
    end if
end run
APPLESCRIPT
}
set_donkey_icon "$OUT"

# Copia opcional a una carpeta de instaladores (segundo argumento).
if [ -n "${2:-}" ]; then
    mkdir -p "$2"
    rm -f "$2/$(basename "$OUT")"
    cp "$OUT" "$2/"
    set_donkey_icon "$2/$(basename "$OUT")"
    echo "Copiado a: $2/$(basename "$OUT")"
fi

echo "Instalador listo: $OUT"

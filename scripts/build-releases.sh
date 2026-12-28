#!/usr/bin/env bash
set -euo pipefail

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DIST_DIR="${REPO_DIR}/dist"
BUILD_CACHE="${HOME}/.cache/glimdesk-build"
APPDIR="${BUILD_CACHE}/GlimDesk.AppDir"
APPIMAGETOOL="${BUILD_CACHE}/appimagetool-x86_64.AppImage"
RUNTIME_FILE="${BUILD_CACHE}/runtime-x86_64"

mkdir -p "${DIST_DIR}" "${BUILD_CACHE}"

echo "=== 1. Regenerating embedded assets, font/glyph headers & Windows icon ==="
python3 "${REPO_DIR}/native/generate_assets.py"

echo "=== 2. Building local Linux native binary ==="
gcc -Wall -Wextra -O3 -ffast-math \
  "${REPO_DIR}/native/glimdesk_engine.c" \
  -o "${REPO_DIR}/native/glimdesk-engine" \
  -lX11 -lXext -lm -lpthread -ldl

echo "=== 3. Cross-compiling standalone Windows x64 GUI executable (GlimDesk.exe) ==="
if command -v zig >/dev/null 2>&1; then
  RES_FILE="${BUILD_CACHE}/glimdesk_win.res"
  zig rc /fo "${RES_FILE}" -- "${REPO_DIR}/native/glimdesk_win.rc"
  zig cc -target x86_64-windows-gnu -O3 -ffast-math -Wall -Wextra \
    -Wl,--subsystem,windows \
    "${REPO_DIR}/native/glimdesk_engine.c" "${RES_FILE}" \
    -o "${DIST_DIR}/GlimDesk.exe" \
    -ld3d11 -ldxgi -lwinhttp -lole32 -luser32 -lgdi32 -lcomdlg32 -lshell32 -ladvapi32 -lm
  cp -f "${DIST_DIR}/GlimDesk.exe" "${REPO_DIR}/native/glimdesk-engine.exe"
  rm -f "${RES_FILE}"
  echo "Built: ${DIST_DIR}/GlimDesk.exe ($(du -h "${DIST_DIR}/GlimDesk.exe" | cut -f1))"
else
  echo "Warning: 'zig' not found; skipping Windows .exe cross-compilation."
fi

echo "=== 4. Building portable Linux x86_64 AppImage (GlimDesk-x86_64.AppImage) ==="
rm -rf "${APPDIR}"
mkdir -p "${APPDIR}/usr/bin" "${APPDIR}/usr/share/applications" "${APPDIR}/usr/share/icons/hicolor/256x256/apps"

if command -v zig >/dev/null 2>&1; then
  zig cc -target x86_64-linux-gnu.2.28 -O3 -ffast-math -idirafter /usr/include -L/usr/lib \
    "${REPO_DIR}/native/glimdesk_engine.c" \
    -o "${APPDIR}/usr/bin/glimdesk" \
    -lX11 -lXext -lm -lpthread -ldl
else
  cp -f "${REPO_DIR}/native/glimdesk-engine" "${APPDIR}/usr/bin/glimdesk"
fi
chmod 0755 "${APPDIR}/usr/bin/glimdesk"

cp -f "${REPO_DIR}/assets/glimdesk.png" "${APPDIR}/glimdesk.png"
ln -sf "glimdesk.png" "${APPDIR}/.DirIcon"
cp -f "${REPO_DIR}/assets/glimdesk.png" "${APPDIR}/usr/share/icons/hicolor/256x256/apps/glimdesk.png"
python3 - "${REPO_DIR}/assets/glimdesk.png" "${APPDIR}/usr/share/icons/hicolor" <<'PY'
import sys
from pathlib import Path
from PIL import Image
im = Image.open(sys.argv[1]).convert("RGBA")
root = Path(sys.argv[2])
for sz in (32, 48, 64, 128):
    d = root / f"{sz}x{sz}" / "apps"
    d.mkdir(parents=True, exist_ok=True)
    im.resize((sz, sz), Image.Resampling.LANCZOS).save(d / "glimdesk.png", format="PNG")
PY

cat > "${APPDIR}/glimdesk.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=GlimDesk
Comment=Interactive cursor-tracking desktop wallpaper
Exec=glimdesk
Icon=glimdesk
Terminal=false
Categories=Utility;
StartupWMClass=GlimDesk
EOF
cp -f "${APPDIR}/glimdesk.desktop" "${APPDIR}/usr/share/applications/glimdesk.desktop"

cat > "${APPDIR}/AppRun" <<'EOF'
#!/usr/bin/env bash
HERE="$(dirname "$(readlink -f "$0")")"
exec "${HERE}/usr/bin/glimdesk" "$@"
EOF
chmod 0755 "${APPDIR}/AppRun"

if [ ! -x "${APPIMAGETOOL}" ]; then
  curl -fL --retry 3 -o "${APPIMAGETOOL}" \
    "https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage"
  chmod +x "${APPIMAGETOOL}"
fi

if [ ! -s "${RUNTIME_FILE}" ]; then
  curl -fL --retry 3 -o "${RUNTIME_FILE}" \
    "https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64"
fi

ARCH=x86_64 APPIMAGE_EXTRACT_AND_RUN=1 "${APPIMAGETOOL}" --no-appstream \
  --runtime-file "${RUNTIME_FILE}" \
  "${APPDIR}" "${DIST_DIR}/GlimDesk-x86_64.AppImage.tmp"
chmod +x "${DIST_DIR}/GlimDesk-x86_64.AppImage.tmp"
mv -f "${DIST_DIR}/GlimDesk-x86_64.AppImage.tmp" "${DIST_DIR}/GlimDesk-x86_64.AppImage"

echo ""
echo "=== Release Artifacts Ready ==="
ls -lh "${DIST_DIR}/GlimDesk.exe" "${DIST_DIR}/GlimDesk-x86_64.AppImage"

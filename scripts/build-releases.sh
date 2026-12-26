#!/usr/bin/env bash
set -euo pipefail

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DIST_DIR="${REPO_DIR}/dist"
BUILD_CACHE="${HOME}/.cache/veille-build"
APPDIR="${BUILD_CACHE}/GazeDesk.AppDir"
APPIMAGETOOL="${BUILD_CACHE}/appimagetool-x86_64.AppImage"
RUNTIME_FILE="${BUILD_CACHE}/runtime-x86_64"

mkdir -p "${DIST_DIR}" "${BUILD_CACHE}"

echo "=== 1. Regenerating embedded assets, web UI headers & Windows icon ==="
python3 "${REPO_DIR}/native/generate_assets.py"

echo "=== 2. Building local Linux native binary ==="
gcc -Wall -Wextra -O3 -ffast-math \
  "${REPO_DIR}/native/veille_engine.c" \
  -o "${REPO_DIR}/native/veille-wallpaper-engine" \
  -lX11 -lXext -lm -lpthread -ldl

echo "=== 3. Cross-compiling standalone Windows x64 GUI executable (GazeDesk.exe) ==="
if command -v zig >/dev/null 2>&1; then
  RES_FILE="${BUILD_CACHE}/veille_win.res"
  zig rc /fo "${RES_FILE}" -- "${REPO_DIR}/native/veille_win.rc"
  zig cc -target x86_64-windows-gnu -O3 -ffast-math -Wall -Wextra \
    -Wl,--subsystem,windows \
    "${REPO_DIR}/native/veille_engine.c" "${RES_FILE}" \
    -o "${DIST_DIR}/GazeDesk.exe" \
    -ld3d11 -ldxgi -lwinhttp -luser32 -lgdi32 -lws2_32 -lshell32 -ladvapi32 -lm
  cp -f "${DIST_DIR}/GazeDesk.exe" "${REPO_DIR}/native/veille-wallpaper-engine.exe"
  rm -f "${RES_FILE}"
  echo "Built: ${DIST_DIR}/GazeDesk.exe ($(du -h "${DIST_DIR}/GazeDesk.exe" | cut -f1))"
else
  echo "Warning: 'zig' not found; skipping Windows .exe cross-compilation."
fi

echo "=== 4. Building portable Linux x86_64 AppImage (GazeDesk-x86_64.AppImage) ==="
rm -rf "${APPDIR}"
mkdir -p "${APPDIR}/usr/bin" "${APPDIR}/usr/share/applications" "${APPDIR}/usr/share/icons/hicolor/256x256/apps"

if command -v zig >/dev/null 2>&1; then
  zig cc -target x86_64-linux-gnu.2.28 -O3 -ffast-math -idirafter /usr/include -L/usr/lib \
    "${REPO_DIR}/native/veille_engine.c" \
    -o "${APPDIR}/usr/bin/gazedesk" \
    -lX11 -lXext -lm -lpthread -ldl
else
  cp -f "${REPO_DIR}/native/veille-wallpaper-engine" "${APPDIR}/usr/bin/gazedesk"
fi
chmod 0755 "${APPDIR}/usr/bin/gazedesk"

cp -f "${REPO_DIR}/assets/veille.png" "${APPDIR}/gazedesk.png"
cp -f "${REPO_DIR}/assets/veille.png" "${APPDIR}/.DirIcon"
cp -f "${REPO_DIR}/assets/veille.png" "${APPDIR}/usr/share/icons/hicolor/256x256/apps/gazedesk.png"

cat > "${APPDIR}/gazedesk.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=GazeDesk
Comment=Interactive cursor-tracking desktop wallpaper
Exec=gazedesk
Icon=gazedesk
Terminal=false
Categories=Utility;
StartupWMClass=GazeDesk
EOF
cp -f "${APPDIR}/gazedesk.desktop" "${APPDIR}/usr/share/applications/gazedesk.desktop"

cat > "${APPDIR}/AppRun" <<'EOF'
#!/usr/bin/env bash
HERE="$(dirname "$(readlink -f "$0")")"
exec "${HERE}/usr/bin/gazedesk" "$@"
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
  "${APPDIR}" "${DIST_DIR}/GazeDesk-x86_64.AppImage.tmp"
chmod +x "${DIST_DIR}/GazeDesk-x86_64.AppImage.tmp"
mv -f "${DIST_DIR}/GazeDesk-x86_64.AppImage.tmp" "${DIST_DIR}/GazeDesk-x86_64.AppImage"

rm -f "${DIST_DIR}/VeilleWallpaper.exe" "${DIST_DIR}/VeilleWallpaper-x86_64.AppImage"

echo ""
echo "=== Release Artifacts Ready ==="
ls -lh "${DIST_DIR}/GazeDesk.exe" "${DIST_DIR}/GazeDesk-x86_64.AppImage"

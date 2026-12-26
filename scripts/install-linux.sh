#!/usr/bin/env bash
set -euo pipefail

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN_DIR="${HOME}/.local/bin"
APP_DIR="${HOME}/.local/share/applications"
ICON_DIR="${HOME}/.local/share/icons/hicolor/256x256/apps"

mkdir -p "${BIN_DIR}" "${APP_DIR}" "${ICON_DIR}"

# Build native C wallpaper engine for ultra-low CPU (<4%) and zero lag
if command -v gcc >/dev/null 2>&1; then
  echo "Building native C wallpaper engine..."
  gcc -O3 -march=native -ffast-math \
    "${REPO_DIR}/native/gazedesk_engine.c" \
    -o "${REPO_DIR}/native/gazedesk-engine" \
    -lX11 -lXext -lm -lpthread -ldl
fi

cat > "${BIN_DIR}/gazedesk" <<EOF
#!/usr/bin/env bash
export PYTHONPATH="${REPO_DIR}\${PYTHONPATH:+:\${PYTHONPATH}}"
exec python3 -m gazedesk "\$@"
EOF
chmod +x "${BIN_DIR}/gazedesk"

cp -f "${REPO_DIR}/assets/gazedesk.png" "${ICON_DIR}/gazedesk.png"

# Single clean GUI app entry (opens GazeDesk Studio with Apply/Stop buttons!)
rm -f "${APP_DIR}/gazedesk-customize.desktop"
cat > "${APP_DIR}/gazedesk.desktop" <<EOF
[Desktop Entry]
Name=GazeDesk
Comment=GazeDesk Studio — pick eyes, colors, effects, and apply to desktop
Exec=${BIN_DIR}/gazedesk
Icon=gazedesk
Type=Application
Terminal=false
Categories=Settings;DesktopSettings;Utility;
StartupWMClass=GazeDeskStudio
EOF

command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "${APP_DIR}" || true
command -v gtk-update-icon-cache >/dev/null 2>&1 && gtk-update-icon-cache -f "${HOME}/.local/share/icons/hicolor" >/dev/null 2>&1 || true

echo "Installed GazeDesk Studio:"
echo "  App / CLI: ${BIN_DIR}/gazedesk"
echo "  Desktop:   ${APP_DIR}/gazedesk.desktop"
echo "  Engine:    ${REPO_DIR}/native/gazedesk-engine"

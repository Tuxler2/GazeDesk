#!/usr/bin/env bash
set -euo pipefail

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN_DIR="${HOME}/.local/bin"
APP_DIR="${HOME}/.local/share/applications"
ICON_DIR="${HOME}/.local/share/icons/hicolor/256x256/apps"

mkdir -p "${BIN_DIR}" "${APP_DIR}" "${ICON_DIR}"

echo "Building native C11 GazeDesk binary..."
gcc -O3 -march=native -ffast-math -Wall -Wextra -std=c11 \
  "${REPO_DIR}/native/gazedesk_engine.c" \
  -o "${REPO_DIR}/native/gazedesk-engine" \
  -lX11 -lXext -lm -lpthread -ldl

ln -sf "${REPO_DIR}/native/gazedesk-engine" "${BIN_DIR}/gazedesk"
cp -f "${REPO_DIR}/assets/gazedesk.png" "${ICON_DIR}/gazedesk.png"

cat > "${APP_DIR}/gazedesk.desktop" <<EOF
[Desktop Entry]
Name=GazeDesk
Comment=Interactive music-reactive ASCII desktop wallpaper
Exec=${BIN_DIR}/gazedesk
Icon=gazedesk
Type=Application
Terminal=false
Categories=Utility;DesktopSettings;
StartupWMClass=GazeDesk
EOF

command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "${APP_DIR}" || true
command -v gtk-update-icon-cache >/dev/null 2>&1 && gtk-update-icon-cache -f "${HOME}/.local/share/icons/hicolor" >/dev/null 2>&1 || true

echo "Installed GazeDesk:"
echo "  Binary:  ${BIN_DIR}/gazedesk"
echo "  Desktop: ${APP_DIR}/gazedesk.desktop"

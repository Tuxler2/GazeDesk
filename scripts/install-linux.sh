#!/usr/bin/env bash
set -euo pipefail

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN_DIR="${HOME}/.local/bin"
APP_DIR="${HOME}/.local/share/applications"
ICON_DIR="${HOME}/.local/share/icons/hicolor/256x256/apps"

mkdir -p "${BIN_DIR}" "${APP_DIR}" "${ICON_DIR}"

echo "Building native C11 GlimDesk binary..."
gcc -O3 -march=native -ffast-math -Wall -Wextra -std=c11 \
  "${REPO_DIR}/native/glimdesk_engine.c" \
  -o "${REPO_DIR}/native/glimdesk-engine" \
  -lX11 -lXext -lm -lpthread -ldl

ln -sf "${REPO_DIR}/native/glimdesk-engine" "${BIN_DIR}/glimdesk"
cp -f "${REPO_DIR}/assets/glimdesk.png" "${ICON_DIR}/glimdesk.png"

cat > "${APP_DIR}/glimdesk.desktop" <<EOF
[Desktop Entry]
Name=GlimDesk
Comment=Interactive music-reactive ASCII desktop wallpaper
Exec=${BIN_DIR}/glimdesk
Icon=glimdesk
Type=Application
Terminal=false
Categories=Utility;DesktopSettings;
StartupWMClass=GlimDesk
EOF

command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "${APP_DIR}" || true
command -v gtk-update-icon-cache >/dev/null 2>&1 && gtk-update-icon-cache -f "${HOME}/.local/share/icons/hicolor" >/dev/null 2>&1 || true

echo "Installed GlimDesk:"
echo "  Binary:  ${BIN_DIR}/glimdesk"
echo "  Desktop: ${APP_DIR}/glimdesk.desktop"

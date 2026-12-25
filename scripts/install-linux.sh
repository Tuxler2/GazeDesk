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
    "${REPO_DIR}/native/veille_engine.c" \
    -o "${REPO_DIR}/native/veille-wallpaper-engine" \
    -lX11 -lXext -lm -lpthread -ldl
fi

cat > "${BIN_DIR}/veille-wallpaper" <<EOF
#!/usr/bin/env bash
export PYTHONPATH="${REPO_DIR}\${PYTHONPATH:+:\${PYTHONPATH}}"
exec python3 -m veille_wallpaper "\$@"
EOF
chmod +x "${BIN_DIR}/veille-wallpaper"

cp -f "${REPO_DIR}/assets/veille.png" "${ICON_DIR}/veille-wallpaper.png"

# Single clean GUI app entry (opens Veille Wallpaper Studio with Apply/Stop buttons!)
rm -f "${APP_DIR}/veille-wallpaper-customize.desktop"
cat > "${APP_DIR}/veille-wallpaper.desktop" <<EOF
[Desktop Entry]
Name=Veille Wallpaper
Comment=Veille Live Wallpaper Studio — pick eyes, colors, effects, and apply to desktop
Exec=${BIN_DIR}/veille-wallpaper
Icon=veille-wallpaper
Type=Application
Terminal=false
Categories=Settings;DesktopSettings;Utility;
StartupWMClass=VeilleStudio
EOF

command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "${APP_DIR}" || true
command -v gtk-update-icon-cache >/dev/null 2>&1 && gtk-update-icon-cache -f "${HOME}/.local/share/icons/hicolor" >/dev/null 2>&1 || true

echo "Installed Veille Wallpaper Studio:"
echo "  App / CLI: ${BIN_DIR}/veille-wallpaper"
echo "  Desktop:   ${APP_DIR}/veille-wallpaper.desktop"
echo "  Engine:    ${REPO_DIR}/native/veille-wallpaper-engine"

#!/usr/bin/env bash
set -euo pipefail

# One-command GazeDesk publisher:
#   bash scripts/release.sh 0.5.0 "What's new in this release"
# Bumps GAZEDESK_VERSION, rebuilds Windows .exe + Linux AppImage, commits, pushes,
# and publishes a GitHub Release so every GazeDesk user gets the in-app auto-update!

if [ $# -lt 1 ]; then
  echo "Usage: bash scripts/release.sh <version> [release notes]"
  echo "Example: bash scripts/release.sh 0.5.0 \"100% native C11 Studio rewrite\""
  exit 1
fi

VER="${1#v}"
NOTES="${2:-GazeDesk v${VER} release}"
REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "${REPO_DIR}"

echo "=== 1. Setting version to ${VER} ==="
sed -i -E "s/#define GAZEDESK_VERSION \"[^\"]+\"/#define GAZEDESK_VERSION \"${VER}\"/" native/gazedesk_engine.c

echo "=== 2. Building Windows .exe & Linux AppImage ==="
bash scripts/build-releases.sh

echo "=== 3. Committing & pushing to GitHub ==="
git add -A
if ! git diff --cached --quiet; then
  git commit -m "Release v${VER}: ${NOTES}"
fi
git push -u origin main

echo "=== 4. Publishing GitHub Release v${VER} ==="
if gh release view "v${VER}" >/dev/null 2>&1; then
  gh release upload "v${VER}" dist/GazeDesk.exe dist/GazeDesk-x86_64.AppImage --clobber
  gh release edit "v${VER}" --title "GazeDesk v${VER}" --notes "${NOTES}"
else
  gh release create "v${VER}" dist/GazeDesk.exe dist/GazeDesk-x86_64.AppImage \
    --title "GazeDesk v${VER}" \
    --notes "${NOTES}"
fi

echo ""
echo "=== Published GazeDesk v${VER}! Users can now click Update inside GazeDesk. ==="

#!/usr/bin/env bash
set -euo pipefail

echo "==> Checking CEdev toolchain..."
if ! command -v cedev-config >/dev/null 2>&1; then
  echo "Error: CEdev not found on PATH."
  echo "Install from https://github.com/CE-Programming/toolchain/releases"
  exit 1
fi

echo "==> Compiling native eZ80 binary (bin/ASGORE.8xp)..."
make

echo "==> Packaging bin/ASGORE.8xg (ASGORE.8xp + ASGDAT.8xv)..."
python3 tools/pack_8xg.py bin/ASGORE.8xg bin/ASGORE.8xp bin/ASGDAT.8xv

echo "==> Done! Send bin/ASGORE.8xg to your TI-84 Plus CE (OS 5.8+)."
echo "    Launch via arTIfiCE (CabriJr) or Cesium."

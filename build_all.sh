#!/usr/bin/env sh
# Build firmware for all boards. Output: firmware/<board>/
# Single board:  ./build_all.sh LaskaKit-ESPD-35
set -e
cd "$(dirname "$0")"
if [ -z "$1" ]; then
  pio run
else
  pio run -e "$1"
fi
echo
echo "Hotovo - BIN soubory jsou ve slozce firmware/"

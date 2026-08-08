#!/usr/bin/env bash
set -euo pipefail

DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}"
DEVKITARM="${DEVKITARM:-$DEVKITPRO/devkitARM}"

printf "devkitARM compiler: "
if [ -x "$DEVKITARM/bin/arm-none-eabi-g++" ]; then
  echo "OK"
else
  echo "MISSING ($DEVKITARM/bin/arm-none-eabi-g++)"
fi

printf "gbafix: "
if [ -x "$DEVKITPRO/tools/bin/gbafix" ]; then
  echo "OK"
else
  echo "MISSING ($DEVKITPRO/tools/bin/gbafix)"
fi

printf "mGBA app: "
if [ -d "/Applications/mGBA.app" ] || [ -d "$HOME/Applications/mGBA.app" ]; then
  echo "OK"
else
  echo "NOT FOUND (install mGBA, or open the ROM manually in your emulator)"
fi

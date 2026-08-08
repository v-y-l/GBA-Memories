#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

if [ ! -f ashe_room.gba ]; then
  ./build.sh
fi

open -a mGBA ashe_room.gba

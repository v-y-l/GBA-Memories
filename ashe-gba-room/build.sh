#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"
make clean
make

echo
echo "ROM ready: $(pwd)/ashe_room.gba"

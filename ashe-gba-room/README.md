# Ashe GBA Room

A minimal Game Boy Advance boilerplate in C++:

- Mode 3 room background
- original tiny blue-haired archer (“Ashe”) rendered as a real GBA hardware OBJ sprite
- D-pad movement
- collision against the four room walls
- no external graphics/assets required
- no libtonc calls required

## Files

- `main.cpp` — game + sprite + room + input + collision
- `Makefile` — cross-compiles to `ashe_room.gba`
- `build.sh` — clean build
- `run_macos.sh` — build if needed, then open in mGBA
- `check_setup.sh` — checks the expected devkitPro tools

## macOS setup

Install devkitPro/devkitARM using devkitPro's current macOS pacman installer, then install the GBA toolchain group:

```bash
sudo dkp-pacman -Syu
sudo dkp-pacman -S gba-dev
```

For the emulator, if you use Homebrew:

```bash
brew install --cask mgba
```

The Makefile expects the normal macOS devkitPro location:

```text
/opt/devkitpro
```

If yours is elsewhere, export these before building:

```bash
export DEVKITPRO=/your/devkitpro/path
export DEVKITARM="$DEVKITPRO/devkitARM"
```

## Build

From this directory:

```bash
./check_setup.sh
./build.sh
```

or simply:

```bash
make
```

Successful output:

```text
ashe_room.gba
```

## Run

On macOS with mGBA installed:

```bash
./run_macos.sh
```

or:

```bash
open -a mGBA ashe_room.gba
```

## Controls

- D-pad / emulator arrow-key mapping: move Ashe

## What you should see

A 240x160 room with dark blue walls, a wooden floor, a red rug, a small table, and a small blue-haired archer standing near the center. The archer can move freely around the room but cannot pass through the enclosing walls.

## Architecture to keep

The reusable loop is intentionally small:

```text
wait for VBlank
    ↓
read D-pad
    ↓
update desired player position
    ↓
reject movement outside room
    ↓
write player position into OAM
    ↓
next frame
```

When you outgrow this prototype, the natural next changes are: Mode 0 tilemaps, sprite sheets/animation, a collision map, multiple entities, rooms/doors, and game-state transitions.

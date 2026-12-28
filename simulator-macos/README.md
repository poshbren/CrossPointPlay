# CrossPointPlay — macOS Simulator

Desktop development environment for the EEGOREAD A4
using the CrossPoint Simulator.

## Requirements

- macOS
- VS Code
- pioarduino IDE
- Git
- Homebrew
- SDL2

## Install dependencies

```bash
brew install sdl2 xz
```

From the project root, initialize the SDK and the app runtime for both new and existing checkouts.

```bash
git submodule update --init freeink-sdk dessen
```

## Updating an existing A4 setup

The new display interface needs the updated patch below. If you applied the
earlier patch, first reverse it using the old copy from the revision you built.
Keep any personal simulator edits. In an existing `platformio.local.ini`,
add `-<platform/S31StackWatchpoint.cpp>` beside the S31NimbleMemory exclusion
in the simulator source filter. Keep the pinned simulator revision listed below.
After updating, skip the configuration copy and apply the new patch once.

## Configure the simulator

Run these commands from the CrossPointPlay project root.
Preserve any existing local configuration before copying.

```bash
cp simulator-macos/platformio.example.ini platformio.local.ini
mkdir -p fs_/books
```

## Install simulator dependencies

```bash
pio pkg install -e simulator_eego_a4
```

## Apply the A4 compatibility patch

Run once on a fresh simulator dependency.

```bash
git -C .pio/libdeps/simulator_eego_a4/simulator apply \
  "$PWD/simulator-macos/a4-display.patch"
```

## Build

```bash
pio run -e simulator_eego_a4
```

## Launch

```bash
./.pio/build/simulator_eego_a4/program
```

## Build and launch

```bash
pio run -e simulator_eego_a4 && ./.pio/build/simulator_eego_a4/program
```

## Simulator controls

| Input | Function |
|---|---|
| Mouse | Touchscreen |
| Up / Down | Physical buttons |
| H | Home |
| P | Power |
| Control + C | Stop simulator |

## Development reference

- Device: EEGOREAD A4
- Upstream firmware revision: 82bb8a3c
- Simulator revision: 0cbacf8a59edf5a8927ff8d4792c9196c7ba635e
- Display: 768 x 552
- Virtual SD card: fs_/

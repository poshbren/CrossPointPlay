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
- Firmware revision: b22ca4a2
- Simulator revision: 0cbacf8a59edf5a8927ff8d4792c9196c7ba635e
- Display: 768 x 552
- Virtual SD card: fs_/
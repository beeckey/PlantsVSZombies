# PLANTS V.S. ZOMBIES

**Name:** Warre Beeckmans
**Student number:** s0250782

Project for Advanced Programming 2026-2027 at the University of Antwerp.

## Building

The project uses CMake (3.28 or newer) and C++20. Its dependencies are fetched automatically through CMake at a fixed version:

- nlohmann/json 3.12.0, to read the configuration files (always)
- SFML 3.0.2, for the graphical game (only when the GUI is built)

Headless build, without SFML:

```
cmake -B build -DBUILD_GUI=OFF
cmake --build build
```

Full build, with the graphical game:

```
cmake -B build-gui
cmake --build build-gui
```

## Running

Run the programs from the project root, because the configuration files are read with paths relative to it (`config/stats.json`).

- `build/pvz_headless`: the headless version, which plays replays without graphics
- `build-gui/game`: the graphical game
- `ctest --test-dir build`: runs the tests

## Tests

Every test file in `tests/` is its own executable, so `ctest` shows one test per file:

| Test | File | What it tests |
|---|---|---|
| `rect` | `tests/TestRect.cpp` | The edges of `Rect` and `intersects` |
| `entitymodel` | `tests/TestEntityModel.cpp` | Position, alive at start, and the hitbox of `EntityModel` |

The shared helpers (`check`, `almostEqual`) are in `tests/TestHelpers.h`. A test file returns the number of failed checks, so `ctest` fails when it isn't 0.

## Project structure

| Folder | Contents |
|---|---|
| `logic/` | The game logic, as the `logic` library (no SFML) |
| `headless/` | The `headless` library and the `pvz_headless` executable |
| `gui/` | The SFML representation and the `game` executable |
| `tests/` | The tests, one executable per file |
| `config/` | `stats.json` with the statistics of plants and zombies (zombies only for now) |
| `levels/` | The level files |
| `replays/` | The replays, with their expected output |
| `assets/` | Fonts and sprites |
| `docs/` | Report, class diagrams and sources |

## Documentation

- `docs/REPORT.md`: the report
- `docs/CLASS-DIAGRAMS.md`: the class diagrams
- `docs/SOURCES.md`: the sources and AI tools used

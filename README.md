# PLANTS V.S. ZOMBIES

**Name:** Warre Beeckmans
**Student number:** s0250782

Project for Advanced Programming 2026-2027 at the University of Antwerp.

## Building

The project uses CMake (3.28 or newer) and C++20. SFML 3.0.2 is fetched automatically through CMake.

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

- `build/pvz_headless`: the headless version, which plays replays without graphics
- `build-gui/game`: the graphical game
- `ctest --test-dir build`: runs the tests

## Project structure

| Folder | Contents |
|---|---|
| `logic/` | The game logic, as the `logic` library (no SFML) |
| `headless/` | The `headless` library and the `pvz_headless` executable |
| `gui/` | The SFML representation and the `game` executable |
| `tests/` | The tests (`pvz_tests`) |
| `config/` | `stats.json` with the statistics of plants and zombies |
| `levels/` | The level files |
| `replays/` | The replays, with their expected output |
| `assets/` | Fonts and sprites |
| `docs/` | Report, class diagrams and sources |

## Documentation

- `docs/REPORT.md`: the report
- `docs/CLASS-DIAGRAMS.md`: the class diagrams
- `docs/SOURCES.md`: the sources and AI tools used

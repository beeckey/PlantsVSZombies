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
| `subject` | `tests/TestSubject.cpp` | The Observer pattern: every observer gets every event, a destroyed observer is skipped |
| `types` | `tests/TestTypes.cpp` | Name tables and unit conversions in `Types.h` |
| `zombie` | `tests/TestZombie.cpp` | Walking, slow, damage and armour, the states (Walking, Eating, Dying) and touching a plant |
| `newspaper` | `tests/TestNewspaperZombie.cpp` | Becoming angry when the newspaper is destroyed |
| `polevaulting` | `tests/TestPoleVaultingZombie.cpp` | The vault (fixed 60 ticks), losing the pole, jumping over an armed Potato Mine |
| `plant` | `tests/TestPlant.cpp` | The base `Plant` class |
| `wallnut` | `tests/TestWallNut.cpp` | The Wall-nut |
| `potatomine` | `tests/TestPotatoMine.cpp` | Arming and exploding on contact |
| `cherrybomb` | `tests/TestCherryBomb.cpp` | The fuse and the 3x3 explosion |
| `sunflower` | `tests/TestSunflower.cpp` | First sun and sun interval |
| `peashooter` | `tests/TestPeashooter.cpp` | The fire timer (only with a zombie ahead) and the normal pea |
| `snowpea` | `tests/TestSnowPea.cpp` | The frozen pea with its slow |
| `projectile` | `tests/TestProjectile.cpp` | Moving, hitting a zombie (damage and slow) and leaving the lawn |
| `torchwood` | `tests/TestTorchwood.cpp` | Lighting a pea, thawing a frozen pea, and once per Torchwood |
| `lawn` | `tests/TestLawn.cpp` | The grid of plants and the cell/world conversions |
| `configloader` | `tests/TestConfigLoader.cpp` | Reading `config/stats.json` and rejecting wrong files with a `ConfigError` (file + key) |

The shared helpers (`check`, `almostEqual`) are in `tests/TestHelpers.h`. `tests/FakeWorldContext.h` is a fake world for the tests: the test decides what the entities see (a plant in front, a zombie ahead), and the fake remembers what they asked for (explosions, suns, shots, which zombie a pea hits, which plant it passes).

A test file returns the number of failed checks, so `ctest` fails when it isn't 0.

## Project structure

| Folder | Contents |
|---|---|
| `logic/` | The game logic, as the `logic` library (no SFML) |
| `headless/` | The `headless` library and the `pvz_headless` executable |
| `gui/` | The SFML representation and the `game` executable |
| `tests/` | The tests, one executable per file |
| `config/` | `stats.json` with the statistics of plants and zombies |
| `levels/` | The level files |
| `replays/` | The replays, with their expected output |
| `assets/` | Fonts and sprites |
| `docs/` | Report, class diagrams and sources |

## Documentation

- `docs/REPORT.md`: the report
- `docs/CLASS-DIAGRAMS.md`: the class diagrams
- `docs/SOURCES.md`: the sources and AI tools used

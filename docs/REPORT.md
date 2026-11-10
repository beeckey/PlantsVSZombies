# Report Plants vs. Zombies (draft)

> This is a skeleton: fill it in while building and write it in your own words.
> Aim for about two A4 pages; don't repeat what is already in the assignment.

**Repository:** https://github.com/beeckey/PlantsVSZombies

## Design choices

See `CLASS-DIAGRAMS.md` for the diagrams. Briefly explain here why you made these choices:

- One entry point for actions through `Command`, so the GUI and replays do the same thing.
- `Lawn` stores the plants in a grid.
- `Score` and `HighscoreTable` are separate, even though the assignment puts the highscores in `Score`.
- Basic, Conehead and Buckethead are one class, because they only differ in data.

### Coordinates and units

- The world (the lawn only, not the HUD) runs from -1 to 1 on both axes, with y growing downwards like in SFML. A cell is 2/9 wide and 2/5 high. Positions are floats, so movement is continuous; the normalized range keeps the logic independent of the window.
- An entity stores its centre, width and height. The hitbox is calculated from these in `getHitbox()` instead of being stored, so it can never get out of sync with the position.
- Two hitboxes collide when they overlap on both axes (`Rect::intersects`). Edges that only touch don't count as a collision.
- The configuration uses cells per second and seconds. `ConfigLoader` converts these once while reading, to world units per tick and ticks (`round(seconds * 60)`), so the models never convert anything themselves.

### Zombies and configuration

- `ZombieStats` holds the converted stats of one zombie type; `Stats` maps every `ZombieType` to its `ZombieStats`.
- The identifiers from the configuration (`"Basic"`, `"PoleVaulting"`, ...) are translated to `ZombieType` through one table, used in both directions, so adding a zombie means adding one line.
- `reward` is not stored in `Zombie`: the score looks it up per type, so a zombie doesn't need to know anything about points.
- `onArmourLost()` is an empty virtual hook in `Zombie`; the Newspaper Zombie overrides it to become enraged.

### Build structure

- `logic` is one static library containing all game logic, without SFML. Its include path is the project root and is `PUBLIC`, so everything that links with `logic` can include `logic/...`.
- nlohmann/json is linked `PRIVATE` with `logic`, because only `ConfigLoader.cpp` uses it.
- `headless` is a library (replay parser, replay runner, headless factory, observers) plus a separate `pvz_headless` executable that only contains `main.cpp`. This way the tests can link with the `headless` library, because an executable can't be linked.
- `gui` is a library that links `PUBLIC` with `logic` and SFML; the `game` executable only contains `main.cpp`.
- The option `BUILD_GUI` (default `ON`) decides whether SFML is fetched and the GUI is built, so `-DBUILD_GUI=OFF` builds without SFML.
- All executables end up in the root of the build folder (`build/pvz_headless`).
- Every test file is its own executable without a testing framework, so `ctest` shows separately which part fails.
- A GitHub Actions workflow on `ubuntu-24.04` builds the headless version and runs the tests on every push.

## Rule combinations the assignment doesn't describe

Chosen so far:

| Situation | Chosen behaviour |
|---|---|
| Damage is larger than the remaining armour | The rest of the damage goes on to health |
| A slowed zombie is hit by another frozen pea | The slow starts again with its full duration |

Still to choose and describe:

| Situation | Chosen behaviour |
|---|---|
| Pole Vaulter reaches an armed Potato Mine | |
| Pea passes through two Torchwoods | |
| Frozen pea passes through two Torchwoods | |
| Duration of the vault (not in the config) | |
| Slowed Newspaper Zombie becomes enraged | |

## Extras and score

Describe any extra score factors and own additions here.

## Use of AI

Claude Code (Anthropic) was used for explanations, feedback and project setup. See `SOURCES.md` for the full list of what it was used for.

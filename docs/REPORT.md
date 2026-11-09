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

### Build structure

- `logic` is one static library containing all game logic, without SFML. Its include path is the project root and is `PUBLIC`, so everything that links with `logic` can include `logic/...`.
- `headless` is a library (replay parser, replay runner, headless factory, observers) plus a separate `pvz_headless` executable that only contains `main.cpp`. This way the tests can link with the `headless` library, because an executable can't be linked.
- `gui` is a library that links `PUBLIC` with `logic` and SFML; the `game` executable only contains `main.cpp`.
- The option `BUILD_GUI` (default `ON`) decides whether SFML is fetched and the GUI is built, so `-DBUILD_GUI=OFF` builds without SFML.
- All executables end up in the root of the build folder (`build/pvz_headless`).
- A GitHub Actions workflow on `ubuntu-24.04` builds the headless version and runs the tests on every push.

## Rule combinations the assignment doesn't describe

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

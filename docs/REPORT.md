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
- `Zombie` and `Plant` know their type (`ZombieType` / `PlantType`), given as the first constructor parameter. A subclass passes its own type (a Peashooter is always a Peashooter), so nobody can make a Peashooter that says it is a Sunflower. The type is what the events send as identifier.
- `onArmourLost()` is an empty virtual hook in `Zombie`; the Newspaper Zombie overrides it to become enraged.
- `onReachPlant()` is a virtual function that returns the next state: a normal zombie starts eating, the Pole Vaulter (while it has its pole) starts vaulting. So `WalkingState` never needs to know which zombie it is.

### States

- A state's `update()` returns the next state (or `nullptr`), and only `Zombie::update()` replaces the state. A state never replaces itself, because that would destroy the object that is still running.
- `kill()` only marks the zombie dead. `Zombie::update()` switches to `DyingState` before the state update (killed from outside since the last update: a pea, a mower, another zombie's explosion) and after it (killed during its own update, e.g. by a Potato Mine it touched). A dead zombie therefore never takes another step or bite.
- The vault moves the zombie in 60 equal steps to just left of the plant. The landing spot is computed once, on the first tick of the vault, and only stored as a number, so the vault also finishes when the plant dies halfway.

### Plants and the world

- Entities only talk to the world through the `WorldContext` interface (`plantInFrontOf`, `explode`, `spawnSun`, `hasZombieAhead`, `spawnProjectile`). `World` implements it; the tests use `FakeWorldContext`, which only remembers what it was asked. This way every plant is tested without a `World`.
- A plant never makes another entity itself: the Sunflower asks `spawnSun(position)` and a shooter gives a `Shot` (a small struct: position, lane, damage, kind of pea, slow) to `spawnProjectile`. The World lets the factory make the `Sun` or `Projectile`, so every model also gets its view.
- Plants with a timer (Potato Mine, Cherry Bomb, Sunflower, shooters) all use one counter that counts down to 0 (`ticksUntil...`), and a dead plant does nothing in `update()`.
- `ShooterPlant` uses the Template Method pattern: `update()` does the timer and the shooting for every shooter, and only `makeShot()` differs. `makeBasicShot()` fills in what every pea has in common; the SnowPea adds the slow.
- `EatingState` calls `onZombieContact()` on the first tick of eating. That is how an armed Potato Mine explodes; for other plants it does nothing.
- A pea (`Projectile`) remembers the last column it passed, so one Torchwood only changes it once, however many ticks the pea is inside it. `onPeaPass()` is an empty virtual hook in `Plant` that only the Torchwood overrides.
- Explosions use one function, `explode(cell, radius)`: radius 0 for the Potato Mine (its own cell), radius 1 for the Cherry Bomb (the 3x3 around it).

### The World

- The World owns every entity (vectors of `unique_ptr`, the plants through the `Lawn`) and makes them only through the `AbstractFactory` interface, so it never knows about views. `ModelFactory` is the only place that turns a type into a class, with its stats, size and start position; `HeadlessFactory` (and later the GUI factory) passes on what it makes, and adds views where needed.
- One tick always runs in the same order: player actions, waves, sky sun, plants (by row and column), projectiles, zombies, suns, mowers, the left side, the seed bank, removing the dead, and checking whether the level is cleared. All damage from the player's side happens before the zombies act, so a zombie that dies in a tick doesn't bite in it (this matches the explosions, which happen in the plant step).
- Projectiles and suns made during a tick go into waiting lists and only join the real lists at the end of the tick, so nothing moves in the tick it was made and no list changes while it is being looped over.
- Every sun gets an id from one counter in the World (sky sun and Sunflower sun alike), so a replay can say which sun is collected.
- `addObserverToAll` gives an observer (the Score, the trace) to the World and to every entity it makes, also the mowers that already exist.
- `Random` and `Stopwatch` are Singletons (a static local in `getInstance()`, no copying). `Random` can be seeded, so the same seed gives the same game.
- The same seed gives the same game on macOS and Linux. The standard distributions (`std::uniform_int_distribution`, ...) are implemented differently per standard library, but the numbers of `std::mt19937` are fixed by the C++ standard; so `Random` maps them itself (`% range` for a whole number, `/ 2^32` for a fraction). The logic library is also compiled with `-ffp-contract=off`, so an ARM Mac doesn't fuse a multiply and an add into one instruction that rounds differently. The replays and their `.expected` files can therefore be made on any machine.

### Player actions, the end of a level and the score

- Every action of the player is a `Command` (`PlantCommand`, `ShovelCommand`, `CollectSunCommand`) that calls `World::plant`, `shovel` or `collectSun`. A click in the GUI and a line in a replay make the same Commands, so both go through exactly the same code.
- An action is called between two ticks ("step 0"). It checks everything first and throws an `InvalidActionError` with the reason before changing anything, so a failed action costs nothing: the World checks the cell (on the lawn, free) before the `SeedBank` checks the packet (in the level, not recharging) and the sun.
- The `SeedBank` knows the packets (cost and cooldown from the stats, every packet ready at the start) and the sun counter; the cooldowns count down in step 9 of the tick.
- Shoveling kills the plant (so `Died` is sent) and removes it at once, so the cell is free in the same tick.
- The `WaveSpawner` gives the zombies of every wave whose time has come (`time <= tick`, so no wave is skipped, and waves at the same tick come together). A random lane is only drawn for a zombie that asks for one. Wave zombies join at once (step 1, before any list is looped over).
- A sun falls from the sky at every multiple of the interval (the tick itself is the counter, like the waves), at a random x on the lawn and towards a random row; the x is drawn first, then the row.
- A level is lost when a zombie reaches the left side of a lane whose mower is gone; it is cleared when every wave has come and every zombie is dead, and then `LevelCleared` carries the number of unused mowers. After the end, `update()` does nothing.
- `Score` is an Observer that lives outside the World (the score carries over to the next level) and signs up with `addObserverToAll`. `HighscoreTable` is a separate class (one job each): the top 5 in a text file, written only by the GUI.

### Headless

- `ReplayParser` only checks the form of a line (malformed, decreasing tick, unknown plant name); the World decides whether the action is allowed, and `ReplayRunner` adds the replay line to its reason (`ReplayError`). Whole numbers are read with `std::from_chars`, so `12abc` is rejected.
- `SummaryObserver` and `TraceObserver` are Observers like the Score; the trace gets the tick from the runner before every tick, because an event doesn't know its tick.

### Observer and errors

- `Subject` keeps `weak_ptr`s to its observers: a model never keeps its view alive. An observer that is gone is skipped and removed. `notifyObservers` is `protected`, because only the subject decides when something happened.
- There is one `Event` struct with an `EventType` and every field an event may need, instead of a class per event. Fields that don't apply keep a default (`-1` means "not applicable").
- Errors derive from `PvzError` (which derives from `std::runtime_error`). `ConfigLoader` throws a `ConfigError` with the file and the full key path, e.g. `config/stats.json: plants.WallNut.cost: must not be negative`. It also rejects invalid JSON and a file that misses one of the zombies or plants.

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
| Pole Vaulter reaches an armed Potato Mine | It vaults over it; the mine doesn't explode and stays armed for the next zombie. This follows from the design: a mine only explodes when a zombie starts eating it, and the Pole Vaulter never eats its first plant |
| Duration of the vault (not in the config) | A fixed 60 ticks (1 second). A slow doesn't make it longer |
| Slowed Newspaper Zombie becomes enraged | It becomes enraged as normal; its angry speed and bite interval are still affected by the slow until the slow wears off |
| A shooter without a zombie in its lane | The fire timer only counts while a zombie is ahead, and pauses (doesn't reset) without one |
| Pole Vaulter whose plant disappears just before the jump | No vault; it walks on at walking speed, without its pole |
| Pea passes through two Torchwoods | The first one lights it (damage x multiplier), the second does nothing: a fire pea stays a fire pea, so the damage is multiplied only once |
| Frozen pea passes through a Torchwood | It thaws into a normal pea (no slow anymore), it doesn't become fire in the same Torchwood |
| Frozen pea passes through two Torchwoods | The first thaws it, the second lights it |
| Several zombies overlap a pea | The pea hits the leftmost one; on a tie, the one that spawned first |
| A zombie still right of the lawn | A shooter doesn't fire at it: only a zombie that is (partly) on the lawn counts as ahead |
| Where a sun from the sky lands | On a random row; its lifetime only counts once it has landed |
| Collecting a falling sun | Allowed, a sun can be collected at any time |
| When a zombie reaches the left side | When its centre is at x <= -1 |
| A triggered lawn mower | It drives right and kills every zombie in its lane it touches, without a reward |
| An explosion and a zombie on the border of a cell | A zombie is in the cell that contains its centre |
| Two zombies reach the left side of a lane at once, or one while the mower is still driving | The driving mower gets them too: not game over. Only a lane whose mower is gone loses the level |
| A wave at time 0 / two waves at the same time | It comes on tick 0 / both come together |
| The first sky sun | After one interval (tick = interval), not at tick 0 |
| Collecting a sun twice in the same tick | The second time is an invalid action (the sun is collected, even though it is only removed at the end of the tick) |
| Seed packets at the start of a level | Every packet is ready (no first recharge) |
| The score after losing mowers | The score may go below 0 |

## Extras and score

Describe any extra score factors and own additions here.

## Use of AI

Claude Code (Anthropic) was used for explanations, feedback and project setup. See `SOURCES.md` for the full list of what it was used for.

# Class diagrams v4

Vier diagrammen, in Mermaid zodat GitHub ze rendert en je ze als tekst kunt aanpassen.
Hou ze bij terwijl je implementeert: de opdracht vraagt dat ze up-to-date blijven.
Het oorspronkelijke draw.io-diagram staat in `class-diagram-v1.drawio`.

## Wat er veranderde ten opzichte van v3

| Wijziging | Waarom |
|---|---|
| `Lawn` bewaart de planten in een 5x9-grid; `World::plants` is weg | Zonnebloemen moeten op rij en kolom aan de beurt komen voor de zon-id's |
| `onPeaPass(Projectile&)` in plaats van `onPeaPass(PeaKind)` | De Torchwood moet zijn `damage_multiplier` kunnen doorgeven |
| `Projectile` draagt `slow`-gegevens | Een frozen pea moet `slow_factor` en `slow_duration` meegeven |
| `Zombie::kill(DeathCause)` | Explosies en maaiers negeren armour; een maaier geeft geen beloning |
| `Score::onLevelCleared()` is weg, er is een `LevelCleared`-event | De score verandert volgens de opdracht via events |
| `Event` krijgt `lane`, `entityId` en `cause` | `value` moest beloning, zon-id en rij tegelijk zijn |
| `TraceObserver::setTick()` | Trace-regels hebben een tick nodig, en entities kennen de tick niet |
| Basic, Conehead en Buckethead worden één `Zombie` | Ze verschillen alleen in data uit `stats.json` |
| `onArmourLost()`, geen `paperHealth` | De krant is gewoon `armour`; alleen het gevolg verschilt |
| `ShooterPlant` | `Peashooter` en `SnowPea` verschillen bijna alleen in hun erwt |
| `ZombieState::update` geeft de volgende state terug | `setState` in een state zou het lopende object vernietigen |
| `StateManager` voert wissels uit via `applyPending()` | Zelfde probleem bij `pop()` vanuit een state |
| `ErrorState`, `Button`, `Animation`, `EntityView.cpp` | Configuratiefouten tonen; geen dubbele code in menu's en views |
| `headless/` is een library plus `main.cpp` | Tests kunnen `HeadlessFactory` en `ReplayParser` gebruiken |

## Ontwerpregels bij deze diagrammen

- **Tick-volgorde in `World::update`:** eerst valt de zon uit de lucht, daarna de planten via het grid. Zo krijgen de zon-id's de volgorde uit de opdracht.
- **Stervende zombies:** een zombie in `DyingState` telt voor de logica meteen als dood: geen botsingen meer, en hij houdt het einde van het level niet tegen. De animatie speelt alleen in de view.
- **Tekenvolgorde:** rij per rij, en per rij maaier, planten, zombies, erwten. Daarom geeft `EntityView` zijn rij en laag door.
- **Namen:** de omzetting tussen enum en identifier staat in één tabel in `Types.h`.
- **Willekeur:** visuele effecten gebruiken een eigen generator, nooit `Random`.
- **Eenheden:** `ConfigLoader` rekent de config (cellen per seconde, seconden) bij het inlezen om naar wereldeenheden per tick en ticks. `ZombieStats` en de modellen kennen alleen die omgerekende waarden.
- **Beloning:** `reward` staat in `ZombieStats`, niet in `Zombie`: de score zoekt de beloning op per `ZombieType`.

## 1. Modellen

```mermaid
classDiagram
    direction TB
    class Observer {
        <<interface>>
        +update(const Event&)
    }
    class Event {
        <<struct>>
        +type : EventType
        +identifier : string_view
        +x, y : float
        +value : int
        +lane : int
        +entityId : int
        +cause : DeathCause
    }
    class Subject {
        -observers : vector‹weak_ptr‹Observer››
        +addObserver(const shared_ptr‹Observer›&)
        #notifyObservers(const Event&)
    }
    class EntityModel {
        <<abstract>>
        #position : Vec2
        #width, height : float
        #dead : bool
        +update(WorldContext&)
        +getHitbox() Rect
        +getPosition() Vec2
        +isDead() bool
    }
    class Plant {
        <<abstract>>
        #cell : Cell
        #health : int
        +takeDamage(int)
        +onZombieContact(WorldContext&)
        +onPeaPass(Projectile&)
    }
    class ShooterPlant {
        <<abstract>>
        -fireTicksLeft : int
        -damage : int
        +update(WorldContext&)
        #makeShot() Shot
    }
    class Zombie {
        #identifier : string_view
        #lane : int
        #health, armour : int
        #speed : float
        #biteDamage : int
        #biteInterval : int
        #slowTicksLeft : int
        #slowFactor : float
        -state : unique_ptr‹ZombieState›
        +Zombie(Vec2, float width, float height, int lane, const ZombieStats&)
        +takeDamage(int)
        +kill(DeathCause)
        +applySlow(float factor, int ticks)
        +update(WorldContext&)
        +onReachPlant()
        +getBiteDamage() int
        +getLane() int
        #onArmourLost()
    }
    class ZombieState {
        <<abstract>>
        +update(Zombie&, WorldContext&) unique_ptr‹ZombieState›
        +getName() string_view
    }
    class Projectile {
        #lane : int
        #damage : int
        #kind : PeaKind
        #slow : SlowEffect
        +makeFire(float multiplier)
        +makeNormal()
    }
    class Sun {
        #id : int
        #ticksLeft : int
    }
    class LawnMower {
        #lane : int
        #mode : MowerMode
    }
    class PoleVaultingZombie {
        -hasPole : bool
        +onReachPlant()
    }
    class NewspaperZombie {
        -angry : bool
        #onArmourLost()
    }
    class Torchwood {
        -multiplier : float
        +onPeaPass(Projectile&)
    }
    class PotatoMine {
        -armTicksLeft : int
        +onZombieContact(WorldContext&)
    }
    class Sunflower
    class Peashooter
    class SnowPea
    class WallNut
    class CherryBomb
    class WalkingState
    class EatingState
    class VaultingState
    class DyingState

    Subject ..> Observer : notifies
    Observer ..> Event
    Subject <|-- EntityModel
    EntityModel <|-- Plant
    EntityModel <|-- Zombie
    EntityModel <|-- Projectile
    EntityModel <|-- Sun
    EntityModel <|-- LawnMower
    Plant <|-- Sunflower
    Plant <|-- ShooterPlant
    ShooterPlant <|-- Peashooter
    ShooterPlant <|-- SnowPea
    Plant <|-- WallNut
    Plant <|-- PotatoMine
    Plant <|-- CherryBomb
    Plant <|-- Torchwood
    Zombie <|-- PoleVaultingZombie
    Zombie <|-- NewspaperZombie
    Zombie *-- ZombieState
    ZombieState <|-- WalkingState
    ZombieState <|-- EatingState
    ZombieState <|-- VaultingState
    ZombieState <|-- DyingState
```

## 2. World en Commands

```mermaid
classDiagram
    direction TB
    class WorldContext {
        <<interface>>
        +hasZombieAhead(int lane, float x) bool
        +spawnProjectile(const Shot&)
        +spawnSun(Vec2)
        +explode(Cell center, int radius)
    }
    class World {
        -zombies : vector‹unique_ptr‹Zombie››
        -projectiles : vector‹unique_ptr‹Projectile››
        -suns : vector‹unique_ptr‹Sun››
        -mowers : vector‹unique_ptr‹LawnMower››
        -lawn : Lawn
        -seedBank : SeedBank
        -waves : WaveSpawner
        -factory : shared_ptr‹AbstractFactory›
        -observers : vector‹shared_ptr‹Observer››
        -stats : shared_ptr‹const Stats›
        -tick : int
        -nextSunId : int
        +addObserver(shared_ptr‹Observer›)
        +plant(PlantType, Cell)
        +shovel(Cell)
        +collectSun(int id)
        +update()
        +isCleared() bool
        +isLost() bool
        +getProgress() float
        +getTick() int
        +getSeedBank() const SeedBank&
        -resolveProjectiles()
        -resolveZombiesVsPlants()
        -resolveMowers()
        -removeDead()
    }
    class Lawn {
        -grid : array‹array‹unique_ptr‹Plant›, 9›, 5›
        +cellToWorld(Cell)$ Vec2
        +worldToCell(Vec2)$ optional‹Cell›
        +plantAt(Cell) Plant*
        +place(Cell, unique_ptr‹Plant›&&)
        +remove(Cell)
        +forEachPlant(function)
    }
    class ModelFactory {
        -stats : shared_ptr‹const Stats›
        +makePlant(PlantType, Cell) unique_ptr‹Plant›
        +makeZombie(ZombieType, int lane) unique_ptr‹Zombie›
        +makeProjectile(const Shot&) unique_ptr‹Projectile›
        +makeSun(...) unique_ptr‹Sun›
        +makeLawnMower(int lane) unique_ptr‹LawnMower›
    }
    class SeedBank {
        -packets : vector‹SeedPacket›
        -sun : int
        +canPlant(PlantType) bool
        +buy(PlantType)
        +addSun(int)
        +update()
    }
    class SeedPacket {
        <<struct>>
        +type : PlantType
        +cost : int
        +cooldownTicks : int
        +ticksLeft : int
    }
    class WaveSpawner {
        -waves : vector‹Wave›
        -nextWave : size_t
        +spawnsAt(int tick) vector‹SpawnRequest›
        +isFinished() bool
    }
    class AbstractFactory {
        <<interface>>
        +createPlant(PlantType, Cell) unique_ptr‹Plant›
        +createZombie(ZombieType, int lane) unique_ptr‹Zombie›
        +createProjectile(const Shot&) unique_ptr‹Projectile›
        +createSun(int id, Vec2, bool falling) unique_ptr‹Sun›
        +createLawnMower(int lane) unique_ptr‹LawnMower›
    }
    class Command {
        <<interface>>
        +execute(World&)
    }
    class PlantCommand {
        -type : PlantType
        -cell : Cell
    }
    class ShovelCommand {
        -cell : Cell
    }
    class CollectSunCommand {
        -id : int
    }

    WorldContext <|.. World
    World *-- Lawn
    World *-- SeedBank
    World *-- WaveSpawner
    World o-- AbstractFactory
    SeedBank *-- SeedPacket
    AbstractFactory ..> ModelFactory : creates models
    Command <|.. PlantCommand
    Command <|.. ShovelCommand
    Command <|.. CollectSunCommand
    Command ..> World : calls
```

## 3. Score, singletons, config en exceptions

```mermaid
classDiagram
    direction TB
    class Observer {
        <<interface>>
        +update(const Event&)
    }
    class Score {
        -current : int
        -rules : ScoreRules
        +update(const Event&)
        +getCurrent() int
        +reset()
    }
    class HighscoreTable {
        -path : string
        -top : array‹int, 5›
        +load()
        +save()
        +submit(int score)
        +getTop() const array‹int, 5›&
    }
    class Random {
        <<singleton>>
        -engine : mt19937
        -Random()
        +getInstance()$ Random&
        +seed(unsigned)
        +intBetween(int, int) int
        +floatBetween(float, float) float
    }
    class Stopwatch {
        <<singleton>>
        -last : time_point
        -Stopwatch()
        +getInstance()$ Stopwatch&
        +restart()
        +getDeltaTime() double
    }
    class ConfigLoader {
        +loadStats(string_view path)$ Stats
        +loadLevel(string_view path, const Stats&)$ LevelConfig
    }
    class Stats {
        <<struct>>
        +sun : SunStats
        +projectileSpeed : float
        +mowerSpeed : float
        +plants : map‹PlantType, PlantStats›
        +zombies : map‹ZombieType, ZombieStats›
        +score : ScoreRules
    }
    class ZombieStats {
        <<struct>>
        +health : int
        +armour : int
        +speed : float
        +biteDamage : int
        +biteInterval : int
        +reward : int
    }
    class LevelConfig {
        <<struct>>
        +startingSun : int
        +skySunInterval : int
        +plants : vector‹PlantType›
        +waves : vector‹Wave›
    }
    class PvzError {
        <<exception>>
    }
    class ConfigError {
        <<exception>>
        +file : string
        +key : string
    }
    class InvalidActionError {
        <<exception>>
    }
    class ReplayError {
        <<exception>>
        +line : int
    }

    Observer <|.. Score
    ConfigLoader ..> Stats : creates
    Stats *-- ZombieStats
    ConfigLoader ..> LevelConfig : creates
    ConfigLoader ..> ConfigError : throws
    runtime_error <|-- PvzError
    PvzError <|-- ConfigError
    PvzError <|-- InvalidActionError
    PvzError <|-- ReplayError
```

## 4. Weergave, states en headless

```mermaid
classDiagram
    direction TB
    class Game {
        -window : RenderWindow
        -context : GameContext
        -stateManager : StateManager
        +run()
    }
    class GameContext {
        <<struct>>
        +window : RenderWindow&
        +stats : shared_ptr‹const Stats›
        +score : shared_ptr‹Score›
        +highscores : HighscoreTable
        +atlas : TextureAtlas
        +font : Font
    }
    class StateManager {
        -stack : vector‹unique_ptr‹State››
        -pending : vector‹StackAction›
        +push(unique_ptr‹State›&&)
        +pop()
        +replace(unique_ptr‹State›&&)
        +handleEvent(const sf::Event&)
        +update(double dt)
        +render()
        +applyPending()
    }
    class State {
        <<abstract>>
        #manager : StateManager&
        #context : GameContext&
        +handleEvent(const sf::Event&)
        +update(double dt)
        +render()
    }
    class LevelState {
        -world : unique_ptr‹World›
        -views : vector‹shared_ptr‹EntityView››
        -camera : Camera
        -hud : Hud
        -input : LevelInput
        -levelIndex : int
    }
    class ErrorState {
        -message : string
    }
    class Button {
        -bounds : FloatRect
        -label : string
        +contains(Vector2f pixel) bool
        +draw(RenderWindow&, const Font&)
    }
    class LevelInput {
        -selected : optional‹Tool›
        +onClick(Vector2f pixel) unique_ptr‹Command›
    }
    class Hud {
        +draw(RenderWindow&, const World&)
        +packetAt(Vector2f pixel) optional‹Tool›
    }
    class ConcreteFactory {
        -atlas : const TextureAtlas&
        -camera : const Camera&
        -models : ModelFactory
        -onViewCreated : ViewCallback
        +createPlant(PlantType, Cell) unique_ptr‹Plant›
        +createZombie(ZombieType, int) unique_ptr‹Zombie›
    }
    class Camera {
        -windowWidth, windowHeight : float
        +toPixel(Vec2) Vector2f
        +toWorld(Vector2f) Vec2
    }
    class EntityView {
        <<abstract>>
        #sprite : Sprite
        #animation : Animation
        #x, y : float
        #flashTime : double
        #finished : bool
        +update(const logic::Event&)
        +animate(double dt)
        +draw(RenderWindow&, const Camera&)
        +getDrawOrder() pair‹int, int›
        +isFinished() bool
    }
    class Animation {
        -clip : const AnimationClip*
        -time : double
        +play(const AnimationClip&)
        +advance(double dt)
        +currentFrame() IntRect
        +isDone() bool
    }
    class TextureAtlas {
        +load(string_view path)
        +getClip(string_view name) const AnimationClip&
    }
    class ReplayRunner {
        -world : unique_ptr‹World›
        -commands : vector‹TimedCommand›
        +run() int
    }
    class ReplayParser {
        +parse(string_view path)$ vector‹TimedCommand›
    }
    class TraceObserver {
        -tick : int
        +setTick(int)
        +update(const logic::Event&)
    }
    class SummaryObserver {
        -kills : map‹ZombieType, int›
        -usedMowers : vector‹int›
        +update(const logic::Event&)
        +print(ostream&)
    }
    class HeadlessFactory
    class MenuState
    class PausedState
    class LevelClearedState
    class GameEndState
    class PlantView
    class ZombieView
    class ProjectileView
    class SunView
    class LawnMowerView

    Game *-- GameContext
    Game *-- StateManager
    StateManager *-- State : stack
    State <|-- MenuState
    State <|-- LevelState
    State <|-- PausedState
    State <|-- LevelClearedState
    State <|-- GameEndState
    State <|-- ErrorState
    MenuState *-- Button
    LevelState *-- Camera
    LevelState *-- Hud
    LevelState *-- LevelInput
    LevelState o-- EntityView
    LevelState ..> ConcreteFactory : creates
    ConcreteFactory ..> EntityView : creates
    EntityView *-- Animation
    EntityView <|-- PlantView
    EntityView <|-- ZombieView
    EntityView <|-- ProjectileView
    EntityView <|-- SunView
    EntityView <|-- LawnMowerView
    Animation ..> TextureAtlas
    ReplayRunner ..> ReplayParser
    ReplayRunner ..> HeadlessFactory : creates
    ReplayRunner ..> TraceObserver
    ReplayRunner ..> SummaryObserver
```

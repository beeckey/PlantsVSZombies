#ifndef PVZ_LOGIC_CORE_TYPES_H
#define PVZ_LOGIC_CORE_TYPES_H
#include <string_view>
#include <array>
#include <optional>
#include <cmath>

namespace logic {

    // ENUMS ============================================================================================
    enum class DeathCause {Plant, Explosion, LawnMower};
    enum class ZombieType {Basic, Conehead, Buckethead, PoleVaulting, Newspaper};
    enum class PlantType {Sunflower, Peashooter, SnowPea, WallNut, PotatoMine, CherryBomb, Torchwood};
    enum class ProjectileType {Normal, Frozen, Fire};

    // ZOMBIE NAMES (ZombieType <-> identifier) =========================================================
    struct ZombieName {
        ZombieType type;
        std::string_view name;
    };

    inline constexpr std::array<ZombieName, 5> zombieNames{{
        {ZombieType::Basic, "Basic"},
        {ZombieType::Conehead, "Conehead"},
        {ZombieType::Buckethead, "Buckethead"},
        {ZombieType::PoleVaulting, "PoleVaulting"},
        {ZombieType::Newspaper, "Newspaper"}
        }};

    inline std::optional<ZombieType> zombieTypeFromName(std::string_view name) {
        for (const ZombieName& entry : zombieNames) {
            if (entry.name == name) {
                return entry.type;
            }
        }
        return std::nullopt;
    }

    inline std::string_view zombieName(ZombieType type) {
        for (const ZombieName& entry : zombieNames) {
            if (entry.type == type) {
                return entry.name;
            }
        }
        return "";
    }

    // PLANT NAMES (PlantType <-> identifier) ==========================================================
    struct PlantName {
        PlantType type;
        std::string_view name;
    };

    inline constexpr std::array<PlantName, 7> plantNames{{
    {PlantType::Sunflower, "Sunflower"},
    {PlantType::Peashooter, "Peashooter"},
    {PlantType::SnowPea, "SnowPea"},
    {PlantType::WallNut, "WallNut"},
    {PlantType::PotatoMine, "PotatoMine"},
    {PlantType::CherryBomb, "CherryBomb"},
    {PlantType::Torchwood, "Torchwood"},
        }};

    inline std::optional<PlantType> plantTypeFromName(std::string_view name) {
        for (const PlantName& entry : plantNames) {
            if (entry.name == name) {
                return entry.type;
            }
        }
        return std::nullopt;
    }

    inline std::string_view plantName(PlantType type) {
        for (const PlantName& entry : plantNames) {
            if (entry.type == type) {
                return entry.name;
            }
        }
        return "";
    }

    // PROJECTILE NAMES (only for the events: the config never names a pea) ===========================
    // The name of a kind of pea ("Normal", "Frozen", "Fire"), so a view knows which sprite to show.
    inline std::string_view projectileName(ProjectileType type) {
        switch (type) {
            case ProjectileType::Normal:
                return "Normal";
            case ProjectileType::Fire:
                return "Fire";
            case ProjectileType::Frozen:
                return "Frozen";
        }
        return "";
    }

    // GRID AND TIME CONSTANTS ==========================================================================
    inline constexpr int TICKS_PER_SECOND = 60;
    inline constexpr int COLUMNS = 9;
    inline constexpr int ROWS = 5;
    inline constexpr float CELL_WIDTH = 2.0f / COLUMNS;
    inline constexpr float CELL_HEIGHT = 2.0f / ROWS;

    // UNIT CONVERSIONS (config units -> world units and ticks) =========================================
    inline float cellsPerSecondToWorldPerTick(float cellsPerSecond) {
        return cellsPerSecond * CELL_WIDTH / TICKS_PER_SECOND;
    }

    inline float verticalCellsPerSecondToWorldPerTick(float cellsPerSecond) {
        return cellsPerSecond * CELL_HEIGHT / TICKS_PER_SECOND;
    }


    inline int secondsToTicks(float seconds) {
        return static_cast<int>(std::lround(seconds * TICKS_PER_SECOND));
    }

    // GEOMETRY =========================================================================================
    struct Vec2 {
        float x = 0.0f;
        float y = 0.0f;
    };

    // One cell of the lawn: row 0 is the top lane, column 0 the leftmost column.
    struct Cell {
        int row = 0;
        int column = 0;

        bool operator==(const Cell& other) const = default;
    };

    struct Rect {
        Vec2 topLeft;
        float width = 0.0f;
        float height = 0.0f;

        [[nodiscard]] float left() const {return topLeft.x;}
        [[nodiscard]] float right() const {return topLeft.x + width;}
        [[nodiscard]] float top() const {return topLeft.y;}
        [[nodiscard]] float bottom() const {return topLeft.y + height;}

        [[nodiscard]] bool intersects(const Rect& hitbox2) const {
            // overlap on the x-axis
            return left() < hitbox2.right() && right() > hitbox2.left() &&
                   // overlap on the y-axis
                   top() < hitbox2.bottom() && bottom() > hitbox2.top();
        }
    };

    // SHOTS ============================================================================================
    // What a ShooterPlant gives to WorldContext::spawnProjectile; the World makes a Projectile of it.
    struct Shot {
        int damage = 0;
        int lane = 0;
        ProjectileType type = ProjectileType::Normal;
        float slowFactor = 1.0f;
        int slowDuration = 0;
        Vec2 position;
    };


} // namespace logic

#endif // PVZ_LOGIC_CORE_TYPES_H
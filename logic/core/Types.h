#ifndef PVZ_LOGIC_CORE_TYPES_H
#define PVZ_LOGIC_CORE_TYPES_H

namespace logic {

    struct Vec2 {
        float x = 0.0f;
        float y = 0.0f;
    };

    struct Rect {
        Vec2 topLeft;
        float height = 0.0f;
        float width = 0.0f;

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


} // namespace logic

#endif // PVZ_LOGIC_CORE_TYPES_H
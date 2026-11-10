#include "logic/core/Types.h"
#include "tests/TestHelpers.h"

#include <string>

using logic::Rect;
using tests::almostEqual;
using tests::check;

namespace {

// Makes a Rect from its top-left corner and size.
Rect makeRect(float left, float top, float width, float height) {
    Rect rect;
    rect.topLeft.x = left;
    rect.topLeft.y = top;
    rect.width = width;
    rect.height = height;
    return rect;
}

void testEdges() {
    const Rect rect = makeRect(1.0f, 2.0f, 3.0f, 4.0f);
    check(almostEqual(rect.left(), 1.0f), "Rect left");
    check(almostEqual(rect.right(), 4.0f), "Rect right");
    check(almostEqual(rect.top(), 2.0f), "Rect top");
    check(almostEqual(rect.bottom(), 6.0f), "Rect bottom");
}

// Every case is checked in both directions: a with b and b with a.
void checkIntersects(const Rect& a, const Rect& b, bool expected, const std::string& name) {
    check(a.intersects(b) == expected, name + " (a with b)");
    check(b.intersects(a) == expected, name + " (b with a)");
}

void testIntersects() {
    const Rect square = makeRect(0.0f, 0.0f, 1.0f, 1.0f);

    checkIntersects(square, makeRect(0.0f, 0.0f, 1.0f, 1.0f), true, "identical");
    checkIntersects(makeRect(0.0f, 0.0f, 2.0f, 2.0f), makeRect(1.0f, 1.0f, 2.0f, 2.0f), true, "partly overlapping");
    checkIntersects(makeRect(0.0f, 0.0f, 4.0f, 4.0f), makeRect(1.0f, 1.0f, 1.0f, 1.0f), true, "completely inside");
    checkIntersects(square, makeRect(10.0f, 0.0f, 1.0f, 1.0f), false, "same row, far apart");
    checkIntersects(square, makeRect(0.0f, 5.0f, 1.0f, 1.0f), false, "completely below");
    checkIntersects(square, makeRect(1.0f, 0.0f, 1.0f, 1.0f), false, "edges touching");
}

} // namespace

int main() {
    testEdges();
    testIntersects();
    return tests::result();
}

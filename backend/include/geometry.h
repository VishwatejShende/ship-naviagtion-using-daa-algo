#pragma once
#include "models/vector.h"

struct Rectangle {
    float x, y, width, height;
    bool contains(const Vector& point) const {
        return point.x >= x && point.x <= x + width &&
               point.y >= y && point.y <= y + height;
    }
    bool intersects(const Rectangle& other) const {
        return !(other.x > x + width ||
                 other.x + other.width < x ||
                 other.y > y + height ||
                 other.y + other.height < y);
    }
};

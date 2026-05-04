#pragma once
#include "vector.h"
#include "geometry.h"

struct Obstacle {
    Vector position;
    Vector velocity; // For dynamic obstacles
    float radius;
    Rectangle getBounds() const {
        return { position.x - radius, position.y - radius, radius * 2, radius * 2 };
    }
};

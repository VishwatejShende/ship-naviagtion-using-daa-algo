#pragma once
#include <vector>
#include "models/vector.h"

class VectorField {
public:
    VectorField(int width, int height, int resolution);
    Vector getForceAt(const Vector& position) const;
    void update(); // For dynamic fields

private:
    int width;
    int height;
    int resolution;
    std::vector<std::vector<Vector>> field;
};

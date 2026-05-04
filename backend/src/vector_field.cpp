#include "vector_field.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

VectorField::VectorField(int width, int height, int resolution)
    : width(width), height(height), resolution(resolution) {
    // Build a static grid of current vectors; resolution defines cell size.
    if (resolution == 0) return;
    int cols = width / resolution;
    int rows = height / resolution;
    field.resize(cols, std::vector<Vector>(rows));

    // Multi-term wave field: base drift plus layered sinusoidal vortices.
    const float base_speed = 0.003f;
    const float base_dx = base_speed * 1.2f;
    const float base_dy = base_speed * 0.1f;

    struct VortexTerm {
        float fx, fy;
        float px, py;
        float ax, ay;
    };

    // Each term adds a sine-wave push in x and/or y.
    const VortexTerm vortices[] = {
        { 1.5f, 2.0f, 0.0f, 0.5f,  0.0f,           base_speed * 0.8f },
        { 3.0f, 1.0f, 1.0f, 0.0f,  base_speed * 0.4f, 0.0f },
        { 2.1f, 3.3f, 0.7f, 1.1f,  base_speed * 2.0f, base_speed * 1.5f },
        { 4.7f, 1.9f, 2.3f, 0.4f, -base_speed * 1.8f, base_speed * 2.2f },
        { 1.3f, 5.1f, 0.2f, 3.1f,  base_speed * 1.2f, -base_speed * 1.6f },
        { 6.0f, 2.5f, 1.5f, 0.9f, -base_speed * 0.9f, -base_speed * 1.1f },
    };

    for (int i = 0; i < cols; ++i) {
        for (int j = 0; j < rows; ++j) {
            // Sample in normalized space so the field is resolution-independent.
            const float nx = (static_cast<float>(i) + 0.5f) / static_cast<float>(cols);
            const float ny = (static_cast<float>(j) + 0.5f) / static_cast<float>(rows);

            // Start with base drift, then layer vortex contributions.
            float vx = base_dx;
            float vy = base_dy;

            for (const auto& v : vortices) {
                vx += v.ax * std::sin(v.fx * M_PI * nx + v.px);
                vy += v.ay * std::sin(v.fy * M_PI * ny + v.py);
            }

            // Store the final current vector in the grid cell.
            field[i][j] = Vector(vx, vy);
        }
    }
}

Vector VectorField::getForceAt(const Vector& position) const {
    // Convert world position to grid cell, return current if in-bounds.
    if (resolution == 0) return Vector(0, 0);
    int col = static_cast<int>(position.x / resolution);
    int row = static_cast<int>(position.y / resolution);

    int cols = width / resolution;
    int rows = height / resolution;

    if (col >= 0 && col < cols && row >= 0 && row < rows) {
        return field[col][row];
    }
    return Vector(0, 0);
}

void VectorField::update() {
    // Placeholder for time-varying currents; currently static.
}

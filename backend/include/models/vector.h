#pragma once

#include <cmath>

struct Vector {
    float x, y;
    Vector(float x = 0, float y = 0) : x(x), y(y) {}

    Vector operator+(const Vector& other) const { return {x + other.x, y + other.y}; }
    Vector operator-(const Vector& other) const { return {x - other.x, y - other.y}; }
    Vector operator*(float scalar) const { return {x * scalar, y * scalar}; }
    Vector operator/(float scalar) const { return {x / scalar, y / scalar}; }

    float magnitude() const { return std::sqrt(x * x + y * y); }
    Vector normalize() const {
        float mag = magnitude();
        return (mag > 0) ? (*this / mag) : Vector{0, 0};
    }
    float distance(const Vector& other) const {
        return (*this - other).magnitude();
    }
    Vector reflect(const Vector& normal) const {
        float dot_product = this->x * normal.x + this->y * normal.y;
        return *this - normal * 2.0f * dot_product;
    }
};

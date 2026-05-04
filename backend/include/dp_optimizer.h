#pragma once
#include <vector>
#include "models/vector.h"

struct DPMetrics {
    float fuel;
    float time;
    float length;
    float smoothness_heading;
    float smoothness_speed;
};

class DPOptimizer {
public:
    // Calculates the optimal speed profile to minimize fuel.
    static std::vector<float> calculateOptimalSpeed(const std::vector<Vector>& path, const class VectorField& vectorField);
    // Calculates total metrics for a given path and speed profile.
    static DPMetrics calculateMetrics(const std::vector<Vector>& path, const std::vector<float>& speeds, const class VectorField& vectorField);
};

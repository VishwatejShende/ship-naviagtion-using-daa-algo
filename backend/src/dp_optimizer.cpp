#include "dp_optimizer.h"
#include "vector_field.h"
#include <vector>
#include <limits>
#include <algorithm>
#include <cmath>

// Simplified fuel cost function for demonstration
float fuel_cost(const Vector& from, const Vector& to, float speed, const VectorField& field) {
    Vector displacement = to - from;
    float distance = displacement.magnitude();
    if (distance == 0) return 0;
    Vector dir = displacement / distance;

    Vector current = field.getForceAt(from);
    float dot = dir.x * current.x + dir.y * current.y; // Dot product

    // Cost is higher when moving against the current
    float effective_speed = speed - dot;
    return distance * (1 + std::pow(effective_speed, 2));
}

static float heading_smoothness(const std::vector<Vector>& path) {
    if (path.size() < 3) return 0.0f;
    float total = 0.0f;
    for (size_t i = 2; i < path.size(); ++i) {
        Vector a = path[i - 1] - path[i - 2];
        Vector b = path[i] - path[i - 1];
        float a_len = a.magnitude();
        float b_len = b.magnitude();
        if (a_len == 0.0f || b_len == 0.0f) continue;
        float cos_theta = (a.x * b.x + a.y * b.y) / (a_len * b_len);
        cos_theta = std::max(-1.0f, std::min(1.0f, cos_theta));
        total += std::acos(cos_theta);
    }
    return total;
}

static float speed_smoothness(const std::vector<float>& speeds) {
    if (speeds.size() < 2) return 0.0f;
    float total = 0.0f;
    for (size_t i = 1; i < speeds.size(); ++i) {
        total += std::abs(speeds[i] - speeds[i - 1]);
    }
    return total;
}

std::vector<float> DPOptimizer::calculateOptimalSpeed(const std::vector<Vector>& path, const VectorField& vectorField) {
    int n = path.size();
    if (n < 2) return {};

    std::vector<float> dp(n, std::numeric_limits<float>::max());
    std::vector<int> prev_waypoint(n, -1);
    std::vector<float> speed_choice(n, 0.0f);

    dp[0] = 0;
    float speeds[] = {1.0f, 2.0f, 3.0f}; // Slow, Medium, Fast

    for (int i = 1; i < n; ++i) {
        for (int j = 0; j < i; ++j) {
            for (float speed : speeds) {
                float cost = fuel_cost(path[j], path[i], speed, vectorField);
                if (dp[j] != std::numeric_limits<float>::max() && dp[j] + cost < dp[i]) {
                    dp[i] = dp[j] + cost;
                    prev_waypoint[i] = j;
                    speed_choice[i] = speed;
                }
            }
        }
    }

    std::vector<float> optimal_speeds;
    int current = n - 1;
    while (current > 0) {
        int prev = prev_waypoint[current];
        for(int k=prev; k < current; ++k) {
             optimal_speeds.push_back(speed_choice[current]);
        }
        current = prev;
    }
    std::reverse(optimal_speeds.begin(), optimal_speeds.end());
    return optimal_speeds;
}

DPMetrics DPOptimizer::calculateMetrics(const std::vector<Vector>& path, const std::vector<float>& speeds, const VectorField& vectorField) {
    DPMetrics metrics{0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    if (path.size() < 2) return metrics;

    for (size_t i = 1; i < path.size(); ++i) {
        const Vector& from = path[i - 1];
        const Vector& to = path[i];
        float distance = (to - from).magnitude();
        metrics.length += distance;

        float speed = (i - 1 < speeds.size()) ? speeds[i - 1] : 0.0f;
        if (speed > 0.0f) {
            metrics.time += distance / speed;
        }
        metrics.fuel += fuel_cost(from, to, speed, vectorField);
    }

    metrics.smoothness_heading = heading_smoothness(path);
    metrics.smoothness_speed = speed_smoothness(speeds);
    return metrics;
}

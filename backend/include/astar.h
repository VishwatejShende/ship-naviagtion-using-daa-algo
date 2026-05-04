#pragma once
#include <vector>
#include "models/vector.h"
#include "models/obstacle.h"

// A* Node
struct AStarNode {
    Vector position;
    float gCost; // Cost from start
    float hCost; // Heuristic cost to end
    AStarNode* parent;

    float fCost() const { return gCost + hCost; }
};

class AStar {
public:
    static std::vector<Vector> findPath(const Vector& start, const Vector& end, const std::vector<Obstacle>& obstacles, const class VectorField& field);
};

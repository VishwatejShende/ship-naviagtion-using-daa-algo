#include "astar.h"
#include "vector_field.h"
#include <vector>
#include <queue>
#include <cmath>
#include <unordered_map>
#include <algorithm>

// For the priority queue
using NodePtr = AStarNode*;
struct CompareNode {
    bool operator()(const NodePtr& a, const NodePtr& b) const {
        return a->fCost() > b->fCost();
    }
};

// Heuristic function (Euclidean distance)
float heuristic(const Vector& a, const Vector& b) {
    return std::sqrt(std::pow(a.x - b.x, 2) + std::pow(a.y - b.y, 2));
}

std::vector<Vector> AStar::findPath(const Vector& start, const Vector& end, const std::vector<Obstacle>& obstacles, const VectorField& field) {
    std::priority_queue<NodePtr, std::vector<NodePtr>, CompareNode> openSet;
    std::unordered_map<int, NodePtr> allNodes;

    auto to_grid = [&](const Vector& v) {
        return static_cast<int>(v.y) * 1000 + static_cast<int>(v.x);
    };

    NodePtr startNode = new AStarNode{start, 0.0f, heuristic(start, end), nullptr};
    openSet.push(startNode);
    allNodes[to_grid(start)] = startNode;

    std::vector<Vector> path;

    while (!openSet.empty()) {
        NodePtr current = openSet.top();
        openSet.pop();

        if (heuristic(current->position, end) < 10.0f) { // Close enough
            while (current != nullptr) {
                path.push_back(current->position);
                current = current->parent;
            }
            std::reverse(path.begin(), path.end());
            break;
        }

        // Explore neighbors (8 directions)
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                if (dx == 0 && dy == 0) continue;

                Vector neighborPos = {current->position.x + dx * 10, current->position.y + dy * 10};
                
                // Simple collision check
                bool collision = false;
                for(const auto& obs : obstacles) {
                    if (heuristic(neighborPos, obs.position) < obs.radius) {
                        collision = true;
                        break;
                    }
                }
                if(collision) continue;

                float gCost = current->gCost + heuristic({0,0}, {float(dx*10), float(dy*10)});
                
                int grid_key = to_grid(neighborPos);
                if (allNodes.find(grid_key) == allNodes.end() || gCost < allNodes[grid_key]->gCost) {
                    NodePtr neighborNode = (allNodes.find(grid_key) != allNodes.end()) ? allNodes[grid_key] : new AStarNode();
                    neighborNode->parent = current;
                    neighborNode->position = neighborPos;
                    neighborNode->gCost = gCost;
                    neighborNode->hCost = heuristic(neighborPos, end);
                    
                    if (allNodes.find(grid_key) == allNodes.end()) {
                       allNodes[grid_key] = neighborNode;
                       openSet.push(neighborNode);
                    }
                }
            }
        }
    }

    // Cleanup allocated nodes
    for(auto const& [key, val] : allNodes) {
        delete val;
    }

    return path;
}

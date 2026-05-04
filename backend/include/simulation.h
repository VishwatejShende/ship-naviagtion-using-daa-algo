#pragma once
#include <vector>
#include <stack>
#include <memory>
#include "models/ship.h"
#include "models/obstacle.h"
#include "vector_field.h"
#include "quadtree.h"
#include "command.h"

class Simulation {
public:
    Simulation(int width, int height);
    void update();
    void addObstacle(const Obstacle& obstacle);
    void setShipDestination(const Vector& destination);
    void undo();

    // Getters for rendering
    const Ship& getShip() const;
    const std::vector<Obstacle>& getObstacles() const;
    const VectorField& getVectorField() const;
    const std::vector<Vector>& getPath() const;

private:
    int width, height;
    Ship ship;
    Vector ship_destination;
    std::vector<Obstacle> obstacles;
    VectorField vectorField;
    std::unique_ptr<Quadtree> quadtree;
    std::vector<Vector> path;

    std::stack<std::unique_ptr<Command>> undo_stack;
    std::stack<std::unique_ptr<Command>> redo_stack;
};

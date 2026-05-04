#include "simulation.h"
#include "astar.h"
#include <iostream>

Simulation::Simulation(int width, int height)
    : width(width), height(height), vectorField(width, height, 20) {
    ship = {{50, 50}, {0, 0}, 10.0f};
    ship_destination = { (float)width - 50, (float)height - 50 };
    quadtree = std::make_unique<Quadtree>(0, Rectangle{0, 0, (float)width, (float)height});
    
    // Add some initial obstacles
    obstacles.push_back({{150, 150}, {0.1f, 0.2f}, 20.0f});
    obstacles.push_back({{300, 400}, {-0.2f, 0.1f}, 30.0f});
    obstacles.push_back({{500, 200}, {0.0f, 0.3f}, 25.0f});
}

void Simulation::update() {
    // 1. Update dynamic obstacle positions
    for (auto& obs : obstacles) {
        obs.position = obs.position + obs.velocity;
        if (obs.position.x < 0 || obs.position.x > width) obs.velocity.x *= -1;
        if (obs.position.y < 0 || obs.position.y > height) obs.velocity.y *= -1;
    }

    // 2. Update Quadtree
    quadtree->clear();
    for (auto& obs : obstacles) {
        quadtree->insert(&obs);
    }

    // 3. Recalculate path if needed (e.g., every 60 frames)
    static int frame_count = 0;
    if (frame_count % 60 == 0) {
        path = AStar::findPath(ship.position, ship_destination, obstacles, vectorField);
    }
    frame_count++;

    // 4. Follow path and apply forces
    if (!path.empty()) {
        Vector target = path[0];
        if (ship.position.distance(target) < 5.0f) {
            path.erase(path.begin());
            if (!path.empty()) {
                target = path[0];
            }
        }
        Vector desired_velocity = (target - ship.position).normalize() * 2.0f;
        Vector steering = desired_velocity - ship.velocity;
        
        ship.velocity = ship.velocity + steering;
    }
    
    // Apply ocean current
    ship.velocity = ship.velocity + vectorField.getForceAt(ship.position);

    // Clamp velocity
    if (ship.velocity.magnitude() > 2.0f) {
        ship.velocity = ship.velocity.normalize() * 2.0f;
    }

    // 5. Update ship position
    ship.position = ship.position + ship.velocity;

    // 6. Check for collisions
    std::vector<Obstacle*> nearby_obstacles;
    quadtree->retrieve(nearby_obstacles, &obstacles[0]); // Dummy obstacle to get context
    for (auto* obs : nearby_obstacles) {
        if (ship.position.distance(obs->position) < ship.radius + obs->radius) {
            // Simple collision response: bounce off
            Vector normal = (ship.position - obs->position).normalize();
            ship.velocity = ship.velocity.reflect(normal);
        }
    }
}

void Simulation::addObstacle(const Obstacle& obstacle) {
    obstacles.push_back(obstacle);
}

void Simulation::setShipDestination(const Vector& destination) {
    ship_destination = destination;
}

void Simulation::undo() {
    if (!undo_stack.empty()) {
        undo_stack.top()->undo();
        redo_stack.push(std::move(undo_stack.top()));
        undo_stack.pop();
    }
}

const Ship& Simulation::getShip() const { return ship; }
const std::vector<Obstacle>& Simulation::getObstacles() const { return obstacles; }
const VectorField& Simulation::getVectorField() const { return vectorField; }
const std::vector<Vector>& Simulation::getPath() const { return path; }

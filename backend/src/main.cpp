#include "simulation.h"
#include <emscripten.h>

std::unique_ptr<Simulation> sim;

extern "C" {

EMSCRIPTEN_KEEPALIVE
void init_simulation(int width, int height) {
    sim = std::make_unique<Simulation>(width, height);
}

EMSCRIPTEN_KEEPALIVE
void update_simulation() {
    if (sim) {
        sim->update();
    }
}

EMSCRIPTEN_KEEPALIVE
const Ship* get_ship() {
    if (sim) {
        return &sim->getShip();
    }
    return nullptr;
}

EMSCRIPTEN_KEEPALIVE
const Obstacle* get_obstacles() {
    if (sim) {
        return sim->getObstacles().data();
    }
    return nullptr;
}

EMSCRIPTEN_KEEPALIVE
int get_obstacle_count() {
    if (sim) {
        return sim->getObstacles().size();
    }
    return 0;
}

EMSCRIPTEN_KEEPALIVE
const Vector* get_path() {
    if (sim) {
        return sim->getPath().data();
    }
    return nullptr;
}

EMSCRIPTEN_KEEPALIVE
int get_path_count() {
    if (sim) {
        return sim->getPath().size();
    }
    return 0;
}

EMSCRIPTEN_KEEPALIVE
void set_destination(float x, float y) {
    if (sim) {
        sim->setShipDestination({x, y});
    }
}

} // extern "C"

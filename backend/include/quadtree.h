#pragma once
#include <memory>
#include <vector>
#include "models/obstacle.h"
#include "geometry.h"


class Quadtree {
public:
    Quadtree(int level, Rectangle bounds);
    void clear();
    void insert(Obstacle* obstacle);
    void retrieve(std::vector<Obstacle*>& returnObjects, Obstacle* obstacle);

private:
    const int MAX_OBJECTS = 10;
    const int MAX_LEVELS = 5;

    int level;
    Rectangle bounds;
    std::vector<Obstacle*> objects;
    std::vector<Quadtree> nodes;

    void split();
    int getIndex(Obstacle* obstacle);
};

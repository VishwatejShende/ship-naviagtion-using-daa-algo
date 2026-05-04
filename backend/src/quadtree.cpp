#include "quadtree.h"

Quadtree::Quadtree(int level, Rectangle bounds) : level(level), bounds(bounds) {}

void Quadtree::clear() {
    objects.clear();
    nodes.clear();
}

void Quadtree::split() {
    float subWidth = bounds.width / 2;
    float subHeight = bounds.height / 2;
    float x = bounds.x;
    float y = bounds.y;

    nodes.emplace_back(level + 1, Rectangle{x + subWidth, y, subWidth, subHeight});
    nodes.emplace_back(level + 1, Rectangle{x, y, subWidth, subHeight});
    nodes.emplace_back(level + 1, Rectangle{x, y + subHeight, subWidth, subHeight});
    nodes.emplace_back(level + 1, Rectangle{x + subWidth, y + subHeight, subWidth, subHeight});
}

int Quadtree::getIndex(Obstacle* obstacle) {
    int index = -1;
    Rectangle pRect = obstacle->getBounds();
    float verticalMidpoint = bounds.x + (bounds.width / 2);
    float horizontalMidpoint = bounds.y + (bounds.height / 2);

    bool topQuadrant = (pRect.y < horizontalMidpoint && pRect.y + pRect.height < horizontalMidpoint);
    bool bottomQuadrant = (pRect.y > horizontalMidpoint);

    if (pRect.x < verticalMidpoint && pRect.x + pRect.width < verticalMidpoint) {
        if (topQuadrant) {
            index = 1;
        } else if (bottomQuadrant) {
            index = 2;
        }
    } else if (pRect.x > verticalMidpoint) {
        if (topQuadrant) {
            index = 0;
        } else if (bottomQuadrant) {
            index = 3;
        }
    }
    return index;
}

void Quadtree::insert(Obstacle* obstacle) {
    if (!nodes.empty()) {
        int index = getIndex(obstacle);
        if (index != -1) {
            nodes[index].insert(obstacle);
            return;
        }
    }

    objects.push_back(obstacle);

    if (objects.size() > MAX_OBJECTS && level < MAX_LEVELS) {
        if (nodes.empty()) {
            split();
        }
        int i = 0;
        while (i < objects.size()) {
            int index = getIndex(objects[i]);
            if (index != -1) {
                nodes[index].insert(objects[i]);
                objects.erase(objects.begin() + i);
            } else {
                i++;
            }
        }
    }
}

void Quadtree::retrieve(std::vector<Obstacle*>& returnObjects, Obstacle* obstacle) {
    int index = getIndex(obstacle);
    if (index != -1 && !nodes.empty()) {
        nodes[index].retrieve(returnObjects, obstacle);
    }
    returnObjects.insert(returnObjects.end(), objects.begin(), objects.end());
}

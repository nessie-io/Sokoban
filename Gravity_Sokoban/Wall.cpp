#include "Wall.h"
#include <iostream>

// Author: Farooq
Wall::Wall() : BoardObject(Vector2D(), 0, true, false) {}

Wall::Wall(const Vector2D& pos, int layer) : BoardObject(pos, layer, true, false) {}

void Wall::draw() const {
    std::cout << "#";
}

void Wall::update(Level&) {
}

void Wall::OnInteract(Player&, Level&) {}

BoardObject* Wall::clone() const {
    return new Wall(*this);
}

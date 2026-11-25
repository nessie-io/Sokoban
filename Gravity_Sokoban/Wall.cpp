#include "Wall.h"
#include <iostream>

Wall::Wall() : BoardObject(Vector2D(), 0, true, false) {}

Wall::Wall(const Vector2D& pos, int layer) : BoardObject(pos, layer, true, false){}

void Wall::draw() const {
    std::cout << "W";
};

void Wall::update(Level& ){} //Walls nvr change

void Wall:: OnInteract(Player& , Level&){};

BoardObject* Wall::clone() const{
    return new Wall(*this);
};


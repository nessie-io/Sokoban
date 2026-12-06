#include "BoardObject.h"

BoardObject::BoardObject()
    : positionCoordinate(), layer(0), isSolid(false), isMovable(false) {}

BoardObject::BoardObject(const Vector2D& pos, int layer, bool solid, bool movable)
    : positionCoordinate(pos), layer(layer), isSolid(solid), isMovable(movable) {}

BoardObject::~BoardObject() {}

Vector2D BoardObject::getPosition() const {
    return positionCoordinate;
}

int BoardObject::getLayer() const {
    return layer;
}

bool BoardObject::getIsSolid() const {
    return isSolid;
}

bool BoardObject::getIsMovable() const {
    return isMovable;
}

void BoardObject::setPosition(const Vector2D& pos) {
    positionCoordinate = pos;
}

void BoardObject::setLayer(int newLayer) {
    layer = newLayer;
}

void BoardObject::setIsSolid(bool solid) {
    isSolid = solid;
}

void BoardObject::setIsMovable(bool movable) {
    isMovable = movable;
}


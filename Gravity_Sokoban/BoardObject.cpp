#include "BoardObject.h"

BoardObject::BoardObject(){
    Vector2D positionCoordinate();
    layer = 0;
    isSolid = false;
    isMovable = false;
};

BoardObject::BoardObject(const Vector2D& pos, int layer, bool solid, bool movable){
    Vector2D postionCoordinate(pos);
    this -> layer = layer;
    this -> isSolid = solid;
    this -> isMovable =  movable;
};

BoardObject::~BoardObject(){};

Vector2D BoardObject::getPosition() const {
    return positionCoordinate;
};

int BoardObject::getLayer() const {
    return layer;
};

bool BoardObject::getIsSolid() const {
    return isSolid;
};

bool BoardObject::getIsMovable() const {
    return isMovable;
};

void BoardObject::setPosition(const Vector2D& pos){ 
    positionCoordinate = pos;}

void BoardObject::setLayer(int newLayer){
    layer = newLayer;
};

void BoardObject::setIsSolid(bool solid){
    isSolid = solid;
};

void BoardObject::setIsMovable(bool movable){
    isMovable = movable;
};


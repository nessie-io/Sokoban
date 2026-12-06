#include "Box.h"
#include "Level.h"
#include "Player.h"
#include <iostream>

// UPDATED BOX IMPLEMENTATION TO ENFORCE SOKOBAN PUSH INTERACTION
// How & Why:
// Previously Box::OnInteract() was an empty stub. Now, when a Player steps into
// a Box, Level sets the player's pendingMoveDirection and calls Box::OnInteract().
// Box::OnInteract() asks Level::tryPushBox(*this, dir) to validate that the tile
// behind the box is inside bounds, not a Wall, and not occupied by another Box.
// This wires the existing BoardObject::OnInteract() polymorphism directly into
// Sokoban's push mechanics.

// [ITERATION 5 - BOX OBSTACLE STATE HELPERS]
// Why: Supports Lava destruction (`burned`), Water slip (`wet`), and Bush
// 3-consecutive-push release (`recordBushPush`) without breaking existing API.
// How: Initializes obstacle flags to safe defaults and increments bushPushCount
// only when consecutive pushes share the exact same direction vector.
Box::Box()
    : BoardObject(Vector2D(), 0, true, true),
      materialType("wood"),
      weight(1),
      burned(false),
      wet(false),
      bushPushCount(0),
      bushPushDir(0, 0) {}

Box::Box(const Vector2D& pos, int layer, const std::string& materialType, int weight)
    : BoardObject(pos, layer, true, true),
      materialType(materialType),
      weight(weight),
      burned(false),
      wet(false),
      bushPushCount(0),
      bushPushDir(0, 0) {}

const std::string& Box::getMaterialType() const {
    return materialType;
}

int Box::getWeight() const {
    return weight;
}

void Box::setMaterialType(const std::string& newMaterialType) {
    materialType = newMaterialType;
}

void Box::setWeight(int newWeight) {
    weight = newWeight;
}

bool Box::isBurned() const { return burned; }
void Box::setBurned(bool isBurnedNow) { burned = isBurnedNow; }
bool Box::isWet() const { return wet; }
void Box::setWet(bool isWetNow) { wet = isWetNow; }
int Box::getBushPushCount() const { return bushPushCount; }
const Vector2D& Box::getBushPushDir() const { return bushPushDir; }

void Box::setBushState(int count, const Vector2D& dir) {
    bushPushCount = count;
    bushPushDir = dir;
}

int Box::recordBushPush(const Vector2D& dir) {
    if (bushPushDir == dir) {
        ++bushPushCount;
    } else {
        bushPushDir = dir;
        bushPushCount = 1;
    }
    return bushPushCount;
}

void Box::resetBushProgress() {
    bushPushCount = 0;
    bushPushDir = Vector2D(0, 0);
}

void Box::draw() const {
    std::cout << "B";
}

void Box::update(Level&) {
    // Boxes move reactively when pushed via OnInteract().
}

void Box::OnInteract(Player& player, Level& level) {
    level.tryPushBox(*this, player.getPendingMoveDirection());
}

BoardObject* Box::clone() const {
    return new Box(*this);
}

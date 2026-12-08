#include "Door.h"
#include "Level.h"
#include "Player.h"
#include <iostream>

// Author: Farooq
Door::Door()
    : BoardObject(Vector2D(), 0, true, false),
      locked(true),
      targetLevel(2),
      targetLayer(1) {}

Door::Door(const Vector2D& pos, int layer, int targetLevel, int targetLayer)
    : BoardObject(pos, layer, true, false),
      locked(true),
      targetLevel(targetLevel),
      targetLayer(targetLayer) {}

bool Door::isLocked() const { return locked; }

void Door::setLocked(bool isLockedNow) {
    locked = isLockedNow;
    setIsSolid(isLockedNow);
}

int Door::getTargetLevel() const { return targetLevel; }
int Door::getTargetLayer() const { return targetLayer; }

void Door::setTarget(int nextLevel, int nextLayer) {
    targetLevel = nextLevel;
    targetLayer = nextLayer;
}

void Door::draw() const {
    std::cout << (locked ? "D" : "O");
}

void Door::update(Level& level) {
    const bool shouldBeLocked = !level.isSolved();
    if (locked != shouldBeLocked) {
        setLocked(shouldBeLocked);
    }
}

void Door::OnInteract(Player& player, Level& level) {
    update(level);
    if (locked) {
        return;
    }
    (void)player;
    level.enterDoor(*this);
}

BoardObject* Door::clone() const {
    return new Door(*this);
}

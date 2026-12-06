#include "Door.h"
#include "Level.h"
#include "Player.h"
#include <iostream>

// ADDED DOOR IMPLEMENTATION: LOCKS UNTIL ALL BOXES REACH TARGETS, THEN TRANSITIONS Z-LAYER
// How & Why:
// 1. Door starts locked (`locked = true`, `isSolid = true`) on the current level's
//    Z-layer.
// 2. Door::update(Level& level) runs after every move or board edit. It checks
//    `level.isSolved()`: when every box sits on a target pad, it unlocks the door
//    (`locked = false`, `setIsSolid(false)`). If a box is later pulled off a goal
//    pad or removed in the Place Menu, it automatically re-locks (`locked = true`,
//    `setIsSolid(true)`).
// 3. Door::OnInteract(Player& player, Level& level) is called when the player
//    attempts to step onto the door tile:
//    - If locked, it leaves the player blocked and updates the status message.
//    - If unlocked, it updates the player's Z-axis layer (`player.setLayer(targetLayer)`)
//      and asks `level.enterDoor(*this)` to load the connected next-layer level map.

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

bool Door::isLocked() const {
    return locked;
}

void Door::setLocked(bool isLockedNow) {
    locked = isLockedNow;
    setIsSolid(isLockedNow);
}

int Door::getTargetLevel() const {
    return targetLevel;
}

int Door::getTargetLayer() const {
    return targetLayer;
}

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
    // [ITERATION 7] Do NOT touch the player's layer here: `layer` is now the floor
    // the player stands on. enterDoor() loads the next level and places the player
    // on that level's start floor.
    (void)player;
    level.enterDoor(*this);
}

BoardObject* Door::clone() const {
    return new Door(*this);
}
#include "Player.h"
#include <iostream>

// ADDED PLAYER IMPLEMENTATION FOR BOARDOBJECT HIERARCHY
// How & Why:
// Initializes the player as a solid, movable BoardObject on layer 1 (above the
// ground/goal layer 0). When the player attempts to push a Box, Level sets
// pendingMoveDirection on the player before invoking Box::OnInteract(), keeping
// the interaction decoupled and object-oriented.

// [FIX] Default Player starts on floor 0 (ground floor) in the multi-floor Z-axis system.
Player::Player()
    : BoardObject(Vector2D(), 0, true, true),
      pendingMoveDirection(0, 0),
      characterVariant(0) {}

Player::Player(const Vector2D& pos, int layer, int characterVariant)
    : BoardObject(pos, layer, true, true),
      pendingMoveDirection(0, 0),
      characterVariant(characterVariant) {}

const Vector2D& Player::getPendingMoveDirection() const {
    return pendingMoveDirection;
}

void Player::setPendingMoveDirection(const Vector2D& dir) {
    pendingMoveDirection = dir;
}

int Player::getCharacterVariant() const {
    return characterVariant;
}

void Player::setCharacterVariant(int variant) {
    characterVariant = (variant == 1) ? 1 : 0;
}

void Player::draw() const {
    std::cout << "@";
}

void Player::update(Level&) {
    // Player moves on discrete input turns rather than passive ticks.
}

void Player::OnInteract(Player&, Level&) {
    // Single-player board: player does not interact with another player.
}

BoardObject* Player::clone() const {
    return new Player(*this);
}

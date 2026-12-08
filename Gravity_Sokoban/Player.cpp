#include "Player.h"
#include <iostream>

// Author: Farooq
Player::Player()
    : BoardObject(Vector2D(), 0, true, true),
      pendingMoveDirection(0, 0),
      characterVariant(0) {}

Player::Player(const Vector2D& pos, int layer, int characterVariant)
    : BoardObject(pos, layer, true, true),
      pendingMoveDirection(0, 0),
      characterVariant(characterVariant) {}

const Vector2D& Player::getPendingMoveDirection() const { return pendingMoveDirection; }
void Player::setPendingMoveDirection(const Vector2D& dir) { pendingMoveDirection = dir; }

int Player::getCharacterVariant() const { return characterVariant; }
void Player::setCharacterVariant(int variant) {
    characterVariant = (variant == 1) ? 1 : 0;
}

void Player::draw() const {
    std::cout << "@";
}

void Player::update(Level&) {}

void Player::OnInteract(Player&, Level&) {}

BoardObject* Player::clone() const {
    return new Player(*this);
}

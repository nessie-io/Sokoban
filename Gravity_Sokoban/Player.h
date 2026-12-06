#ifndef PLAYER_H
#define PLAYER_H

#include "BoardObject.h"

// ADDED PLAYER CLASS INHERITING FROM BOARDOBJECT
// How & Why:
// BoardObject.h originally forward-declared `class Player;` for OnInteract()
// and polymorphism. Player inherits from BoardObject with isSolid=true and
// isMovable=true, stores the pending movement direction so Box::OnInteract()
// knows which way the player is pushing, and tracks which character sprite
// (0 = purple-hoodie boy from sheet sprite 6, 1 = ponytail girl from image 1)
// was chosen in the menu.
class Player : public BoardObject {
private:
    Vector2D pendingMoveDirection;
    int characterVariant;

public:
    Player();
    Player(const Vector2D& pos, int layer, int characterVariant = 0);

    const Vector2D& getPendingMoveDirection() const;
    void setPendingMoveDirection(const Vector2D& dir);

    int getCharacterVariant() const;
    void setCharacterVariant(int variant);

    void draw() const override;
    void update(Level& level) override;
    void OnInteract(Player& player, Level& level) override;
    BoardObject* clone() const override;
};

#endif

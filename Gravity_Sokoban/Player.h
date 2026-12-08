#ifndef PLAYER_H
#define PLAYER_H

#include "BoardObject.h"

// Author: Farooq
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

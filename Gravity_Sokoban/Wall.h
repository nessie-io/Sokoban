#ifndef WALL_H
#define WALL_H

#include "BoardObject.h"

// Author: Farooq
class Wall : public BoardObject {
public:
    Wall();
    Wall(const Vector2D& pos, int layer);

    void draw() const override;
    void update(Level& level) override;
    void OnInteract(Player& player, Level& level) override;
    BoardObject* clone() const override;
};

#endif

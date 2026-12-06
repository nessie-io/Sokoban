#ifndef DOOR_H
#define DOOR_H

#include "BoardObject.h"

// ADDED DOOR CLASS INHERITING FROM BOARDOBJECT FOR Z-AXIS LEVEL TRANSITIONS
// How & Why:
// Connects Level 1 (Z-layer 0) and Level 2 (Z-layer 1) through an interactive
// portal/door placed on the board. While any goal pad lacks a box, the door
// stays locked (`isLocked = true`, `isSolid = true`) and blocks movement like a
// wall. Once all boxes reach their target pads (`level.isSolved()`), `Door::update`
// unlocks the door (`isLocked = false`, `isSolid = false`) so the player can
// walk through it, triggering `Door::OnInteract` to move the player along the
// Z-axis (`targetLayer`) into the next level's map.
class Door : public BoardObject {
private:
    bool locked;
    int targetLevel;
    int targetLayer;

public:
    Door();
    Door(const Vector2D& pos, int layer, int targetLevel = 2, int targetLayer = 1);

    bool isLocked() const;
    void setLocked(bool isLockedNow);

    int getTargetLevel() const;
    int getTargetLayer() const;
    void setTarget(int nextLevel, int nextLayer);

    void draw() const override;
    void update(Level& level) override;
    void OnInteract(Player& player, Level& level) override;
    BoardObject* clone() const override;
};

#endif

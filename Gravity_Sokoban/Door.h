#ifndef DOOR_H
#define DOOR_H

#include "BoardObject.h"

// Author: Farooq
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

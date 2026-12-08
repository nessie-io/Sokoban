#ifndef BOARDOBJECT_H
#define BOARDOBJECT_H

#include "Vector2D.h"

class Level;
class Player;

// Author: Farooq
class BoardObject {
private:
    Vector2D positionCoordinate;
    int layer;
    bool isSolid;
    bool isMovable;

public:
    BoardObject();
    BoardObject(const Vector2D& pos, int layer, bool solid, bool movable);
    virtual ~BoardObject();

    Vector2D getPosition() const;
    int getLayer() const;
    bool getIsSolid() const;
    bool getIsMovable() const;

    void setPosition(const Vector2D& pos);
    void setLayer(int newLayer);
    void setIsSolid(bool solid);
    void setIsMovable(bool movable);

    virtual void draw() const = 0;
    virtual void update(Level& level) = 0;
    virtual void OnInteract(Player& player, Level& level) = 0;
    virtual BoardObject* clone() const = 0;
};

#endif

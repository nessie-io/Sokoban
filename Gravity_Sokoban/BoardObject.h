#ifndef BOARDOBAJECT_H

#define BOARDOBJECT_H

#include "Vector2D.h"

class Level;
class Player;

class BoardObject{
    //Abstract class for everything that is to be placed on the board
    private:
        Vector2D positionCoordinate;
        int layer; //Z-axis divded into layers
        bool isSolid;
        bool isMovable;
    public:
        //Constructors
        BoardObject();
        BoardObject(const Vector2D& pos, int layer, bool solid, bool movable);

        //Destructor: Might be needed
        virtual ~BoardObject();

        // Getters
        Vector2D getPosition() const;
        int getLayer() const;
        bool getIsSolid() const;
        bool getIsMovable()const;

        // Setters
        void setPosition(const Vector2D& pos);
        void setLayer(int newLayer);
        void setIsSolid(bool solid);
        void setIsMovable(bool movable);

        // Pure virtual functions here on out
        virtual void draw() const = 0; // For SFML, probably

        virtual void update(Level& level) = 0; //To be used to update postions on a ticker/turn

        virtual void OnInteract(Player& player, Level& level) = 0;

        virtual BoardObject* clone() const = 0;     
};
#endif
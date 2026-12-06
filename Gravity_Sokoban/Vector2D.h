#ifndef VECTOR2D_H

#define VECTOR2D_H

#include <iostream>

class Vector2D{
    private: 
        int x;
        int y; //2D movements across one layer
    
    public:
        // Constructors:
        Vector2D();
        Vector2D(int x1, int y1);

        // Getters and setters:
        int getx() const; // Just to ensure nothing changes inside a getter
        int gety() const;
        void setx (int newX);
        void sety(int newY);
        
        // Overloaded Operators
        Vector2D operator+(const Vector2D& other) const;
        Vector2D operator-(const Vector2D& other) const;
        Vector2D& operator+=(const Vector2D& other);
        Vector2D& operator-=(const Vector2D& other);
        bool operator==(const Vector2D& other) const;
        bool operator!=(const Vector2D& other) const;

        //Functions
        Vector2D scale(int factor) const;
        Vector2D scale(double factor) const; //Just to keep options open
        int distanceTo(const Vector2D& other) const; // Possible usage for Manhattan distance
        int distanceTo(int otherX, int otherY) const;

        //Directions
        static Vector2D left();
        static Vector2D right();
        static Vector2D forward();
        static Vector2D backward();

        // Currently just for debugging
        friend std::ostream& operator <<(std::ostream& os, const Vector2D& v);
};
#endif

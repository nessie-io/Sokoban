#ifndef VECTOR2D_H
#define VECTOR2D_H

#include <iostream>

// Author: Farooq
class Vector2D {
private:
    int x;
    int y;

public:
    // Author: Farooq
    Vector2D();
    Vector2D(int x1, int y1);

    int getx() const;
    int gety() const;
    void setx(int newX);
    void sety(int newY);

    Vector2D operator+(const Vector2D& other) const;
    Vector2D operator-(const Vector2D& other) const;
    Vector2D& operator+=(const Vector2D& other);
    Vector2D& operator-=(const Vector2D& other);
    bool operator==(const Vector2D& other) const;
    bool operator!=(const Vector2D& other) const;

    Vector2D scale(int factor) const;
    Vector2D scale(double factor) const;
    int distanceTo(const Vector2D& other) const;
    int distanceTo(int otherX, int otherY) const;

    static Vector2D left();
    static Vector2D right();
    static Vector2D forward();
    static Vector2D backward();

    friend std::ostream& operator<<(std::ostream& os, const Vector2D& v);
};

#endif

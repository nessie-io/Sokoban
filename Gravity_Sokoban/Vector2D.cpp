#include "Vector2D.h"
#include <cmath>
#include <cstdlib>

Vector2D::Vector2D(){
    x=0;
    y=0;
};

Vector2D::Vector2D(int x1, int y1){
    x = x1;
    y = y1;
};

int Vector2D::getx()const{
    return x;
};

int Vector2D::gety()const{
    return y;
};

void Vector2D::setx(int newX){
    x = newX;
};

void Vector2D::sety(int newY){
    y = newY;
};

Vector2D Vector2D::operator+(const Vector2D& other) const{
    return Vector2D(x + other.x, y + other.y);
};

Vector2D Vector2D::operator-(const Vector2D& other) const{
    return Vector2D(x - other.x, y - other.y);
};

Vector2D Vector2D::operator+=(const Vector2D& other){
    x += other.x;
    y +=other.y;
    return *this;
};

Vector2D Vector2D::operator-=(const Vector2D& other){
    x -= other.x;
    y -=other.y;
    return *this;
};

bool Vector2D::operator==(const Vector2D& other) const{
    if (x == other.x){
        if (y == other.y){
            return true;
        }
    }
    else{
        return false;
    }
};

bool Vector2D:: operator != (const Vector2D& other) const{
    return !(*this == other);
};

Vector2D Vector2D::scale(int factor)  {
    return Vector2D(x * factor, y * factor);
}
Vector2D Vector2D::scale(double factor)  {
    return Vector2D(static_cast<int>(std::lround(x * factor)),
                    static_cast<int>(std::lround(y * factor)));
}

int Vector2D::distanceTo(const Vector2D& other) const{
    return std::abs(x - other.x) + std::abs(y - other.y);
}
int Vector2D::distanceTo(int otherX, int otherY)  {
    return std::abs(x - otherX) + std::abs(y - otherY);
}

Vector2D Vector2D::left()     { return Vector2D(-1, 0); }
Vector2D Vector2D::right()    { return Vector2D(1, 0); }
Vector2D Vector2D::forward()  { return Vector2D(0, -1); }  // up on screen
Vector2D Vector2D::backward() { return Vector2D(0, 1); }   // down on screen

std::ostream& operator<<(std::ostream& os, const Vector2D& v) {
    os << "(" << v.x << ", " << v.y << ")";
    return os;
}




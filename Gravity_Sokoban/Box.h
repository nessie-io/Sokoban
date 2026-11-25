#ifndef BOX_H
#define BOX_H

#include "BoardObject.h"
#include <string>

using namespace std;

class Box : public BoardObject{
    private:
        string materialType;
        int weight;

    public:
        Box();
        Box(const Vector2D& pos, int layer, const string& materialType = "wood", int weight = 1);

        


}
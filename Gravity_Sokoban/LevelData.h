#ifndef LEVEL_DATA_H
#define LEVEL_DATA_H

#include <string>
#include <vector>

using namespace std;

// Author: Nismah
class LevelData {
public:
    static const vector<vector<string>>& getBuiltinLevelFloors(int levelNumber);
};

#endif

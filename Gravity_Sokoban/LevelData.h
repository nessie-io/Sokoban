#ifndef LEVEL_DATA_H
#define LEVEL_DATA_H

#include <string>
#include <vector>

// [SIMPLIFIED] Extracted the multi-floor ASCII maps out of Level.cpp so
// Level.cpp focuses purely on gameplay, Z-axis transitions, and rendering.
const std::vector<std::vector<std::string>>& getBuiltinLevelFloors(int levelNumber);

#endif

#ifndef LEVEL_H
#define LEVEL_H

// Authors: Farooq & Nisma

#include <SFML/Graphics.hpp>
#include <memory>
#include <string>
#include <vector>

#include "Box.h"
#include "Door.h"
#include "Player.h"
#include "SpriteAssets.h"
#include "Vector2D.h"
#include "Wall.h"

using namespace std;

// Authors: Farooq & Nisma
class Level {
public:
    enum class TileType {
        Empty,
        Floor,
        WallTile,
        Goal,
        Water,
        Lava,
        Bush,
        StairsUp,
        StairsDown,
        Hole,
        LiftPad
    };

    enum class SoundEvent {
        None,
        GoalPlaced,
        DoorUnlocked,
        DoorEntered,
        DoorLocked,
        LavaBurn,
        WaterSplash,
        LiftPad,
        HoleDrop,
        StairsUsed
    };

private:
    struct MoveSnapshot {
        Vector2D playerPos;
        int playerFloor;
        vector<Vector2D> boxPositions;
        vector<int> boxFloors;
        vector<bool> boxBurned;
        vector<bool> boxWet;
        vector<int> boxBushCount;
        vector<Vector2D> boxBushDir;
    };

    int width;
    int height;
    int currentLevelNumber;
    int activeZLayer;
    int viewFloor;
    bool campaignCompleted;
    vector<vector<vector<TileType>>> floors;
    vector<unique_ptr<BoardObject>> walls;
    vector<unique_ptr<Box>> boxes;
    vector<unique_ptr<Door>> doors;
    Player player;
    int moveCount;
    vector<MoveSnapshot> undoStack;
    string statusMessage;
    SoundEvent lastSoundEvent;

    // Author: Farooq
    void rebuildWallObjects();
    int playerFloor() const;
    int floorCount() const;
    TileType tileAt(int floor, const Vector2D& pos) const;
    bool isSolidTile(int floor, const Vector2D& pos) const;
    bool isOpenLanding(int floor, const Vector2D& pos) const;
    const Box* boxAtFloor(const Vector2D& pos, int floor) const;
    Box* findBoxMutable(const Vector2D& pos, int floor);
    Door* findDoorMutable(const Vector2D& pos, int floor);
    BoardObject* findInteractiveObject(const Vector2D& pos, int floor);
    void updateObjects();
    void refreshDoors();
    MoveSnapshot makeSnapshot() const;
    bool useStairs(const Vector2D& stairPos, int delta);

public:
    // Author: Farooq
    Level();

    static constexpr int getTotalLevels() { return 5; }
    static vector<vector<string>> getLevelFloors(int levelNumber);
    static vector<string> getLevelAscii(int levelNumber);
    bool loadLevel(int levelNumber, int characterVariant = 0);
    bool loadFromFloors(const vector<vector<string>>& floorMaps,
                        int characterVariant = 0,
                        int zLayer = 0);
    bool loadFromAscii(const vector<string>& asciiMap,
                       int characterVariant = 0,
                       int zLayer = 0);
    void resetLevelOne();
    void resetCurrentLevel();

    bool isInsideBounds(const Vector2D& pos) const;
    bool isWallAt(const Vector2D& pos) const;
    bool isGoalAt(const Vector2D& pos) const;
    const Box* getBoxAt(const Vector2D& pos) const;
    const Door* getDoorAt(const Vector2D& pos) const;

    bool tryMovePlayer(const Vector2D& direction);
    bool tryPushBox(Box& box, const Vector2D& direction);
    void enterDoor(const Door& door);
    bool undoMove();

    int getFloorCount() const;
    int getViewFloor() const;
    void syncViewToPlayer();
    int getGoalCountOnFloor(int floor) const;
    int getBoxesOnGoalOnFloor(int floor) const;

    bool isSolved() const;
    bool isCampaignCompleted() const;
    bool hasUnlockedDoor() const;
    int getCurrentLevelNumber() const;
    int getActiveZLayer() const;
    int getWidth() const;
    int getHeight() const;
    int getMoveCount() const;
    int getBoxCount() const;
    int getGoalCount() const;
    int getBoxesOnGoalCount() const;
    const string& getStatusMessage() const;
    SoundEvent consumeSoundEvent();

    Player& getPlayer();
    const Player& getPlayer() const;
    TileType getBaseTile(const Vector2D& pos) const;
    string getStateKey() const;

    // Author: Nisma
    void render(sf::RenderTarget& target,
                const SpriteAssets& assets,
                sf::Vector2f boardOrigin,
                float tileSize) const;
    void drawAsciiToConsole() const;
};

#endif

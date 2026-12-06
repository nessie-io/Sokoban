#ifndef LEVEL_H
#define LEVEL_H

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

// [ITERATION 7 - REAL Z-AXIS: EVERY LEVEL IS NOW A STACK OF FLOORS]
// Why: Each level used to be one flat grid and "Z" was only a label. Now every
// level is a stack of floors (`floors[z][y][x]`). A BoardObject's `layer` is the
// floor it is standing on, so Player / Box / Door / Wall objects on different
// floors never collide even when they share the same (x, y).
//
// New tiles (ASCII symbol in brackets):
//   StairsUp   ['^']  Player steps onto it -> arrives on the floor above, on the
//                     matching StairsDown tile at the same (x, y).
//   StairsDown ['v']  Same, but going down.
//   Hole       ['H']  Player cannot walk into it. A box pushed in falls to the
//                     floor below, landing at the same (x, y).
//   LiftPad    ['P']  A box pushed onto it is launched to the floor above,
//                     landing at the same (x, y). Players walk over it normally.
//   Empty      ['_']  Void (nothing there). Behaves like a wall, drawn as nothing.
//
// One level = one gate: every goal on EVERY floor must hold a box before the
// level's single Door ('D') unlocks.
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

    enum class PlacementTool {
        Wall = 0,
        Floor = 1,
        Goal = 2,
        Box = 3,
        Player = 4,
        Door = 5,
        StairsUp = 6,
        StairsDown = 7,
        Hole = 8,
        LiftPad = 9
    };

private:
    struct MoveSnapshot {
        Vector2D playerPos;
        int playerFloor;
        std::vector<Vector2D> boxPositions;
        std::vector<int> boxFloors;
        std::vector<bool> boxBurned;
        std::vector<bool> boxWet;
        std::vector<int> boxBushCount;
        std::vector<Vector2D> boxBushDir;
    };

    int width;
    int height;
    int currentLevelNumber;
    int activeZLayer;   // campaign layer (which level of the 5), shown as "Zn" on doors
    int viewFloor;      // floor currently drawn / edited (== player's floor while playing)
    bool campaignCompleted;
    std::vector<std::vector<std::vector<TileType>>> floors; // [floor][y][x]
    std::vector<std::unique_ptr<Wall>> walls;
    std::vector<std::unique_ptr<Box>> boxes;
    std::vector<std::unique_ptr<Door>> doors;
    Player player;
    int moveCount;
    std::vector<MoveSnapshot> undoStack;
    std::string statusMessage;

    void rebuildWallObjects();
    int playerFloor() const;
    int floorCount() const;
    TileType tileAt(int floor, const Vector2D& pos) const;
    bool isSolidTile(int floor, const Vector2D& pos) const;
    bool isOpenLanding(int floor, const Vector2D& pos) const;
    const Box* boxAtFloor(const Vector2D& pos, int floor) const;
    Box* findBoxMutable(const Vector2D& pos, int floor);
    Door* findDoorMutable(const Vector2D& pos, int floor);
    void removeBoxAt(const Vector2D& pos, int floor);
    void removeDoorAt(const Vector2D& pos, int floor);
    // [FIX] Cleans up the partner stair on floor +/- 1 when replacing or clearing a stair tile.
    void clearPairedStairAt(int floor, const Vector2D& pos);
    void refreshDoors();
    MoveSnapshot makeSnapshot() const;
    bool useStairs(const Vector2D& stairPos, int delta);

public:
    Level();

    static constexpr int getTotalLevels() { return 5; }
    // Floor stacks for each level; element 0 is the ground floor (where the Door is).
    static std::vector<std::vector<std::string>> getLevelFloors(int levelNumber);
    // Ground floor only (kept for backwards compatibility).
    static std::vector<std::string> getLevelAscii(int levelNumber);
    bool loadLevel(int levelNumber, int characterVariant = 0);
    bool loadFromFloors(const std::vector<std::vector<std::string>>& floorMaps,
                        int characterVariant = 0,
                        int zLayer = 0);
    bool loadFromAscii(const std::vector<std::string>& asciiMap,
                       int characterVariant = 0,
                       int zLayer = 0);
    void resetLevelOne();
    void resetCurrentLevel();

    // Floor-relative queries: they look at the floor currently shown (view floor).
    bool isInsideBounds(const Vector2D& pos) const;
    bool isWallAt(const Vector2D& pos) const;
    bool isGoalAt(const Vector2D& pos) const;
    const Box* getBoxAt(const Vector2D& pos) const;
    const Door* getDoorAt(const Vector2D& pos) const;

    bool tryMovePlayer(const Vector2D& direction);
    bool tryPushBox(Box& box, const Vector2D& direction);
    void enterDoor(const Door& door);
    bool undoMove();

    bool placeTileAt(const Vector2D& gridPos, PlacementTool tool);
    bool clearTileAt(const Vector2D& gridPos);

    // Floors / Z-axis
    int getFloorCount() const;
    int getViewFloor() const;
    bool setViewFloor(int floor);      // editor: look at / edit another floor
    void syncViewToPlayer();           // snap the view back to the player's floor
    bool addFloorAbove();              // editor: append an empty (void) floor on top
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
    const std::string& getStatusMessage() const;

    Player& getPlayer();
    const Player& getPlayer() const;
    TileType getBaseTile(const Vector2D& pos) const;

    // Compact description of the full game state (used by the solver in tests).
    std::string getStateKey() const;

    void render(sf::RenderTarget& target,
                const SpriteAssets& assets,
                sf::Vector2f boardOrigin,
                float tileSize,
                bool showGridOverlay) const;
    void drawAsciiToConsole() const;
};

#endif
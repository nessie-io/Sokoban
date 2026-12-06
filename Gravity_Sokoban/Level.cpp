#include "Level.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>

// [ITERATION 7 - Z-AXIS FLOORS]
// How & Why:
// 1. `floors[z][y][x]` holds the tiles of every floor of the current level. An
//    object's `layer` (Player, Box, Door, Wall) is the floor it stands on, so two
//    objects with the same (x, y) on different floors never block each other.
// 2. Stairs: stepping onto '^' / 'v' moves the player one floor up / down to the
//    matching stair tile at the same (x, y) (counts as one undoable move).
// 3. Holes / Lift pads: pushing a box onto 'H' drops it one floor down; pushing a
//    box onto 'P' launches it one floor up. Either way the box keeps its (x, y),
//    and the landing tile must be open (no wall/void/box/door/stairs/hole/pad).
//    Landing on Lava / Water / Bush applies the normal hazard rule to that floor.
// 4. One gate: `isSolved()` counts goals and boxes across ALL floors, so the
//    single Door only unlocks when every floor is finished.
// The five levels keep their original room on floor 0 (door included) and add an
// annex wing there, plus an upper floor reached by stairs.

Level::Level()
    : width(0),
      height(0),
      currentLevelNumber(1),
      activeZLayer(0),
      viewFloor(0),
      campaignCompleted(false),
      player(),
      moveCount(0),
      statusMessage("Ready") {}

namespace {

// Legend: '#' wall, '.' goal, '~' water, 'L' lava, 'B' bush, 'D' door, '$' box,
// '@' player, '^' stairs up, 'v' stairs down, 'H' hole (drops box down),
// 'P' lift pad (launches box up), '_' void.
static const std::vector<std::vector<std::string>>& levelData(int levelNumber) {
    static const std::vector<std::vector<std::vector<std::string>>> data = {
        { // Level 1
            { // floor 0
                "###D###############",
                "#..  #       #   ^#",
                "#..  # $$    # .  #",
                "#    #   ###      #",
                "#        #   # $ P#",
                "#    #       #    #",
                "###  #  #    ######",
                "# $    @  $  #_____",
                "#   ##  #    #_____",
                "##############_____",
            },
            { // floor 1
                "_____________######",
                "_____________#   v#",
                "_____________# H$ #",
                "_____________#    #",
                "_____________#   .#",
                "_____________#    #",
                "_____________######",
                "___________________",
                "___________________",
                "___________________",
            },
        },
        { // Level 2
            { // floor 0
                "#################",
                "#   #      #   ^#",
                "# $  $  .. # .  #",
                "#  ### ###      #",
                "#  #   #.  # $BP#",
                "#  $ @ $ . #    #",
                "#  # B #  L######",
                "#   $   .  #_____",
                "#          #_____",
                "######D#####_____",
            },
            { // floor 1
                "___________######",
                "___________#   v#",
                "___________# H$ #",
                "___________#    #",
                "___________#   .#",
                "___________#    #",
                "___________######",
                "_________________",
                "_________________",
                "_________________",
            },
        },
        { // Level 3
            { // floor 0
                "#################",
                "#..  #     #   ^#",
                "#..  # $ $ #    #",
                "#    ~       .  #",
                "### ### #  # $ P#",
                "#   #   $  #    #",
                "# $ @      ######",
                "#   #  ~ L #_____",
                "#   #      #_____",
                "#####D######_____",
            },
            { // floor 1
                "___________######",
                "___________#   v#",
                "___________#    #",
                "___________# H~ #",
                "___________#  $.#",
                "___________#    #",
                "___________######",
                "_________________",
                "_________________",
                "_________________",
            },
        },
        { // Level 4
            { // floor 0
                "#################",
                "#.. #      #   ^#",
                "#.. # $  $ #    #",
                "#   #  ###    L #",
                "#   ~   B  # .  #",
                "#     #    # $ P#",
                "#  $  @  L ######",
                "#   B  $   #_____",
                "#          #_____",
                "#####D######_____",
            },
            { // floor 1
                "___________######",
                "___________#   v#",
                "___________# $  #",
                "___________# B  #",
                "___________# H  #",
                "___________#   .#",
                "___________######",
                "_________________",
                "_________________",
                "_________________",
            },
        },
        { // Level 5
            { // floor 0
                "##################",
                "#.. #      .#   ^#",
                "# . # $$   .# L  #",
                "#   #  B ##   .  #",
                "#        L  # $BP#",
                "#   ~  #    #    #",
                "# $ @  B  $ ######",
                "#   # ~ $ L #_____",
                "#           #_____",
                "######D######_____",
            },
            { // floor 1
                "____________######",
                "____________#   v#",
                "____________#    #",
                "____________# H~ #",
                "____________#  $.#",
                "____________#    #",
                "____________######",
                "__________________",
                "__________________",
                "__________________",
            },
        },
    };
    const int idx = std::clamp(levelNumber, 1, static_cast<int>(data.size())) - 1;
    return data[static_cast<std::size_t>(idx)];
}

} // namespace

std::vector<std::vector<std::string>> Level::getLevelFloors(int levelNumber) {
    return levelData(levelNumber);
}

std::vector<std::string> Level::getLevelAscii(int levelNumber) {
    return levelData(levelNumber).front();
}

bool Level::loadLevel(int levelNumber, int characterVariant) {
    currentLevelNumber = std::clamp(levelNumber, 1, getTotalLevels());
    const int layerForLevel = currentLevelNumber - 1;
    campaignCompleted = false;

    const bool ok = loadFromFloors(getLevelFloors(currentLevelNumber), characterVariant, layerForLevel);
    if (ok) {
        statusMessage = "Level " + std::to_string(currentLevelNumber) + " (" +
                        std::to_string(floorCount()) +
                        " floors): fill every target on every floor to unlock the door! "
                        "Stairs ^ v, lift pads and holes link the floors.";
    }
    return ok;
}

bool Level::loadFromAscii(const std::vector<std::string>& asciiMap,
                          int characterVariant,
                          int zLayer) {
    return loadFromFloors({asciiMap}, characterVariant, zLayer);
}

bool Level::loadFromFloors(const std::vector<std::vector<std::string>>& floorMaps,
                           int characterVariant,
                           int zLayer) {
    if (floorMaps.empty() || floorMaps.front().empty()) {
        return false;
    }

    height = 0;
    width = 0;
    for (const auto& floorMap : floorMaps) {
        height = std::max(height, static_cast<int>(floorMap.size()));
        for (const std::string& row : floorMap) {
            width = std::max(width, static_cast<int>(row.size()));
        }
    }
    if (width == 0 || height == 0) {
        return false;
    }

    activeZLayer = zLayer;
    campaignCompleted = false;
    floors.assign(floorMaps.size(),
                  std::vector<std::vector<TileType>>(
                      static_cast<std::size_t>(height),
                      std::vector<TileType>(static_cast<std::size_t>(width), TileType::Floor)));
    walls.clear();
    boxes.clear();
    doors.clear();
    undoStack.clear();
    moveCount = 0;

    const int nextLvl = (currentLevelNumber < getTotalLevels()) ? (currentLevelNumber + 1) : 1;
    const int nextZ = (currentLevelNumber < getTotalLevels()) ? (activeZLayer + 1) : 0;

    bool foundPlayer = false;
    for (std::size_t f = 0; f < floorMaps.size(); ++f) {
        const int floorIdx = static_cast<int>(f);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const Vector2D pos(x, y);
                char symbol = (f == 0) ? ' ' : '_';
                if (static_cast<std::size_t>(y) >= floorMaps[f].size()) {
                    symbol = '_';
                } else if (static_cast<std::size_t>(x) < floorMaps[f][static_cast<std::size_t>(y)].size()) {
                    symbol = floorMaps[f][static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
                }

                TileType& tile = floors[f][static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
                switch (symbol) {
                    case '#': tile = TileType::WallTile; break;
                    case '_': tile = TileType::Empty; break;
                    case '.': tile = TileType::Goal; break;
                    case '~': tile = TileType::Water; break;
                    case 'L': tile = TileType::Lava; break;
                    case 'B': tile = TileType::Bush; break;
                    case '^': tile = TileType::StairsUp; break;
                    case 'v': tile = TileType::StairsDown; break;
                    case 'H': tile = TileType::Hole; break;
                    case 'P': tile = TileType::LiftPad; break;
                    case 'D':
                        tile = TileType::Floor;
                        doors.push_back(std::make_unique<Door>(pos, floorIdx, nextLvl, nextZ));
                        break;
                    case '$':
                        tile = TileType::Floor;
                        boxes.push_back(std::make_unique<Box>(pos, floorIdx, "wood", 1));
                        break;
                    case '*':
                        tile = TileType::Goal;
                        boxes.push_back(std::make_unique<Box>(pos, floorIdx, "wood", 1));
                        break;
                    case '@':
                        tile = TileType::Floor;
                        if (!foundPlayer) {
                            player = Player(pos, floorIdx, characterVariant);
                            foundPlayer = true;
                        }
                        break;
                    case '+':
                        tile = TileType::Goal;
                        if (!foundPlayer) {
                            player = Player(pos, floorIdx, characterVariant);
                            foundPlayer = true;
                        }
                        break;
                    case ' ':
                    default:
                        tile = TileType::Floor;
                        break;
                }
            }
        }
    }

    if (!foundPlayer) {
        player = Player(Vector2D(1, 1), 0, characterVariant);
    }
    viewFloor = playerFloor();

    rebuildWallObjects();
    refreshDoors();
    statusMessage = "Level " + std::to_string(currentLevelNumber) + " (Z" +
                    std::to_string(activeZLayer) + ") loaded.";
    return true;
}

void Level::resetLevelOne() {
    loadLevel(1, player.getCharacterVariant());
}

void Level::resetCurrentLevel() {
    loadLevel(currentLevelNumber, player.getCharacterVariant());
}

void Level::rebuildWallObjects() {
    walls.clear();
    for (int f = 0; f < floorCount(); ++f) {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                if (floors[static_cast<std::size_t>(f)][static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] ==
                    TileType::WallTile) {
                    walls.push_back(std::make_unique<Wall>(Vector2D(x, y), f));
                }
            }
        }
    }
}

int Level::playerFloor() const { return player.getLayer(); }
int Level::floorCount() const { return static_cast<int>(floors.size()); }
int Level::getFloorCount() const { return floorCount(); }
int Level::getViewFloor() const { return viewFloor; }

bool Level::setViewFloor(int floor) {
    if (floor < 0 || floor >= floorCount()) {
        return false;
    }
    viewFloor = floor;
    return true;
}

void Level::syncViewToPlayer() {
    viewFloor = std::clamp(playerFloor(), 0, std::max(0, floorCount() - 1));
}

bool Level::addFloorAbove() {
    if (floorCount() >= 6) {
        statusMessage = "Maximum of 6 floors reached.";
        return false;
    }
    floors.emplace_back(static_cast<std::size_t>(height),
                        std::vector<TileType>(static_cast<std::size_t>(width), TileType::Empty));
    viewFloor = floorCount() - 1;
    statusMessage = "Added empty floor " + std::to_string(viewFloor + 1) +
                    ". Place Floor tiles (2) to build it, stairs 7/8 to connect it.";
    undoStack.clear();
    return true;
}

bool Level::isInsideBounds(const Vector2D& pos) const {
    return pos.getx() >= 0 && pos.getx() < width && pos.gety() >= 0 && pos.gety() < height;
}

Level::TileType Level::tileAt(int floor, const Vector2D& pos) const {
    if (floor < 0 || floor >= floorCount() || !isInsideBounds(pos)) {
        return TileType::Empty;
    }
    return floors[static_cast<std::size_t>(floor)][static_cast<std::size_t>(pos.gety())]
                 [static_cast<std::size_t>(pos.getx())];
}

// Walls and void both block movement; so does anything outside the board.
bool Level::isSolidTile(int floor, const Vector2D& pos) const {
    const TileType t = tileAt(floor, pos);
    return t == TileType::WallTile || t == TileType::Empty;
}

// A box may land here after falling through a hole / being launched by a pad.
bool Level::isOpenLanding(int floor, const Vector2D& pos) const {
    switch (tileAt(floor, pos)) {
        case TileType::Floor:
        case TileType::Goal:
        case TileType::Water:
        case TileType::Lava:
        case TileType::Bush:
            break;
        default:
            return false;
    }
    if (boxAtFloor(pos, floor) != nullptr) {
        return false;
    }
    for (const auto& door : doors) {
        if (door->getLayer() == floor && door->getPosition() == pos) {
            return false;
        }
    }
    if (player.getLayer() == floor && player.getPosition() == pos) {
        return false;
    }
    return true;
}

bool Level::isWallAt(const Vector2D& pos) const {
    return isSolidTile(viewFloor, pos);
}

bool Level::isGoalAt(const Vector2D& pos) const {
    return tileAt(viewFloor, pos) == TileType::Goal;
}

Box* Level::findBoxMutable(const Vector2D& pos, int floor) {
    for (auto& box : boxes) {
        if (!box->isBurned() && box->getLayer() == floor && box->getPosition() == pos) {
            return box.get();
        }
    }
    return nullptr;
}

Door* Level::findDoorMutable(const Vector2D& pos, int floor) {
    for (auto& door : doors) {
        if (door->getLayer() == floor && door->getPosition() == pos) {
            return door.get();
        }
    }
    return nullptr;
}

const Box* Level::boxAtFloor(const Vector2D& pos, int floor) const {
    for (const auto& box : boxes) {
        if (!box->isBurned() && box->getLayer() == floor && box->getPosition() == pos) {
            return box.get();
        }
    }
    return nullptr;
}

const Box* Level::getBoxAt(const Vector2D& pos) const {
    return boxAtFloor(pos, viewFloor);
}

const Door* Level::getDoorAt(const Vector2D& pos) const {
    for (const auto& door : doors) {
        if (door->getLayer() == viewFloor && door->getPosition() == pos) {
            return door.get();
        }
    }
    return nullptr;
}

void Level::removeBoxAt(const Vector2D& pos, int floor) {
    boxes.erase(
        std::remove_if(boxes.begin(), boxes.end(),
                       [&](const std::unique_ptr<Box>& b) {
                           return b->getLayer() == floor && b->getPosition() == pos;
                       }),
        boxes.end());
}

void Level::removeDoorAt(const Vector2D& pos, int floor) {
    doors.erase(
        std::remove_if(doors.begin(), doors.end(),
                       [&](const std::unique_ptr<Door>& d) {
                           return d->getLayer() == floor && d->getPosition() == pos;
                       }),
        doors.end());
}

// [FIX] When a StairsUp/StairsDown tile is overwritten or cleared, reset its
// matching partner stair on the adjacent floor to Floor so no dead stair remains.
void Level::clearPairedStairAt(int floor, const Vector2D& pos) {
    const TileType cur = tileAt(floor, pos);
    const std::size_t gx = static_cast<std::size_t>(pos.getx());
    const std::size_t gy = static_cast<std::size_t>(pos.gety());
    if (cur == TileType::StairsUp && floor + 1 < floorCount() &&
        tileAt(floor + 1, pos) == TileType::StairsDown) {
        floors[static_cast<std::size_t>(floor + 1)][gy][gx] = TileType::Floor;
    } else if (cur == TileType::StairsDown && floor - 1 >= 0 &&
               tileAt(floor - 1, pos) == TileType::StairsUp) {
        floors[static_cast<std::size_t>(floor - 1)][gy][gx] = TileType::Floor;
    }
}

void Level::refreshDoors() {
    for (auto& door : doors) {
        door->update(*this);
    }
}

Level::MoveSnapshot Level::makeSnapshot() const {
    MoveSnapshot snapshot;
    snapshot.playerPos = player.getPosition();
    snapshot.playerFloor = player.getLayer();
    snapshot.boxPositions.reserve(boxes.size());
    snapshot.boxFloors.reserve(boxes.size());
    snapshot.boxBurned.reserve(boxes.size());
    snapshot.boxWet.reserve(boxes.size());
    snapshot.boxBushCount.reserve(boxes.size());
    snapshot.boxBushDir.reserve(boxes.size());
    for (const auto& box : boxes) {
        snapshot.boxPositions.push_back(box->getPosition());
        snapshot.boxFloors.push_back(box->getLayer());
        snapshot.boxBurned.push_back(box->isBurned());
        snapshot.boxWet.push_back(box->isWet());
        snapshot.boxBushCount.push_back(box->getBushPushCount());
        snapshot.boxBushDir.push_back(box->getBushPushDir());
    }
    return snapshot;
}

// [ITERATION 5 + 7 - LAVA BURN, WATER 90-DEGREE SLIP, BUSH 3-PUSH, AND Z-AXIS HOLES / LIFT PADS]
// Hazard rules are unchanged but now evaluated on the box's own floor:
//   Water: box becomes wet; pushing a wet box rotates the push 90 deg CCW.
//   Bush : box needs 3 consecutive same-direction pushes to leave the bush.
//   Lava : box is destroyed.
// New: pushing a box onto a Hole drops it one floor down, onto a Lift Pad launches
// it one floor up (same x,y). The push is refused if the landing tile is not open.
bool Level::tryPushBox(Box& box, const Vector2D& direction) {
    const int floor = box.getLayer();
    const Vector2D effectiveDir = box.isWet()
                                      ? Vector2D(direction.gety(), -direction.getx())
                                      : direction;
    const Vector2D pushTarget = box.getPosition() + effectiveDir;

    if (!isInsideBounds(pushTarget)) {
        statusMessage = "Blocked by board boundary.";
        return false;
    }
    if (isSolidTile(floor, pushTarget)) {
        statusMessage = box.isWet() ? "Wet box slipped into a wall!" : "Cannot push box into a wall.";
        return false;
    }
    for (const auto& door : doors) {
        if (door->getLayer() == floor && door->getPosition() == pushTarget) {
            statusMessage = "Cannot push a box into the door!";
            return false;
        }
    }
    if (boxAtFloor(pushTarget, floor) != nullptr) {
        statusMessage = "Cannot push two boxes at once!";
        return false;
    }

    const TileType targetTile = tileAt(floor, pushTarget);
    if (targetTile == TileType::StairsUp || targetTile == TileType::StairsDown) {
        statusMessage = "Boxes cannot be pushed onto stairs.";
        return false;
    }

    int destFloor = floor;
    if (targetTile == TileType::Hole) {
        destFloor = floor - 1;
        if (destFloor < 0) {
            statusMessage = "This hole has no floor below it to land on.";
            return false;
        }
    } else if (targetTile == TileType::LiftPad) {
        destFloor = floor + 1;
        if (destFloor >= floorCount()) {
            statusMessage = "This lift pad has no floor above it.";
            return false;
        }
    }
    if (destFloor != floor && !isOpenLanding(destFloor, pushTarget)) {
        statusMessage = (destFloor < floor)
                            ? "Something blocks the landing spot below the hole!"
                            : "Something blocks the space above the lift pad!";
        return false;
    }

    if (tileAt(floor, box.getPosition()) == TileType::Bush) {
        const int pushes = box.recordBushPush(effectiveDir);
        if (pushes < 3) {
            statusMessage = "Box stuck in bush! Push " + std::to_string(pushes) +
                            "/3 in the same direction to release it.";
            return true;
        }
    }

    const bool slipped = box.isWet();
    box.setPosition(pushTarget);
    box.setLayer(destFloor);
    box.resetBushProgress();

    const TileType destTile = tileAt(destFloor, pushTarget);
    const std::string travel = (destFloor < floor)
                                   ? "Box fell through the hole to floor "
                                   : "Box was launched up to floor ";
    if (destTile == TileType::Lava) {
        box.setBurned(true);
        box.setWet(false);
        statusMessage = "Box burned in LAVA and was destroyed! Press R to restart (1 less box).";
    } else if (destTile == TileType::Water) {
        box.setWet(true);
        statusMessage = destFloor != floor
                            ? travel + std::to_string(destFloor + 1) + " and got wet!"
                            : "Box got water on it! Next push will slip 90 deg left!";
    } else {
        box.setWet(false);
        if (destFloor != floor) {
            statusMessage = travel + std::to_string(destFloor + 1) +
                            (destTile == TileType::Goal ? " onto a target pad!" : "!");
        } else if (destTile == TileType::Bush) {
            statusMessage = "Box stuck in bush! Push 3 times in same direction to free it.";
        } else if (destTile == TileType::Goal) {
            statusMessage = slipped ? "Wet box slipped onto target pad!" : "Crate placed on target pad!";
        } else {
            statusMessage = slipped ? "Wet box slipped 90 deg left!" : "Pushed crate.";
        }
    }
    return true;
}

void Level::enterDoor(const Door& door) {
    const int charVariant = player.getCharacterVariant();
    const int destLevel = door.getTargetLevel();
    const int destLayer = door.getTargetLayer();

    if (currentLevelNumber == getTotalLevels() && destLevel == 1) {
        campaignCompleted = true;
        statusMessage = "ALL 5 LEVELS COMPLETE! You conquered every obstacle and unlocked the final door!";
        return;
    }

    // loadLevel() puts the player on the new level's start floor.
    loadLevel(destLevel, charVariant);
    activeZLayer = destLayer;
    statusMessage = "Passed through the gate into Level " + std::to_string(currentLevelNumber) +
                    " (Z" + std::to_string(destLayer) + ")!";
}

bool Level::useStairs(const Vector2D& stairPos, int delta) {
    const int fromFloor = playerFloor();
    const int toFloor = fromFloor + delta;
    const TileType expected = (delta > 0) ? TileType::StairsDown : TileType::StairsUp;

    if (toFloor < 0 || toFloor >= floorCount() || tileAt(toFloor, stairPos) != expected) {
        statusMessage = "These stairs lead nowhere.";
        return false;
    }
    if (boxAtFloor(stairPos, toFloor) != nullptr) {
        statusMessage = "A box is blocking the top of the stairs.";
        return false;
    }

    undoStack.push_back(makeSnapshot());
    player.setPosition(stairPos);
    player.setLayer(toFloor);
    viewFloor = toFloor;
    ++moveCount;
    statusMessage = std::string(delta > 0 ? "Climbed up to floor " : "Went down to floor ") +
                    std::to_string(toFloor + 1) + " of " + std::to_string(floorCount()) + ".";
    refreshDoors();
    return true;
}

bool Level::tryMovePlayer(const Vector2D& direction) {
    if (std::abs(direction.getx()) + std::abs(direction.gety()) != 1) {
        return false;
    }

    const int floor = playerFloor();
    viewFloor = floor;

    const Vector2D targetPos = player.getPosition() + direction;
    if (!isInsideBounds(targetPos) || isSolidTile(floor, targetPos)) {
        statusMessage = "Path blocked by wall.";
        return false;
    }
    const TileType targetTile = tileAt(floor, targetPos);
    if (targetTile == TileType::Lava) {
        statusMessage = "Blocked by lava! Keep away from lava patches.";
        return false;
    }
    if (targetTile == TileType::Hole) {
        statusMessage = "That's a hole - you'd fall! Push a box into it instead.";
        return false;
    }

    // Check Door collision/interaction before stepping onto targetPos.
    Door* hitDoor = findDoorMutable(targetPos, floor);
    if (hitDoor != nullptr) {
        hitDoor->update(*this);
        if (hitDoor->isLocked()) {
            statusMessage = "Door is locked! Place all boxes on target pads (" +
                            std::to_string(getBoxesOnGoalCount()) + "/" +
                            std::to_string(getGoalCount()) + ", all floors) to unlock.";
            return false;
        }
        player.setPosition(targetPos);
        ++moveCount;
        hitDoor->OnInteract(player, *this);
        return true;
    }

    if (targetTile == TileType::StairsUp) {
        return useStairs(targetPos, +1);
    }
    if (targetTile == TileType::StairsDown) {
        return useStairs(targetPos, -1);
    }

    MoveSnapshot snapshot = makeSnapshot();

    Box* hitBox = findBoxMutable(targetPos, floor);
    bool boxRemainedInBush = false;
    if (hitBox != nullptr) {
        const Vector2D boxBefore = hitBox->getPosition();
        const int boxFloorBefore = hitBox->getLayer();
        const int bushBefore = hitBox->getBushPushCount();
        const Vector2D bushDirBefore = hitBox->getBushPushDir();
        player.setPendingMoveDirection(direction);
        hitBox->OnInteract(player, *this);
        player.setPendingMoveDirection(Vector2D(0, 0));

        // A box that fell / was launched keeps its (x, y) but changes floor, so
        // compare the floor as well as the position.
        if (hitBox->getPosition() == boxBefore && hitBox->getLayer() == boxFloorBefore) {
            if (!hitBox->isBurned() &&
                (hitBox->getBushPushCount() != bushBefore || hitBox->getBushPushDir() != bushDirBefore)) {
                boxRemainedInBush = true;
            } else {
                return false;
            }
        }
    } else {
        statusMessage = "Moved.";
    }

    undoStack.push_back(std::move(snapshot));
    if (!boxRemainedInBush) {
        player.setPosition(targetPos);
    }
    ++moveCount;

    const bool wasUnlockedBefore = hasUnlockedDoor();
    refreshDoors();
    if (isSolved()) {
        if (!doors.empty()) {
            statusMessage = "ALL FLOORS DONE - DOOR UNLOCKED! Walk through the glowing door (Z" +
                            std::to_string(activeZLayer) + " -> Z" +
                            std::to_string(doors.front()->getTargetLayer()) + ")!";
        } else {
            statusMessage = "LEVEL COMPLETE! All boxes placed on target pads!";
        }
    } else if (wasUnlockedBefore && !hasUnlockedDoor()) {
        statusMessage = "Door re-locked because a box left its target pad.";
    }
    return true;
}

bool Level::undoMove() {
    if (undoStack.empty()) {
        statusMessage = "Nothing to undo.";
        return false;
    }

    const MoveSnapshot last = undoStack.back();
    undoStack.pop_back();

    player.setPosition(last.playerPos);
    player.setLayer(last.playerFloor);
    if (last.boxPositions.size() == boxes.size()) {
        for (std::size_t i = 0; i < boxes.size(); ++i) {
            boxes[i]->setPosition(last.boxPositions[i]);
            if (i < last.boxFloors.size()) boxes[i]->setLayer(last.boxFloors[i]);
            if (i < last.boxBurned.size()) boxes[i]->setBurned(last.boxBurned[i]);
            if (i < last.boxWet.size()) boxes[i]->setWet(last.boxWet[i]);
            if (i < last.boxBushCount.size() && i < last.boxBushDir.size()) {
                boxes[i]->setBushState(last.boxBushCount[i], last.boxBushDir[i]);
            }
        }
    }
    if (moveCount > 0) {
        --moveCount;
    }
    syncViewToPlayer();
    refreshDoors();
    statusMessage = "Undid last move.";
    return true;
}

bool Level::placeTileAt(const Vector2D& gridPos, PlacementTool tool) {
    if (!isInsideBounds(gridPos) || floorCount() == 0) {
        return false;
    }

    const int f = viewFloor;
    const std::size_t gx = static_cast<std::size_t>(gridPos.getx());
    const std::size_t gy = static_cast<std::size_t>(gridPos.gety());
    TileType& tile = floors[static_cast<std::size_t>(f)][gy][gx];
    const bool playerHere = (player.getLayer() == f && player.getPosition() == gridPos);
    const bool boxHere = (boxAtFloor(gridPos, f) != nullptr);
    const bool doorHere = (findDoorMutable(gridPos, f) != nullptr);

    switch (tool) {
        case PlacementTool::Wall:
            if (playerHere) {
                statusMessage = "Cannot place a wall on top of the player.";
                return false;
            }
            removeBoxAt(gridPos, f);
            removeDoorAt(gridPos, f);
            clearPairedStairAt(f, gridPos);
            tile = TileType::WallTile;
            rebuildWallObjects();
            statusMessage = "Placed Wall (Sprite 1).";
            break;

        case PlacementTool::Floor:
            removeBoxAt(gridPos, f);
            removeDoorAt(gridPos, f);
            clearPairedStairAt(f, gridPos);
            tile = TileType::Floor;
            rebuildWallObjects();
            statusMessage = "Placed Floor (Sprite 2).";
            break;

        case PlacementTool::Goal:
            removeDoorAt(gridPos, f);
            clearPairedStairAt(f, gridPos);
            tile = TileType::Goal;
            rebuildWallObjects();
            statusMessage = "Placed Box Target Pad (3rd Sprite).";
            break;

        case PlacementTool::Box:
            if (tile == TileType::WallTile || doorHere) {
                statusMessage = "Clear the wall/door first before placing a box.";
                return false;
            }
            if (tile == TileType::StairsUp || tile == TileType::StairsDown ||
                tile == TileType::Hole || tile == TileType::LiftPad) {
                statusMessage = "Boxes cannot sit on stairs, holes or lift pads.";
                return false;
            }
            if (playerHere) {
                statusMessage = "Cannot place a box on top of the player.";
                return false;
            }
            if (boxHere) {
                statusMessage = "A box is already on this tile.";
                return false;
            }
            if (tile == TileType::Empty) {
                tile = TileType::Floor;
            }
            boxes.push_back(std::make_unique<Box>(gridPos, f, "wood", 1));
            statusMessage = "Placed Box (Sprite 4).";
            break;

        case PlacementTool::Player:
            if (isSolidTile(f, gridPos) || boxHere || doorHere || tile == TileType::Hole) {
                statusMessage = "Player must be placed on an open Floor or Target tile.";
                return false;
            }
            player.setPosition(gridPos);
            player.setLayer(f);
            statusMessage = "Moved Player spawn (floor " + std::to_string(f + 1) + ").";
            break;

        case PlacementTool::Door:
            if (playerHere || boxHere) {
                statusMessage = "Clear player/box before placing a Door.";
                return false;
            }
            removeDoorAt(gridPos, f);
            clearPairedStairAt(f, gridPos);
            tile = TileType::Floor;
            rebuildWallObjects();
            {
                // [FIX] Compute sequential next level and Z-layer (1->2->...->5->1)
                // instead of hardcoding Level 1 <-> Level 2.
                const int nextLvl = (currentLevelNumber < getTotalLevels()) ? (currentLevelNumber + 1) : 1;
                const int nextZ = (currentLevelNumber < getTotalLevels()) ? (activeZLayer + 1) : 0;
                doors.push_back(std::make_unique<Door>(gridPos, f, nextLvl, nextZ));
            }
            statusMessage = "Placed gate Door (unlocks when every floor's targets are filled).";
            break;

        case PlacementTool::StairsUp:
        case PlacementTool::StairsDown: {
            const int delta = (tool == PlacementTool::StairsUp) ? 1 : -1;
            const int other = f + delta;
            if (other < 0 || other >= floorCount()) {
                statusMessage = (delta > 0)
                                    ? "No floor above. Press = to add a floor on top."
                                    : "Already on the ground floor - nothing below.";
                return false;
            }
            if (playerHere || boxHere || boxAtFloor(gridPos, other) != nullptr) {
                statusMessage = "Clear boxes/player from both ends of the stairs first.";
                return false;
            }
            removeDoorAt(gridPos, f);
            removeDoorAt(gridPos, other);
            clearPairedStairAt(f, gridPos);
            clearPairedStairAt(other, gridPos);
            tile = (delta > 0) ? TileType::StairsUp : TileType::StairsDown;
            floors[static_cast<std::size_t>(other)][gy][gx] =
                (delta > 0) ? TileType::StairsDown : TileType::StairsUp;
            rebuildWallObjects();
            statusMessage = "Placed stairs (matching stairs added on floor " + std::to_string(other + 1) + ").";
            break;
        }

        case PlacementTool::Hole:
        case PlacementTool::LiftPad: {
            const bool isHole = (tool == PlacementTool::Hole);
            const int other = isHole ? f - 1 : f + 1;
            if (other < 0 || other >= floorCount()) {
                statusMessage = isHole ? "A hole needs a floor below it."
                                       : "A lift pad needs a floor above it (press = to add one).";
                return false;
            }
            // [FIX] Ensure the adjacent floor cell is not void/wall so boxes pushed into
            // a Hole or LiftPad have a valid landing surface.
            if (isSolidTile(other, gridPos)) {
                statusMessage = isHole ? "Tile below is wall or void - place Floor below first."
                                       : "Tile above is wall or void - place Floor above first.";
                return false;
            }
            if (playerHere || boxHere) {
                statusMessage = "Clear the player/box first.";
                return false;
            }
            removeDoorAt(gridPos, f);
            clearPairedStairAt(f, gridPos);
            tile = isHole ? TileType::Hole : TileType::LiftPad;
            rebuildWallObjects();
            statusMessage = isHole ? "Placed Hole: boxes pushed in fall to the floor below."
                                   : "Placed Lift Pad: boxes pushed on launch to the floor above.";
            break;
        }
    }

    refreshDoors();
    undoStack.clear();
    return true;
}

bool Level::clearTileAt(const Vector2D& gridPos) {
    return placeTileAt(gridPos, PlacementTool::Floor);
}

// One gate for the whole stack: every goal on every floor needs a box.
bool Level::isSolved() const {
    const int goals = getGoalCount();
    const int activeBoxes = getBoxCount();
    if (goals == 0 || activeBoxes < goals) {
        return false;
    }
    return getBoxesOnGoalCount() == goals && getBoxesOnGoalCount() == activeBoxes;
}

bool Level::isCampaignCompleted() const { return campaignCompleted; }

bool Level::hasUnlockedDoor() const {
    for (const auto& door : doors) {
        if (!door->isLocked()) {
            return true;
        }
    }
    return false;
}

int Level::getCurrentLevelNumber() const { return currentLevelNumber; }
int Level::getActiveZLayer() const { return activeZLayer; }
int Level::getWidth() const { return width; }
int Level::getHeight() const { return height; }
int Level::getMoveCount() const { return moveCount; }

int Level::getBoxCount() const {
    int count = 0;
    for (const auto& box : boxes) {
        if (!box->isBurned()) {
            ++count;
        }
    }
    return count;
}

int Level::getGoalCountOnFloor(int floor) const {
    if (floor < 0 || floor >= floorCount()) {
        return 0;
    }
    int count = 0;
    for (const auto& row : floors[static_cast<std::size_t>(floor)]) {
        for (TileType tile : row) {
            if (tile == TileType::Goal) {
                ++count;
            }
        }
    }
    return count;
}

int Level::getGoalCount() const {
    int count = 0;
    for (int f = 0; f < floorCount(); ++f) {
        count += getGoalCountOnFloor(f);
    }
    return count;
}

int Level::getBoxesOnGoalOnFloor(int floor) const {
    int count = 0;
    for (const auto& box : boxes) {
        if (!box->isBurned() && box->getLayer() == floor &&
            tileAt(floor, box->getPosition()) == TileType::Goal) {
            ++count;
        }
    }
    return count;
}

int Level::getBoxesOnGoalCount() const {
    int count = 0;
    for (int f = 0; f < floorCount(); ++f) {
        count += getBoxesOnGoalOnFloor(f);
    }
    return count;
}

const std::string& Level::getStatusMessage() const { return statusMessage; }
Player& Level::getPlayer() { return player; }
const Player& Level::getPlayer() const { return player; }

Level::TileType Level::getBaseTile(const Vector2D& pos) const {
    return tileAt(viewFloor, pos);
}

std::string Level::getStateKey() const {
    std::string key;
    auto put = [&key](int v) { key.push_back(static_cast<char>(v + 64)); };
    put(player.getLayer());
    put(player.getPosition().getx());
    put(player.getPosition().gety());
    for (const auto& box : boxes) {
        put(box->isBurned() ? 1 : 0);
        if (box->isBurned()) {
            continue;
        }
        put(box->getLayer());
        put(box->getPosition().getx());
        put(box->getPosition().gety());
        put(box->isWet() ? 1 : 0);
        put(box->getBushPushCount());
        put(box->getBushPushDir().getx());
        put(box->getBushPushDir().gety());
    }
    return key;
}

void Level::render(sf::RenderTarget& target,
                   const SpriteAssets& assets,
                   sf::Vector2f boardOrigin,
                   float tileSize,
                   bool showGridOverlay) const {
    if (!assets.isLoaded()) {
        return;
    }

    const int f = viewFloor;
    auto cellOrigin = [&](const Vector2D& p) {
        return sf::Vector2f(boardOrigin.x + static_cast<float>(p.getx()) * tileSize,
                            boardOrigin.y + static_cast<float>(p.gety()) * tileSize);
    };

    // Static tiles of the floor being viewed.
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const Vector2D tilePos(x, y);
            const sf::Vector2f cellPos = cellOrigin(tilePos);
            const TileType tile = tileAt(f, tilePos);

            if (tile == TileType::Empty) {
                // Void: draw nothing so upper floors float over the dark background.
            } else if (tile == TileType::WallTile) {
                SpriteAssets::drawScaledSprite(target, assets.getWallTexture(), cellPos, {tileSize, tileSize});
            } else if (tile == TileType::Goal) {
                SpriteAssets::drawScaledSprite(target, assets.getGoalTexture(), cellPos, {tileSize, tileSize});
            } else if (tile == TileType::Water) {
                SpriteAssets::drawScaledSprite(target, assets.getWaterTexture(), cellPos, {tileSize, tileSize});
            } else if (tile == TileType::Lava) {
                SpriteAssets::drawScaledSprite(target, assets.getLavaTexture(), cellPos, {tileSize, tileSize});
            } else if (tile == TileType::Bush) {
                SpriteAssets::drawScaledSprite(target, assets.getFloorTexture(), cellPos, {tileSize, tileSize});
                SpriteAssets::drawScaledSprite(target, assets.getBushTexture(), cellPos, {tileSize, tileSize}, true);
            } else if (tile == TileType::StairsUp || tile == TileType::StairsDown) {
                const bool up = (tile == TileType::StairsUp);
                SpriteAssets::drawScaledSprite(target, assets.getFloorTexture(), cellPos, {tileSize, tileSize});

                sf::RectangleShape tint({tileSize, tileSize});
                tint.setPosition(cellPos);
                tint.setFillColor(up ? sf::Color(70, 150, 230, 95) : sf::Color(235, 150, 60, 95));
                target.draw(tint);

                // Four steps, getting lighter toward the top of the staircase.
                for (int i = 0; i < 4; ++i) {
                    const float shade = static_cast<float>(up ? i : 3 - i);
                    sf::RectangleShape step({tileSize * 0.74f, tileSize * 0.15f});
                    step.setPosition({cellPos.x + tileSize * 0.13f,
                                      cellPos.y + tileSize * (0.12f + 0.19f * static_cast<float>(i))});
                    const std::uint8_t v = static_cast<std::uint8_t>(110 + 28 * shade);
                    step.setFillColor(sf::Color(v, v, static_cast<std::uint8_t>(std::min(255, v + 20))));
                    step.setOutlineThickness(1.f);
                    step.setOutlineColor(sf::Color(30, 34, 46));
                    target.draw(step);
                }
                sf::ConvexShape arrow(3);
                if (up) {
                    arrow.setPoint(0, {cellPos.x + tileSize * 0.50f, cellPos.y + tileSize * 0.10f});
                    arrow.setPoint(1, {cellPos.x + tileSize * 0.30f, cellPos.y + tileSize * 0.34f});
                    arrow.setPoint(2, {cellPos.x + tileSize * 0.70f, cellPos.y + tileSize * 0.34f});
                    arrow.setFillColor(sf::Color(150, 220, 255));
                } else {
                    arrow.setPoint(0, {cellPos.x + tileSize * 0.50f, cellPos.y + tileSize * 0.90f});
                    arrow.setPoint(1, {cellPos.x + tileSize * 0.30f, cellPos.y + tileSize * 0.66f});
                    arrow.setPoint(2, {cellPos.x + tileSize * 0.70f, cellPos.y + tileSize * 0.66f});
                    arrow.setFillColor(sf::Color(255, 205, 130));
                }
                arrow.setOutlineThickness(1.5f);
                arrow.setOutlineColor(sf::Color(20, 24, 34));
                target.draw(arrow);
                if (assets.hasFont()) {
                    sf::Text lbl(assets.getFont(), up ? "UP" : "DOWN", 10);
                    lbl.setPosition({cellPos.x + tileSize * 0.08f, cellPos.y + tileSize * (up ? 0.74f : 0.04f)});
                    lbl.setFillColor(sf::Color(255, 255, 255));
                    target.draw(lbl);
                }
            } else if (tile == TileType::Hole) {
                SpriteAssets::drawScaledSprite(target, assets.getFloorTexture(), cellPos, {tileSize, tileSize});
                sf::RectangleShape rim({tileSize * 0.84f, tileSize * 0.84f});
                rim.setPosition({cellPos.x + tileSize * 0.08f, cellPos.y + tileSize * 0.08f});
                rim.setFillColor(sf::Color(6, 6, 12));
                rim.setOutlineThickness(3.f);
                rim.setOutlineColor(sf::Color(120, 86, 52));
                target.draw(rim);
                sf::RectangleShape deep({tileSize * 0.5f, tileSize * 0.5f});
                deep.setPosition({cellPos.x + tileSize * 0.25f, cellPos.y + tileSize * 0.25f});
                deep.setFillColor(sf::Color(0, 0, 0));
                target.draw(deep);
                if (assets.hasFont()) {
                    sf::Text lbl(assets.getFont(), "HOLE", 10);
                    lbl.setPosition({cellPos.x + tileSize * 0.2f, cellPos.y + tileSize * 0.38f});
                    lbl.setFillColor(sf::Color(200, 170, 130));
                    target.draw(lbl);
                }
            } else if (tile == TileType::LiftPad) {
                SpriteAssets::drawScaledSprite(target, assets.getFloorTexture(), cellPos, {tileSize, tileSize});
                sf::RectangleShape pad({tileSize * 0.8f, tileSize * 0.8f});
                pad.setPosition({cellPos.x + tileSize * 0.1f, cellPos.y + tileSize * 0.1f});
                pad.setFillColor(sf::Color(40, 120, 170));
                pad.setOutlineThickness(3.f);
                pad.setOutlineColor(sf::Color(165, 235, 255));
                target.draw(pad);
                sf::ConvexShape arrow(3);
                arrow.setPoint(0, {cellPos.x + tileSize * 0.50f, cellPos.y + tileSize * 0.20f});
                arrow.setPoint(1, {cellPos.x + tileSize * 0.28f, cellPos.y + tileSize * 0.50f});
                arrow.setPoint(2, {cellPos.x + tileSize * 0.72f, cellPos.y + tileSize * 0.50f});
                arrow.setFillColor(sf::Color(235, 250, 255));
                target.draw(arrow);
                if (assets.hasFont()) {
                    sf::Text lbl(assets.getFont(), "LIFT", 10);
                    lbl.setPosition({cellPos.x + tileSize * 0.24f, cellPos.y + tileSize * 0.56f});
                    lbl.setFillColor(sf::Color(235, 250, 255));
                    target.draw(lbl);
                }
            } else {
                SpriteAssets::drawScaledSprite(target, assets.getFloorTexture(), cellPos, {tileSize, tileSize});
            }

            if (showGridOverlay) {
                sf::RectangleShape cellOutline({tileSize, tileSize});
                cellOutline.setPosition(cellPos);
                cellOutline.setFillColor(sf::Color::Transparent);
                cellOutline.setOutlineThickness(1.f);
                cellOutline.setOutlineColor(sf::Color(255, 255, 255, 45));
                target.draw(cellOutline);
            }
        }
    }

    // Gate door(s) on this floor.
    for (const auto& door : doors) {
        if (door->getLayer() != f) {
            continue;
        }
        const sf::Vector2f cellPos = cellOrigin(door->getPosition());

        sf::RectangleShape frame({tileSize, tileSize});
        frame.setPosition(cellPos);
        frame.setFillColor(door->isLocked() ? sf::Color(86, 56, 44) : sf::Color(35, 110, 95));
        frame.setOutlineThickness(2.5f);
        frame.setOutlineColor(door->isLocked() ? sf::Color(210, 80, 75) : sf::Color(115, 250, 185));
        target.draw(frame);

        sf::RectangleShape inner({tileSize * 0.68f, tileSize * 0.74f});
        inner.setPosition({cellPos.x + tileSize * 0.16f, cellPos.y + tileSize * 0.14f});
        inner.setFillColor(door->isLocked() ? sf::Color(120, 78, 52) : sf::Color(70, 215, 175));
        inner.setOutlineThickness(2.f);
        inner.setOutlineColor(door->isLocked() ? sf::Color(60, 38, 30) : sf::Color(215, 255, 235));
        target.draw(inner);

        if (door->isLocked()) {
            sf::RectangleShape lockBody({tileSize * 0.28f, tileSize * 0.24f});
            lockBody.setPosition({cellPos.x + tileSize * 0.36f, cellPos.y + tileSize * 0.46f});
            lockBody.setFillColor(sf::Color(240, 195, 70));
            lockBody.setOutlineThickness(1.5f);
            lockBody.setOutlineColor(sf::Color(90, 55, 20));
            target.draw(lockBody);
        }

        if (assets.hasFont()) {
            const std::string tag = door->isLocked()
                                        ? "LOCK"
                                        : ("Z" + std::to_string(door->getTargetLayer()));
            sf::Text doorLabel(assets.getFont(), tag, 11);
            doorLabel.setPosition({cellPos.x + tileSize * 0.18f, cellPos.y + tileSize * 0.16f});
            doorLabel.setFillColor(door->isLocked() ? sf::Color(255, 220, 180) : sf::Color(15, 45, 35));
            target.draw(doorLabel);
        }
    }

    // [FIX] Boxes standing on this floor: draw burned crates at most once per tile
    // so multiple boxes burned on the same Lava tile don't stack overlapping sprites.
    std::vector<Vector2D> drawnBurnedPositions;
    for (const auto& box : boxes) {
        if (box->getLayer() != f) {
            continue;
        }
        const Vector2D pos = box->getPosition();
        if (box->isBurned()) {
            const bool alreadyDrawn = std::find(drawnBurnedPositions.begin(),
                                                drawnBurnedPositions.end(), pos) != drawnBurnedPositions.end();
            if (alreadyDrawn) {
                continue;
            }
            drawnBurnedPositions.push_back(pos);
        }
        const sf::Vector2f cellPos = cellOrigin(pos);
        const TileType under = tileAt(f, pos);
        const sf::Texture* tex = &assets.getBoxTexture();
        if (box->isBurned()) {
            tex = &assets.getBoxLavaTexture();
        } else if (under == TileType::Bush) {
            tex = &assets.getBoxBushTexture();
        } else if (box->isWet()) {
            tex = &assets.getBoxWaterTexture();
        } else if (under == TileType::Goal) {
            tex = &assets.getBoxOnGoalTexture();
        }
        SpriteAssets::drawScaledSprite(target, *tex, cellPos, {tileSize, tileSize}, true);
    }

    // Player (only when standing on the floor being viewed).
    if (player.getLayer() == f) {
        const sf::Texture& playerTex = assets.getPlayerTexture(player.getCharacterVariant());
        SpriteAssets::drawScaledSprite(target, playerTex, cellOrigin(player.getPosition()),
                                       {tileSize, tileSize}, true);
    }

    // Floor banner above the board: which floor, and progress here vs. everywhere.
    if (assets.hasFont()) {
        const std::string banner = "FLOOR " + std::to_string(f + 1) + " / " + std::to_string(floorCount()) +
                                   "   targets here " + std::to_string(getBoxesOnGoalOnFloor(f)) + "/" +
                                   std::to_string(getGoalCountOnFloor(f)) +
                                   "   |   all floors " + std::to_string(getBoxesOnGoalCount()) + "/" +
                                   std::to_string(getGoalCount());
        sf::Text label(assets.getFont(), banner, 14);
        label.setPosition({boardOrigin.x, std::max(68.f, boardOrigin.y - 22.f)});
        label.setFillColor(sf::Color(160, 215, 255));
        target.draw(label);
    }
}

void Level::drawAsciiToConsole() const {
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const Vector2D pos(x, y);
            const Door* door = getDoorAt(pos);
            const bool hasBox = (getBoxAt(pos) != nullptr);
            const bool isPlayer = (player.getLayer() == viewFloor && player.getPosition() == pos);
            const bool isGoal = isGoalAt(pos);
            const TileType tile = getBaseTile(pos);

            if (tile == TileType::Empty) {
                std::cout << '_';
            } else if (isWallAt(pos)) {
                std::cout << '#';
            } else if (door != nullptr) {
                door->draw();
            } else if (isPlayer) {
                std::cout << (isGoal ? '+' : '@');
            } else if (hasBox) {
                std::cout << (isGoal ? '*' : '$');
            } else if (tile == TileType::Water) std::cout << '~';
            else if (tile == TileType::Lava) std::cout << 'L';
            else if (tile == TileType::Bush) std::cout << 'B';
            else if (tile == TileType::StairsUp) std::cout << '^';
            else if (tile == TileType::StairsDown) std::cout << 'v';
            else if (tile == TileType::Hole) std::cout << 'H';
            else if (tile == TileType::LiftPad) std::cout << 'P';
            else std::cout << (isGoal ? '.' : ' ');
        }
        std::cout << '\n';
    }
}
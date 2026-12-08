#include "Level.h"
#include "LevelData.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>

using namespace std;

// Authors: Farooq & Nisma

// Author: Farooq
Level::Level()
    : width(0),
      height(0),
      currentLevelNumber(1),
      activeZLayer(0),
      viewFloor(0),
      campaignCompleted(false),
      player(),
      moveCount(0),
      statusMessage("Ready"),
      lastSoundEvent(SoundEvent::None) {}

vector<vector<string>> Level::getLevelFloors(int levelNumber) {
    return LevelData::getBuiltinLevelFloors(levelNumber);
}

vector<string> Level::getLevelAscii(int levelNumber) {
    return LevelData::getBuiltinLevelFloors(levelNumber).front();
}

bool Level::loadLevel(int levelNumber, int characterVariant) {
    currentLevelNumber = clamp(levelNumber, 1, getTotalLevels());
    const int layerForLevel = currentLevelNumber - 1;
    campaignCompleted = false;

    const bool ok = loadFromFloors(getLevelFloors(currentLevelNumber), characterVariant, layerForLevel);
    if (ok) {
        statusMessage = "Level " + to_string(currentLevelNumber) + " (" +
                        to_string(floorCount()) +
                        " floors): fill every target on every floor to unlock the door! "
                        "Stairs ^ v, lift pads and holes link the floors.";
    }
    return ok;
}

bool Level::loadFromAscii(const vector<string>& asciiMap,
                          int characterVariant,
                          int zLayer) {
    return loadFromFloors({asciiMap}, characterVariant, zLayer);
}

bool Level::loadFromFloors(const vector<vector<string>>& floorMaps,
                           int characterVariant,
                           int zLayer) {
    if (floorMaps.empty() || floorMaps.front().empty()) {
        return false;
    }

    height = 0;
    width = 0;
    for (const auto& floorMap : floorMaps) {
        height = max(height, static_cast<int>(floorMap.size()));
        for (const string& row : floorMap) {
            width = max(width, static_cast<int>(row.size()));
        }
    }
    if (width == 0 || height == 0) {
        return false;
    }

    activeZLayer = zLayer;
    campaignCompleted = false;
    floors.assign(floorMaps.size(),
                  vector<vector<TileType>>(
                      static_cast<size_t>(height),
                      vector<TileType>(static_cast<size_t>(width), TileType::Floor)));
    walls.clear();
    boxes.clear();
    doors.clear();
    undoStack.clear();
    moveCount = 0;
    lastSoundEvent = SoundEvent::None;

    const int nextLvl = (currentLevelNumber < getTotalLevels()) ? (currentLevelNumber + 1) : 1;
    const int nextZ = (currentLevelNumber < getTotalLevels()) ? (activeZLayer + 1) : 0;

    // Author: Nisma
    bool foundPlayer = false;
    for (size_t f = 0; f < floorMaps.size(); ++f) {
        const int floorIdx = static_cast<int>(f);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const Vector2D pos(x, y);
                char symbol = (f == 0) ? ' ' : '_';
                if (static_cast<size_t>(y) >= floorMaps[f].size()) {
                    symbol = '_';
                } else if (static_cast<size_t>(x) < floorMaps[f][static_cast<size_t>(y)].size()) {
                    symbol = floorMaps[f][static_cast<size_t>(y)][static_cast<size_t>(x)];
                }

                TileType& tile = floors[f][static_cast<size_t>(y)][static_cast<size_t>(x)];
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
                        doors.push_back(make_unique<Door>(pos, floorIdx, nextLvl, nextZ));
                        break;
                    case '$':
                        tile = TileType::Floor;
                        boxes.push_back(make_unique<Box>(pos, floorIdx, "wood", 1));
                        break;
                    case '*':
                        tile = TileType::Goal;
                        boxes.push_back(make_unique<Box>(pos, floorIdx, "wood", 1));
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
    statusMessage = "Level " + to_string(currentLevelNumber) + " (Z" +
                    to_string(activeZLayer) + ") loaded.";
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
                if (floors[static_cast<size_t>(f)][static_cast<size_t>(y)][static_cast<size_t>(x)] ==
                    TileType::WallTile) {
                    walls.push_back(make_unique<Wall>(Vector2D(x, y), f));
                }
            }
        }
    }
}

// Author: Farroq
int Level::playerFloor() const { return player.getLayer(); }
int Level::floorCount() const { return static_cast<int>(floors.size()); }
int Level::getFloorCount() const { return floorCount(); }
int Level::getViewFloor() const { return viewFloor; }

void Level::syncViewToPlayer() {
    viewFloor = clamp(playerFloor(), 0, max(0, floorCount() - 1));
}

bool Level::isInsideBounds(const Vector2D& pos) const {
    return pos.getx() >= 0 && pos.getx() < width && pos.gety() >= 0 && pos.gety() < height;
}

Level::TileType Level::tileAt(int floor, const Vector2D& pos) const {
    if (floor < 0 || floor >= floorCount() || !isInsideBounds(pos)) {
        return TileType::Empty;
    }
    return floors[static_cast<size_t>(floor)][static_cast<size_t>(pos.gety())]
                 [static_cast<size_t>(pos.getx())];
}

bool Level::isSolidTile(int floor, const Vector2D& pos) const {
    const TileType t = tileAt(floor, pos);
    return t == TileType::WallTile || t == TileType::Empty;
}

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

BoardObject* Level::findInteractiveObject(const Vector2D& pos, int floor) {
    if (Door* door = findDoorMutable(pos, floor)) {
        return door;
    }
    return findBoxMutable(pos, floor);
}

void Level::updateObjects() {
    vector<BoardObject*> allObjects;
    allObjects.reserve(walls.size() + boxes.size() + doors.size());
    for (const auto& wall : walls) {
        allObjects.push_back(wall.get());
    }
    for (const auto& box : boxes) {
        allObjects.push_back(box.get());
    }
    for (const auto& door : doors) {
        allObjects.push_back(door.get());
    }
    for (BoardObject* obj : allObjects) {
        obj->update(*this);
    }
}

void Level::refreshDoors() {
    updateObjects();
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

// Author: Farooq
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
            statusMessage = "Box stuck in bush! Push " + to_string(pushes) +
                            "/3 in the same direction to release it.";
            return true;
        }
    }

    const bool slipped = box.isWet();
    box.setPosition(pushTarget);
    box.setLayer(destFloor);
    box.resetBushProgress();

    const TileType destTile = tileAt(destFloor, pushTarget);
    const string travel = (destFloor < floor)
                                   ? "Box fell through the hole to floor "
                                   : "Box was launched up to floor ";
    if (destTile == TileType::Lava) {
        box.setBurned(true);
        box.setWet(false);
        statusMessage = "Box burned in LAVA and was destroyed! Press R to restart (1 less box).";
        lastSoundEvent = SoundEvent::LavaBurn;
    } else if (destTile == TileType::Water) {
        box.setWet(true);
        statusMessage = destFloor != floor
                            ? travel + to_string(destFloor + 1) + " and got wet!"
                            : "Box got water on it! Next push will slip 90 deg left!";
        lastSoundEvent = SoundEvent::WaterSplash;
    } else {
        box.setWet(false);
        if (destFloor != floor) {
            statusMessage = travel + to_string(destFloor + 1) +
                            (destTile == TileType::Goal ? " onto a target pad!" : "!");
            lastSoundEvent = (destFloor > floor) ? SoundEvent::LiftPad : SoundEvent::HoleDrop;
        } else if (destTile == TileType::Bush) {
            statusMessage = "Box stuck in bush! Push 3 times in same direction to free it.";
        } else if (destTile == TileType::Goal) {
            statusMessage = slipped ? "Wet box slipped onto target pad!" : "Crate placed on target pad!";
            lastSoundEvent = SoundEvent::GoalPlaced;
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
        lastSoundEvent = SoundEvent::DoorEntered;
        return;
    }

    loadLevel(destLevel, charVariant);
    activeZLayer = destLayer;
    statusMessage = "Passed through the gate into Level " + to_string(currentLevelNumber) +
                    " (Z" + to_string(destLayer) + ")!";
    lastSoundEvent = SoundEvent::DoorEntered;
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
    statusMessage = string(delta > 0 ? "Climbed up to floor " : "Went down to floor ") +
                    to_string(toFloor + 1) + " of " + to_string(floorCount()) + ".";
    lastSoundEvent = SoundEvent::StairsUsed;
    refreshDoors();
    return true;
}

bool Level::tryMovePlayer(const Vector2D& direction) {
    lastSoundEvent = SoundEvent::None;
    if (abs(direction.getx()) + abs(direction.gety()) != 1) {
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
        lastSoundEvent = SoundEvent::LavaBurn;
        return false;
    }
    if (targetTile == TileType::Hole) {
        statusMessage = "That's a hole - you'd fall! Push a box into it instead.";
        return false;
    }

    BoardObject* targetObj = findInteractiveObject(targetPos, floor);
    if (Door* hitDoor = dynamic_cast<Door*>(targetObj)) {
        hitDoor->update(*this);
        if (hitDoor->isLocked()) {
            statusMessage = "Door is locked! Place all boxes on target pads (" +
                            to_string(getBoxesOnGoalCount()) + "/" +
                            to_string(getGoalCount()) + ", all floors) to unlock.";
            lastSoundEvent = SoundEvent::DoorLocked;
            return false;
        }
        player.setPosition(targetPos);
        ++moveCount;
        targetObj->OnInteract(player, *this);
        return true;
    }

    if (targetTile == TileType::StairsUp) {
        return useStairs(targetPos, +1);
    }
    if (targetTile == TileType::StairsDown) {
        return useStairs(targetPos, -1);
    }

    MoveSnapshot snapshot = makeSnapshot();

    Box* hitBox = dynamic_cast<Box*>(targetObj);
    bool boxRemainedInBush = false;
    if (hitBox != nullptr) {
        const Vector2D boxBefore = hitBox->getPosition();
        const int boxFloorBefore = hitBox->getLayer();
        const int bushBefore = hitBox->getBushPushCount();
        const Vector2D bushDirBefore = hitBox->getBushPushDir();
        player.setPendingMoveDirection(direction);
        targetObj->OnInteract(player, *this);
        player.setPendingMoveDirection(Vector2D(0, 0));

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

    undoStack.push_back(move(snapshot));
    if (!boxRemainedInBush) {
        player.setPosition(targetPos);
    }
    ++moveCount;

    const bool wasUnlockedBefore = hasUnlockedDoor();
    refreshDoors();
    if (isSolved()) {
        if (!wasUnlockedBefore) {
            lastSoundEvent = SoundEvent::DoorUnlocked;
        }
        if (!doors.empty()) {
            statusMessage = "ALL FLOORS DONE - DOOR UNLOCKED! Walk through the glowing door (Z" +
                            to_string(activeZLayer) + " -> Z" +
                            to_string(doors.front()->getTargetLayer()) + ")!";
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
        for (size_t i = 0; i < boxes.size(); ++i) {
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
    for (const auto& row : floors[static_cast<size_t>(floor)]) {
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

const string& Level::getStatusMessage() const { return statusMessage; }
Level::SoundEvent Level::consumeSoundEvent() {
    const SoundEvent event = lastSoundEvent;
    lastSoundEvent = SoundEvent::None;
    return event;
}
Player& Level::getPlayer() { return player; }
const Player& Level::getPlayer() const { return player; }

Level::TileType Level::getBaseTile(const Vector2D& pos) const {
    return tileAt(viewFloor, pos);
}

string Level::getStateKey() const {
    string key;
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

// Author: Nisma
void Level::render(sf::RenderTarget& target,
                   const SpriteAssets& assets,
                   sf::Vector2f boardOrigin,
                   float tileSize) const {
    if (!assets.isLoaded()) {
        return;
    }

    const int f = viewFloor;
    auto cellOrigin = [&](const Vector2D& p) {
        return sf::Vector2f(boardOrigin.x + static_cast<float>(p.getx()) * tileSize,
                            boardOrigin.y + static_cast<float>(p.gety()) * tileSize);
    };

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const Vector2D tilePos(x, y);
            const sf::Vector2f cellPos = cellOrigin(tilePos);
            const TileType tile = tileAt(f, tilePos);

            if (tile == TileType::Empty) {
            } else if (tile == TileType::WallTile) {
                SpriteAssets::drawScaledSprite(target, assets.getWallTexture(), cellPos, {tileSize, tileSize});
            } else if (tile == TileType::Goal) {
                SpriteAssets::drawScaledSprite(target, assets.getGoalTexture(), cellPos, {tileSize, tileSize});
            } else if (tile == TileType::Water) {
                SpriteAssets::drawScaledSprite(target, assets.getFloorTexture(), cellPos, {tileSize, tileSize});
                SpriteAssets::drawScaledSprite(target, assets.getWaterTexture(), cellPos, {tileSize, tileSize}, true);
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

                for (int i = 0; i < 4; ++i) {
                    const float shade = static_cast<float>(up ? i : 3 - i);
                    sf::RectangleShape step({tileSize * 0.74f, tileSize * 0.15f});
                    step.setPosition({cellPos.x + tileSize * 0.13f,
                                      cellPos.y + tileSize * (0.12f + 0.19f * static_cast<float>(i))});
                    const uint8_t v = static_cast<uint8_t>(110 + 28 * shade);
                    step.setFillColor(sf::Color(v, v, static_cast<uint8_t>(min(255, v + 20))));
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
        }
    }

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
            const string tag = door->isLocked()
                                        ? "LOCK"
                                        : ("Z" + to_string(door->getTargetLayer()));
            sf::Text doorLabel(assets.getFont(), tag, 11);
            doorLabel.setPosition({cellPos.x + tileSize * 0.18f, cellPos.y + tileSize * 0.16f});
            doorLabel.setFillColor(door->isLocked() ? sf::Color(255, 220, 180) : sf::Color(15, 45, 35));
            target.draw(doorLabel);
        }
    }

    vector<Vector2D> drawnBurnedPositions;
    for (const auto& box : boxes) {
        if (box->getLayer() != f) {
            continue;
        }
        const Vector2D pos = box->getPosition();
        if (box->isBurned()) {
            const bool alreadyDrawn = find(drawnBurnedPositions.begin(),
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

    if (player.getLayer() == f) {
        const sf::Texture& playerTex = assets.getPlayerTexture(player.getCharacterVariant());
        SpriteAssets::drawScaledSprite(target, playerTex, cellOrigin(player.getPosition()),
                                       {tileSize, tileSize}, true);
    }

    if (assets.hasFont()) {
        const string banner = "FLOOR " + to_string(f + 1) + " / " + to_string(floorCount()) +
                                   "   targets here " + to_string(getBoxesOnGoalOnFloor(f)) + "/" +
                                   to_string(getGoalCountOnFloor(f)) +
                                   "   |   all floors " + to_string(getBoxesOnGoalCount()) + "/" +
                                   to_string(getGoalCount());
        sf::Text label(assets.getFont(), banner, 14);
        label.setPosition({boardOrigin.x, max(68.f, boardOrigin.y - 22.f)});
        label.setFillColor(sf::Color(160, 215, 255));
        target.draw(label);
    }
}

// Author: Nisma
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
                cout << '_';
            } else if (isWallAt(pos)) {
                cout << '#';
            } else if (door != nullptr) {
                door->draw();
            } else if (isPlayer) {
                cout << (isGoal ? '+' : '@');
            } else if (hasBox) {
                cout << (isGoal ? '*' : '$');
            } else if (tile == TileType::Water) cout << '~';
            else if (tile == TileType::Lava) cout << 'L';
            else if (tile == TileType::Bush) cout << 'B';
            else if (tile == TileType::StairsUp) cout << '^';
            else if (tile == TileType::StairsDown) cout << 'v';
            else if (tile == TileType::Hole) cout << 'H';
            else if (tile == TileType::LiftPad) cout << 'P';
            else cout << (isGoal ? '.' : ' ');
        }
        cout << '\n';
    }
}
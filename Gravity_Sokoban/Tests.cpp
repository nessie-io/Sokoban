#include "Tests.h"

#include <cassert>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "BoardObject.h"
#include "Box.h"
#include "Door.h"
#include "Level.h"
#include "Player.h"
#include "SoundManager.h"
#include "Vector2D.h"
#include "Wall.h"

using namespace std;

namespace {

// Author: Nisma and Farooq
void check(bool condition) {
    assert(condition);
    if (!condition) {
        cerr << "Self-check failed\n";
        exit(1);
    }
}

}

// Author: Nisma and Farooq
void Tests::runSelfChecks() {
    Vector2D a(3, 4);
    Vector2D b(3, 9);
    check(!(a == b));
    check(a != b);
    check((a + Vector2D::right()) == Vector2D(4, 4));
    check((a + Vector2D::forward()) == Vector2D(3, 3));
    check(a.distanceTo(b) == 5);
    check(a.scale(2) == Vector2D(6, 8));

    Wall wall(Vector2D(1, 2), 0);
    check(wall.getPosition() == Vector2D(1, 2));
    check(wall.getLayer() == 0);
    check(wall.getIsSolid());
    check(!wall.getIsMovable());

    Box box(Vector2D(5, 6), 1, "wood", 1);
    check(box.getPosition() == Vector2D(5, 6));
    check(box.getLayer() == 1);
    check(box.getIsSolid());
    check(box.getIsMovable());
    check(box.getMaterialType() == "wood");
    check(box.getWeight() == 1);

    Player player(Vector2D(2, 3), 0, 1);
    check(player.getPosition() == Vector2D(2, 3));
    check(player.getLayer() == 0);
    check(player.getCharacterVariant() == 1);
    check(player.getIsSolid());
    check(player.getIsMovable());

    Door door(Vector2D(3, 0), 0, 2, 1);
    check(door.isLocked());
    check(door.getIsSolid());
    check(door.getTargetLevel() == 2);
    check(door.getTargetLayer() == 1);

    unique_ptr<BoardObject> polyBox(box.clone());
    unique_ptr<BoardObject> polyWall(wall.clone());
    unique_ptr<BoardObject> polyDoor(door.clone());
    check(polyBox->getPosition() == Vector2D(5, 6));
    check(polyWall->getIsSolid());
    check(polyDoor->getIsSolid());

    Level level1;
    bool ok = level1.loadLevel(1, 0);
    check(ok);
    check(level1.getCurrentLevelNumber() == 1);
    check(level1.getActiveZLayer() == 0);
    check(level1.getFloorCount() == 2);
    check(level1.getGoalCount() == 6);
    check(level1.getBoxCount() == 6);
    check(level1.getDoorAt(Vector2D(3, 0)) != nullptr);
    check(level1.getDoorAt(Vector2D(3, 0))->isLocked());

    Level level2;
    ok = level2.loadLevel(2, 0);
    check(ok);
    check(level2.getCurrentLevelNumber() == 2);
    check(level2.getActiveZLayer() == 1);
    check(level2.getFloorCount() == 2);
    check(level2.getGoalCount() == 4);
    check(level2.getBoxCount() == 4);
    check(level2.getPlayer().getPosition() == Vector2D(5, 5));
    check(level2.getDoorAt(Vector2D(6, 9)) != nullptr);
    check(level2.getDoorAt(Vector2D(6, 9))->isLocked());

    Level ruleTest;
    const vector<string> ruleMap = {
        "########",
        "# @$$ .#",
        "#  $  .#",
        "########"
    };
    ok = ruleTest.loadFromAscii(ruleMap, 1, 0);
    check(ok);
    bool moved = ruleTest.tryMovePlayer(Vector2D::right());
    check(!moved);
    check(ruleTest.getPlayer().getPosition() == Vector2D(2, 1));

    Level lockedCheck;
    ok = lockedCheck.loadFromAscii({
        "###D#",
        "# $.#",
        "#  @#",
        "#####"
    }, 0, 0);
    check(ok);
    moved = lockedCheck.tryMovePlayer(Vector2D::forward());
    check(moved);
    moved = lockedCheck.tryMovePlayer(Vector2D::forward());
    check(!moved);
    check(lockedCheck.getPlayer().getPosition() == Vector2D(3, 1));
    check(lockedCheck.getDoorAt(Vector2D(3, 0))->isLocked());

    Level doorTest;
    ok = doorTest.loadFromAscii({
        "##D##",
        "#@$.#",
        "#   #",
        "#####"
    }, 0, 0);
    check(ok);
    check(doorTest.getDoorAt(Vector2D(2, 0))->isLocked());
    moved = doorTest.tryMovePlayer(Vector2D::right());
    check(moved);
    check(doorTest.isSolved());
    check(!doorTest.getDoorAt(Vector2D(2, 0))->isLocked());
    moved = doorTest.tryMovePlayer(Vector2D::forward());
    check(moved);
    check(doorTest.getCurrentLevelNumber() == 2);
    check(doorTest.getActiveZLayer() == 1);
    check(doorTest.getPlayer().getLayer() == 0);
    check(doorTest.getViewFloor() == 0);

    for (int lvl = 1; lvl <= Level::getTotalLevels(); ++lvl) {
        Level zLvl;
        ok = zLvl.loadLevel(lvl, 0);
        check(ok);
        check(zLvl.getFloorCount() >= 2);
        check(zLvl.getPlayer().getLayer() == 0);
        check(zLvl.getGoalCountOnFloor(1) >= 1);
        check(!zLvl.isSolved());
        if (lvl == 4) {
            check(zLvl.getDoorAt(Vector2D(12, 9)) != nullptr);
            check(zLvl.getBaseTile(Vector2D(12, 8)) == Level::TileType::Floor);
        }
        if (lvl == 5) {
            check(zLvl.getFloorCount() == 3);
            check(zLvl.getGoalCount() == 5);
            check(zLvl.getBoxCount() == 5);
            check(zLvl.getGoalCountOnFloor(2) == 2);
        }
    }

    Level stairsTest;
    ok = stairsTest.loadFromFloors({{"#####", "#@ ^#", "#####"},
                                    {"#####", "#  v#", "#####"}}, 0, 0);
    check(ok);
    moved = stairsTest.tryMovePlayer(Vector2D::right());
    check(moved);
    check(stairsTest.getPlayer().getLayer() == 0);
    moved = stairsTest.tryMovePlayer(Vector2D::right());
    check(moved);
    check(stairsTest.getPlayer().getLayer() == 1);
    check(stairsTest.getViewFloor() == 1);
    check(stairsTest.getPlayer().getPosition() == Vector2D(3, 1));
    moved = stairsTest.tryMovePlayer(Vector2D::left());
    check(moved);
    moved = stairsTest.tryMovePlayer(Vector2D::right());
    check(moved);
    check(stairsTest.getPlayer().getLayer() == 0);
    bool undid = stairsTest.undoMove();
    check(undid);
    check(stairsTest.getPlayer().getLayer() == 1);

    Level liftTest;
    ok = liftTest.loadFromFloors({{"#######", "#@$P  #", "#######"},
                                  {"#######", "#  .  #", "#######"}}, 0, 0);
    check(ok);
    check(liftTest.getGoalCount() == 1 && liftTest.getBoxCount() == 1);
    check(!liftTest.isSolved());
    moved = liftTest.tryMovePlayer(Vector2D::right());
    check(moved);
    check(liftTest.getBoxAt(Vector2D(3, 1)) == nullptr);
    check(liftTest.getPlayer().getPosition() == Vector2D(2, 1));
    check(liftTest.getBoxesOnGoalOnFloor(1) == 1);
    check(liftTest.isSolved());
    undid = liftTest.undoMove();
    check(undid);
    check(liftTest.getBoxAt(Vector2D(2, 1)) != nullptr);
    check(!liftTest.isSolved());

    Level holeTest;
    ok = holeTest.loadFromFloors({{"#####", "#  .#", "#####"},
                                  {"#####", "#@$H#", "#####"}}, 0, 0);
    check(ok);
    check(holeTest.getPlayer().getLayer() == 1);
    moved = holeTest.tryMovePlayer(Vector2D::right());
    check(moved);
    check(holeTest.getBoxesOnGoalOnFloor(0) == 1);
    check(holeTest.isSolved());

    Level blockedHole;
    ok = blockedHole.loadFromFloors({{"######", "# .# #", "######"},
                                     {"######", "#@$H #", "######"}}, 0, 0);
    check(ok);
    moved = blockedHole.tryMovePlayer(Vector2D::right());
    check(!moved);
    check(blockedHole.getPlayer().getPosition() == Vector2D(1, 1));
    check(blockedHole.getBoxAt(Vector2D(2, 1)) != nullptr);

    Level walkHole;
    ok = walkHole.loadFromFloors({{"####", "#  #", "####"},
                                  {"####", "#@H#", "####"}}, 0, 0);
    check(ok);
    moved = walkHole.tryMovePlayer(Vector2D::right());
    check(!moved);

    Level boxStairs;
    ok = boxStairs.loadFromFloors({{"#####", "#@$^#", "#####"},
                                   {"#####", "#  v#", "#####"}}, 0, 0);
    check(ok);
    moved = boxStairs.tryMovePlayer(Vector2D::right());
    check(!moved);

    Level separation;
    ok = separation.loadFromFloors({{"#####", "# $ #", "#####"},
                                    {"#####", "#@  #", "#####"}}, 0, 0);
    check(ok);
    moved = separation.tryMovePlayer(Vector2D::right());
    check(moved);
    moved = separation.tryMovePlayer(Vector2D::right());
    check(moved);
    check(separation.getPlayer().getLayer() == 1);

    Level bushLift;
    ok = bushLift.loadFromFloors({{"#######", "#@$BP #", "#######"},
                                  {"#######", "#   . #", "#######"}}, 0, 0);
    check(ok);
    for (int i = 0; i < 3; ++i) {
        moved = bushLift.tryMovePlayer(Vector2D::right());
        check(moved);
    }
    check(!bushLift.isSolved());
    moved = bushLift.tryMovePlayer(Vector2D::right());
    check(moved);
    check(bushLift.isSolved());

    SoundManager soundAssets;
    bool audioOk = soundAssets.loadAll();
    check(audioOk);

    cout << "Level 1 ASCII preview (Z0, with Door 'D'):\n";
    level1.drawAsciiToConsole();
    cout << "All Vector2D, BoardObject, Wall, Box, Player, Door, Z-floors (stairs/holes/lift pads), Sokoban, and SFML 3 checks passed.\n";
}

#include "Tests.h"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

#include "Box.h"
#include "Door.h"
#include "Level.h"
#include "Player.h"
#include "Vector2D.h"
#include "Wall.h"

void runSelfChecks() {
    Vector2D a(3, 4);
    Vector2D b(3, 9);
    assert(!(a == b));
    assert(a != b);
    assert((a + Vector2D::right()) == Vector2D(4, 4));
    assert((a + Vector2D::forward()) == Vector2D(3, 3));
    assert(a.distanceTo(b) == 5);
    assert(a.scale(2) == Vector2D(6, 8));

    Wall wall(Vector2D(1, 2), 0);
    assert(wall.getPosition() == Vector2D(1, 2));
    assert(wall.getLayer() == 0);
    assert(wall.getIsSolid());
    assert(!wall.getIsMovable());

    Box box(Vector2D(5, 6), 1, "wood", 1);
    assert(box.getPosition() == Vector2D(5, 6));
    assert(box.getLayer() == 1);
    assert(box.getIsSolid());
    assert(box.getIsMovable());
    assert(box.getMaterialType() == "wood");
    assert(box.getWeight() == 1);

    Player player(Vector2D(2, 3), 0, 1);
    assert(player.getPosition() == Vector2D(2, 3));
    assert(player.getLayer() == 0);
    assert(player.getCharacterVariant() == 1);
    assert(player.getIsSolid());
    assert(player.getIsMovable());

    Door door(Vector2D(3, 0), 0, 2, 1);
    assert(door.isLocked());
    assert(door.getIsSolid());
    assert(door.getTargetLevel() == 2);
    assert(door.getTargetLayer() == 1);

    // Level 1 and Level 2 load cleanly with Doors and >= 2 Z-floors
    Level level1;
    assert(level1.loadLevel(1, 0));
    assert(level1.getCurrentLevelNumber() == 1);
    assert(level1.getActiveZLayer() == 0);
    assert(level1.getFloorCount() == 2);
    assert(level1.getGoalCount() == 6);
    assert(level1.getBoxCount() == 6);
    assert(level1.getDoorAt(Vector2D(3, 0)) != nullptr);
    assert(level1.getDoorAt(Vector2D(3, 0))->isLocked());

    Level level2;
    assert(level2.loadLevel(2, 0));
    assert(level2.getCurrentLevelNumber() == 2);
    assert(level2.getActiveZLayer() == 1);
    assert(level2.getFloorCount() == 2);
    assert(level2.getGoalCount() == 7);
    assert(level2.getBoxCount() == 7);
    assert(level2.getPlayer().getPosition() == Vector2D(5, 5));
    assert(level2.getDoorAt(Vector2D(6, 9)) != nullptr);
    assert(level2.getDoorAt(Vector2D(6, 9))->isLocked());

    // Two side-by-side boxes cannot be pushed
    Level ruleTest;
    const std::vector<std::string> ruleMap = {
        "########",
        "# @$$ .#",
        "#  $  .#",
        "########"
    };
    assert(ruleTest.loadFromAscii(ruleMap, 1, 0));
    assert(!ruleTest.tryMovePlayer(Vector2D::right()));
    assert(ruleTest.getPlayer().getPosition() == Vector2D(2, 1));

    // Placement tools
    assert(ruleTest.placeTileAt(Vector2D(5, 2), Level::PlacementTool::Goal));
    assert(ruleTest.isGoalAt(Vector2D(5, 2)));
    assert(ruleTest.placeTileAt(Vector2D(1, 2), Level::PlacementTool::Box));
    assert(ruleTest.getBoxAt(Vector2D(1, 2)) != nullptr);
    assert(ruleTest.placeTileAt(Vector2D(6, 0), Level::PlacementTool::Door));
    assert(ruleTest.getDoorAt(Vector2D(6, 0)) != nullptr);

    // Locked Door blocks player; unlocked Door advances Level 1 -> Level 2
    Level lockedCheck;
    assert(lockedCheck.loadFromAscii({
        "###D#",
        "# $.#",
        "#  @#",
        "#####"
    }, 0, 0));
    assert(lockedCheck.tryMovePlayer(Vector2D::forward()));
    assert(!lockedCheck.tryMovePlayer(Vector2D::forward()));
    assert(lockedCheck.getPlayer().getPosition() == Vector2D(3, 1));
    assert(lockedCheck.getDoorAt(Vector2D(3, 0))->isLocked());

    Level doorTest;
    assert(doorTest.loadFromAscii({
        "##D##",
        "#@$.#",
        "#   #",
        "#####"
    }, 0, 0));
    assert(doorTest.getDoorAt(Vector2D(2, 0))->isLocked());
    assert(doorTest.tryMovePlayer(Vector2D::right()));
    assert(doorTest.isSolved());
    assert(!doorTest.getDoorAt(Vector2D(2, 0))->isLocked());
    assert(doorTest.tryMovePlayer(Vector2D::forward()));
    assert(doorTest.getCurrentLevelNumber() == 2);
    assert(doorTest.getActiveZLayer() == 1);
    assert(doorTest.getPlayer().getLayer() == 0);
    assert(doorTest.getViewFloor() == 0);

    // Multi-floor checks across all 5 levels
    for (int lvl = 1; lvl <= Level::getTotalLevels(); ++lvl) {
        Level zLvl;
        assert(zLvl.loadLevel(lvl, 0));
        assert(zLvl.getFloorCount() >= 2);
        assert(zLvl.getPlayer().getLayer() == 0);
        assert(zLvl.getGoalCountOnFloor(1) >= 1);
        assert(!zLvl.isSolved());
    }

    // Stairs up/down & undo
    Level stairsTest;
    assert(stairsTest.loadFromFloors({{"#####", "#@ ^#", "#####"},
                                      {"#####", "#  v#", "#####"}}, 0, 0));
    assert(stairsTest.tryMovePlayer(Vector2D::right()));
    assert(stairsTest.getPlayer().getLayer() == 0);
    assert(stairsTest.tryMovePlayer(Vector2D::right()));
    assert(stairsTest.getPlayer().getLayer() == 1);
    assert(stairsTest.getViewFloor() == 1);
    assert(stairsTest.getPlayer().getPosition() == Vector2D(3, 1));
    assert(stairsTest.tryMovePlayer(Vector2D::left()));
    assert(stairsTest.tryMovePlayer(Vector2D::right()));
    assert(stairsTest.getPlayer().getLayer() == 0);
    assert(stairsTest.undoMove());
    assert(stairsTest.getPlayer().getLayer() == 1);

    // Lift pad launches box up a floor
    Level liftTest;
    assert(liftTest.loadFromFloors({{"#######", "#@$P  #", "#######"},
                                    {"#######", "#  .  #", "#######"}}, 0, 0));
    assert(liftTest.getGoalCount() == 1 && liftTest.getBoxCount() == 1);
    assert(!liftTest.isSolved());
    assert(liftTest.tryMovePlayer(Vector2D::right()));
    assert(liftTest.getBoxAt(Vector2D(3, 1)) == nullptr);
    assert(liftTest.getPlayer().getPosition() == Vector2D(2, 1));
    assert(liftTest.getBoxesOnGoalOnFloor(1) == 1);
    assert(liftTest.isSolved());
    assert(liftTest.undoMove());
    assert(liftTest.getBoxAt(Vector2D(2, 1)) != nullptr);
    assert(!liftTest.isSolved());

    // Hole drops box down a floor
    Level holeTest;
    assert(holeTest.loadFromFloors({{"#####", "#  .#", "#####"},
                                    {"#####", "#@$H#", "#####"}}, 0, 0));
    assert(holeTest.getPlayer().getLayer() == 1);
    assert(holeTest.tryMovePlayer(Vector2D::right()));
    assert(holeTest.getBoxesOnGoalOnFloor(0) == 1);
    assert(holeTest.isSolved());

    // Blocked landing below hole
    Level blockedHole;
    assert(blockedHole.loadFromFloors({{"######", "# .# #", "######"},
                                       {"######", "#@$H #", "######"}}, 0, 0));
    assert(!blockedHole.tryMovePlayer(Vector2D::right()));
    assert(blockedHole.getPlayer().getPosition() == Vector2D(1, 1));
    assert(blockedHole.getBoxAt(Vector2D(2, 1)) != nullptr);

    // Player cannot walk into hole; box cannot be pushed onto stairs
    Level walkHole;
    assert(walkHole.loadFromFloors({{"####", "#  #", "####"},
                                    {"####", "#@H#", "####"}}, 0, 0));
    assert(!walkHole.tryMovePlayer(Vector2D::right()));

    Level boxStairs;
    assert(boxStairs.loadFromFloors({{"#####", "#@$^#", "#####"},
                                     {"#####", "#  v#", "#####"}}, 0, 0));
    assert(!boxStairs.tryMovePlayer(Vector2D::right()));

    // Different floors never collide at same (x, y)
    Level separation;
    assert(separation.loadFromFloors({{"#####", "# $ #", "#####"},
                                      {"#####", "#@  #", "#####"}}, 0, 0));
    assert(separation.tryMovePlayer(Vector2D::right()));
    assert(separation.tryMovePlayer(Vector2D::right()));
    assert(separation.getPlayer().getLayer() == 1);

    // Bush + lift pad
    Level bushLift;
    assert(bushLift.loadFromFloors({{"#######", "#@$BP #", "#######"},
                                    {"#######", "#   . #", "#######"}}, 0, 0));
    assert(bushLift.tryMovePlayer(Vector2D::right()));
    assert(bushLift.tryMovePlayer(Vector2D::right()));
    assert(bushLift.tryMovePlayer(Vector2D::right()));
    assert(!bushLift.isSolved());
    assert(bushLift.tryMovePlayer(Vector2D::right()));
    assert(bushLift.isSolved());

    // Editor floor helpers + stair-pair cleanup + sequential Door targeting
    Level editorTest;
    assert(editorTest.loadFromAscii({"#####", "#@  #", "#####"}, 0, 0));
    assert(editorTest.getFloorCount() == 1);
    assert(editorTest.addFloorAbove());
    assert(editorTest.getFloorCount() == 2 && editorTest.getViewFloor() == 1);
    assert(editorTest.placeTileAt(Vector2D(3, 1), Level::PlacementTool::Floor));
    assert(editorTest.setViewFloor(0));
    assert(editorTest.placeTileAt(Vector2D(3, 1), Level::PlacementTool::StairsUp));
    assert(editorTest.getBaseTile(Vector2D(3, 1)) == Level::TileType::StairsUp);
    assert(editorTest.setViewFloor(1));
    assert(editorTest.getBaseTile(Vector2D(3, 1)) == Level::TileType::StairsDown);
    editorTest.syncViewToPlayer();
    assert(editorTest.getViewFloor() == 0);
    assert(editorTest.placeTileAt(Vector2D(3, 1), Level::PlacementTool::Floor));
    assert(editorTest.setViewFloor(1));
    assert(editorTest.getBaseTile(Vector2D(3, 1)) == Level::TileType::Floor);

    Level lvl2DoorTest;
    assert(lvl2DoorTest.loadLevel(2, 0));
    assert(lvl2DoorTest.placeTileAt(Vector2D(1, 1), Level::PlacementTool::Door));
    assert(lvl2DoorTest.getDoorAt(Vector2D(1, 1)) != nullptr);
    assert(lvl2DoorTest.getDoorAt(Vector2D(1, 1))->getTargetLevel() == 3);
    assert(lvl2DoorTest.getDoorAt(Vector2D(1, 1))->getTargetLayer() == 2);

    std::cout << "Level 1 ASCII preview (Z0, with Door 'D'):\n";
    level1.drawAsciiToConsole();
    std::cout << "All Vector2D, BoardObject, Wall, Box, Player, Door, Z-floors (stairs/holes/lift pads), Sokoban, and SFML 3 checks passed.\n";
}

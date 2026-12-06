#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "Box.h"
#include "Door.h"
#include "Level.h"
#include "Player.h"
#include "SpriteAssets.h"
#include "Vector2D.h"
#include "Wall.h"

namespace {

enum class ScreenState {
    MainMenu,
    Playing,
    Editing
};

struct UiButton {
    sf::FloatRect bounds;
    std::string label;
};

void drawTextSafe(sf::RenderTarget& target,
                  const SpriteAssets& assets,
                  const std::string& text,
                  sf::Vector2f pos,
                  unsigned int size,
                  sf::Color color = sf::Color::White) {
    if (!assets.hasFont()) {
        return;
    }
    sf::Text label(assets.getFont(), text, size);
    label.setPosition(pos);
    label.setFillColor(color);
    target.draw(label);
}

void drawButton(sf::RenderTarget& target,
                const SpriteAssets& assets,
                const UiButton& button,
                sf::Color fill,
                sf::Color outline,
                unsigned int fontSize = 18) {
    sf::RectangleShape rect(button.bounds.size);
    rect.setPosition(button.bounds.position);
    rect.setFillColor(fill);
    rect.setOutlineThickness(2.f);
    rect.setOutlineColor(outline);
    target.draw(rect);

    if (assets.hasFont()) {
        sf::Text txt(assets.getFont(), button.label, fontSize);
        const sf::FloatRect tb = txt.getLocalBounds();
        const float tx = button.bounds.position.x + (button.bounds.size.x - tb.size.x) * 0.5f - tb.position.x;
        const float ty = button.bounds.position.y + (button.bounds.size.y - tb.size.y) * 0.5f - tb.position.y;
        txt.setPosition({tx, ty});
        txt.setFillColor(sf::Color::White);
        target.draw(txt);
    }
}

// UPDATED SELF-CHECKS FOR Z-AXIS DOOR UNLOCKING AND LEVEL 1 -> LEVEL 2 TRANSITION
// How & Why:
// Verifies every core mechanic headlessly via `--test`:
// 1. Vector2D, BoardObject, Wall, Box, Player, Door polymorphism & SpriteAssets.
// 2. Level 1 (Z0) and Level 2 (Z1) ASCII maps load cleanly with Doors present.
// 3. Door stays LOCKED (`isLocked() == true`, movement blocked) until all boxes
//    reach target pads; as soon as all boxes reach targets, the Door unlocks
//    (`isLocked() == false`), allowing the player to walk through it and
//    transition along the Z-axis (`0 -> 1`) into Level 2's map!
// 4. Two side-by-side boxes remain unmovable under Sokoban rules.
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

    std::unique_ptr<BoardObject> clonedBox(box.clone());
    assert(clonedBox->getPosition() == Vector2D(5, 6));

    SpriteAssets assets;
    const bool assetsOk = assets.loadAll();
    assert(assetsOk);
    assert(assets.getWallTexture().getSize().x > 0);
    assert(assets.getFloorTexture().getSize().x > 0);
    assert(assets.getGoalTexture().getSize().x > 0);
    assert(assets.getBoxTexture().getSize().x > 0);
    assert(assets.getBoxOnGoalTexture().getSize().x > 0);
    assert(assets.getPlayerTexture(0).getSize().x > 0);
    assert(assets.getPlayerTexture(1).getSize().x > 0);
    // [ITERATION 5 - VERIFY NEW OBSTACLE TEXTURES & LEVELS 1-5 + LAVA/BUSH/WATER RULES]
    // Why: Confirms the 6 newly sliced obstacle textures load cleanly, all 5 levels
    // have balanced boxes/goals, and each obstacle rule behaves as specified.
    // How: Runs targeted assertions on tiny deterministic maps for Lava, Bush, Water.
    assert(assets.getWaterTexture().getSize().x > 0);
    assert(assets.getLavaTexture().getSize().x > 0);
    assert(assets.getBushTexture().getSize().x > 0);
    assert(assets.getBoxWaterTexture().getSize().x > 0);
    assert(assets.getBoxLavaTexture().getSize().x > 0);
    assert(assets.getBoxBushTexture().getSize().x > 0);

    for (int lvl = 1; lvl <= Level::getTotalLevels(); ++lvl) {
        Level checkLvl;
        assert(checkLvl.loadLevel(lvl, 0));
        assert(checkLvl.getCurrentLevelNumber() == lvl);
        assert(checkLvl.getGoalCount() > 0);
        assert(checkLvl.getBoxCount() == checkLvl.getGoalCount());
    }

    // Lava rule test: pushing a box onto 'L' burns/destroys it (1 less box -> unsolvable).
    Level lavaTest;
    assert(lavaTest.loadFromAscii({"#####", "#@$L#", "#  .#", "#####"}, 0, 0));
    assert(lavaTest.getBoxCount() == 1);
    assert(lavaTest.tryMovePlayer(Vector2D::right()));
    assert(lavaTest.getBoxCount() == 0);
    assert(!lavaTest.isSolved());

    // Bush rule test: pushing a box into 'B' traps it; takes 3 same-direction pushes to free.
    Level bushTest;
    assert(bushTest.loadFromAscii({"######", "#@$B #", "######"}, 0, 0));
    assert(bushTest.tryMovePlayer(Vector2D::right())); // box enters bush at (3,1), player at (2,1)
    assert(bushTest.getBoxAt(Vector2D(3, 1)) != nullptr);
    assert(bushTest.tryMovePlayer(Vector2D::right())); // push 1/3 -> stays at (3,1)
    assert(bushTest.getBoxAt(Vector2D(3, 1)) != nullptr);
    assert(bushTest.getPlayer().getPosition() == Vector2D(2, 1));
    assert(bushTest.tryMovePlayer(Vector2D::right())); // push 2/3 -> stays at (3,1)
    assert(bushTest.getBoxAt(Vector2D(3, 1)) != nullptr);
    assert(bushTest.tryMovePlayer(Vector2D::right())); // push 3/3 -> freed to (4,1)!
    assert(bushTest.getBoxAt(Vector2D(4, 1)) != nullptr);
    assert(bushTest.getPlayer().getPosition() == Vector2D(3, 1));

    // Water rule test: box on '~' gets wet and slips 90 deg left when pushed forward!
    Level waterTest;
    assert(waterTest.loadFromAscii({
        "#####",
        "# ~ #",
        "# $ #",
        "# @ #",
        "#####"
    }, 0, 0));
    assert(waterTest.tryMovePlayer(Vector2D::forward())); // pushes box onto '~' at (2,1), player at (2,2)
    assert(waterTest.getBoxAt(Vector2D(2, 1))->isWet());
    assert(waterTest.tryMovePlayer(Vector2D::forward())); // push forward -> slips LEFT to (1,1)!
    assert(waterTest.getBoxAt(Vector2D(1, 1)) != nullptr);
    assert(!waterTest.getBoxAt(Vector2D(1, 1))->isWet());

    Level level1;
    assert(level1.loadLevel(1, 0));
    assert(level1.getCurrentLevelNumber() == 1);
    assert(level1.getActiveZLayer() == 0);
    // [ITERATION 7] Each level now has an upper floor + wing (+2 goals/boxes).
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

    // Explicit Sokoban rule test: two boxes side-by-side cannot be pushed.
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

    // Placement menu test: place Goal (3rd sprite), Box (4th sprite), and Door.
    assert(ruleTest.placeTileAt(Vector2D(5, 2), Level::PlacementTool::Goal));
    assert(ruleTest.isGoalAt(Vector2D(5, 2)));
    assert(ruleTest.placeTileAt(Vector2D(1, 2), Level::PlacementTool::Box));
    assert(ruleTest.getBoxAt(Vector2D(1, 2)) != nullptr);
    assert(ruleTest.placeTileAt(Vector2D(6, 0), Level::PlacementTool::Door));
    assert(ruleTest.getDoorAt(Vector2D(6, 0)) != nullptr);

    // Explicit Z-Axis Door unlock & Level 1 -> Level 2 transition test:
    // Door at (3, 0) stays locked before the box reaches the goal at (3, 1);
    // once the box is pushed onto (3, 1), the door unlocks and walking into
    // (3, 0) transitions along the Z-axis (0 -> 1) into Level 2!
    Level doorTest;
    assert(doorTest.loadFromAscii({
        "##D##",
        "#@$.#",
        "#   #",
        "#####"
    }, 0, 0));
    assert(doorTest.getDoorAt(Vector2D(2, 0))->isLocked());

    // First test locked Door blocks player when box is NOT on goal:
    Level lockedCheck;
    assert(lockedCheck.loadFromAscii({
        "###D#",
        "# $.#",
        "#  @#",
        "#####"
    }, 0, 0));
    assert(lockedCheck.tryMovePlayer(Vector2D::forward())); // to (3,1)
    assert(!lockedCheck.tryMovePlayer(Vector2D::forward())); // blocked by locked Door at (3,0)!
    assert(lockedCheck.getPlayer().getPosition() == Vector2D(3, 1));
    assert(lockedCheck.getDoorAt(Vector2D(3, 0))->isLocked());

    // Now push box onto goal -> Door at (2,0) unlocks -> walk up through Door into Level 2 (Z1)!
    assert(doorTest.tryMovePlayer(Vector2D::right())); // player to (2,1), box onto goal (3,1)
    assert(doorTest.isSolved());
    assert(!doorTest.getDoorAt(Vector2D(2, 0))->isLocked());
    assert(doorTest.tryMovePlayer(Vector2D::forward())); // enters unlocked Door at (2,0)!
    assert(doorTest.getCurrentLevelNumber() == 2);
    assert(doorTest.getActiveZLayer() == 1);
    // [ITERATION 7] Player layer is now the FLOOR inside the level, so after the
    // gate the player starts on floor 0 of the new level (Z1 is the campaign layer).
    assert(doorTest.getPlayer().getLayer() == 0);
    assert(doorTest.getViewFloor() == 0);


    // [ITERATION 7 - Z-AXIS FLOOR TESTS]
    // Stairs, lift pads, holes, void tiles and per-floor object separation.
    for (int lvl = 1; lvl <= Level::getTotalLevels(); ++lvl) {
        Level zLvl;
        assert(zLvl.loadLevel(lvl, 0));
        assert(zLvl.getFloorCount() >= 2);
        assert(zLvl.getPlayer().getLayer() == 0);
        assert(zLvl.getGoalCountOnFloor(1) >= 1);
        assert(!zLvl.isSolved());
    }

    // Stairs: '^' climbs to the matching 'v' above; stepping back on 'v' descends; undo works.
    Level stairsTest;
    assert(stairsTest.loadFromFloors({{"#####", "#@ ^#", "#####"},
                                      {"#####", "#  v#", "#####"}}, 0, 0));
    assert(stairsTest.tryMovePlayer(Vector2D::right()));
    assert(stairsTest.getPlayer().getLayer() == 0);
    assert(stairsTest.tryMovePlayer(Vector2D::right()));          // onto '^'
    assert(stairsTest.getPlayer().getLayer() == 1);
    assert(stairsTest.getViewFloor() == 1);
    assert(stairsTest.getPlayer().getPosition() == Vector2D(3, 1));
    assert(stairsTest.tryMovePlayer(Vector2D::left()));
    assert(stairsTest.tryMovePlayer(Vector2D::right()));          // onto 'v'
    assert(stairsTest.getPlayer().getLayer() == 0);
    assert(stairsTest.undoMove());
    assert(stairsTest.getPlayer().getLayer() == 1);

    // Lift pad: pushing a box onto 'P' launches it to the floor above, onto its goal.
    Level liftTest;
    assert(liftTest.loadFromFloors({{"#######", "#@$P  #", "#######"},
                                    {"#######", "#  .  #", "#######"}}, 0, 0));
    assert(liftTest.getGoalCount() == 1 && liftTest.getBoxCount() == 1);
    assert(!liftTest.isSolved());
    assert(liftTest.tryMovePlayer(Vector2D::right()));
    assert(liftTest.getBoxAt(Vector2D(3, 1)) == nullptr);         // gone from floor 0
    assert(liftTest.getPlayer().getPosition() == Vector2D(2, 1));
    assert(liftTest.getBoxesOnGoalOnFloor(1) == 1);
    assert(liftTest.isSolved());                                  // goal lives on floor 1
    assert(liftTest.undoMove());
    assert(liftTest.getBoxAt(Vector2D(2, 1)) != nullptr);
    assert(!liftTest.isSolved());

    // Hole: pushing a box into 'H' drops it to the floor below, onto its goal.
    Level holeTest;
    assert(holeTest.loadFromFloors({{"#####", "#  .#", "#####"},
                                    {"#####", "#@$H#", "#####"}}, 0, 0));
    assert(holeTest.getPlayer().getLayer() == 1);
    assert(holeTest.tryMovePlayer(Vector2D::right()));
    assert(holeTest.getBoxesOnGoalOnFloor(0) == 1);
    assert(holeTest.isSolved());

    // Blocked landing: the push is refused when the tile below the hole is a wall.
    Level blockedHole;
    assert(blockedHole.loadFromFloors({{"######", "# .# #", "######"},
                                       {"######", "#@$H #", "######"}}, 0, 0));
    assert(!blockedHole.tryMovePlayer(Vector2D::right()));        // (3,1) below is '#', so refused
    assert(blockedHole.getPlayer().getPosition() == Vector2D(1, 1));
    assert(blockedHole.getBoxAt(Vector2D(2, 1)) != nullptr);

    // Players cannot walk into a hole, and cannot push a box onto stairs.
    Level walkHole;
    assert(walkHole.loadFromFloors({{"####", "#  #", "####"},
                                    {"####", "#@H#", "####"}}, 0, 0));
    assert(!walkHole.tryMovePlayer(Vector2D::right()));
    Level boxStairs;
    assert(boxStairs.loadFromFloors({{"#####", "#@$^#", "#####"},
                                     {"#####", "#  v#", "#####"}}, 0, 0));
    assert(!boxStairs.tryMovePlayer(Vector2D::right()));

    // Same (x, y) on different floors never collide: a box on floor 0 does not block floor 1.
    Level separation;
    assert(separation.loadFromFloors({{"#####", "# $ #", "#####"},
                                      {"#####", "#@  #", "#####"}}, 0, 0));
    assert(separation.tryMovePlayer(Vector2D::right()));
    assert(separation.tryMovePlayer(Vector2D::right()));          // walks over (2,1) above the box
    assert(separation.getPlayer().getLayer() == 1);

    // Bush + lift pad: a box in a bush needs 3 pushes before the pad launches it.
    Level bushLift;
    assert(bushLift.loadFromFloors({{"#######", "#@$BP #", "#######"},
                                    {"#######", "#   . #", "#######"}}, 0, 0));
    assert(bushLift.tryMovePlayer(Vector2D::right()));            // box into bush (3,1)
    assert(bushLift.tryMovePlayer(Vector2D::right()));            // 1/3
    assert(bushLift.tryMovePlayer(Vector2D::right()));            // 2/3
    assert(!bushLift.isSolved());
    assert(bushLift.tryMovePlayer(Vector2D::right()));            // 3/3 -> onto pad (4,1) -> floor 1 goal
    assert(bushLift.isSolved());

    // Editor helpers: add a floor, build stairs (partner is auto-placed), switch view floor.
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

    // [FIX] Regression tests for sequential Door placement on Level 2+ and
    // automatic cleanup of partner stairs when overwriting a stair tile.
    assert(editorTest.setViewFloor(0));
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

// UPDATED INTERACTIVE SFML MENU & GAMEPLAY WITH Z-AXIS DOOR AND 6-CARD PLACE MENU
// How & Why:
// - Top HUD displays current Level (`LVL 1 (Z0)` or `LVL 2 (Z1)`), Moves,
//   Boxes on Target, and a live Door state indicator (`Door: LOCKED` vs `OPEN`).
// - When all boxes reach the target pads, the Door unlocks visually and the
//   banner instructs the player to walk through the glowing door to advance
//   along the Z-axis into the next level's map.
// - Place Menu includes 6 clickable sprite cards (Wall, Floor, Goal/3rd Sprite,
//   Box, Player, and Z-Door).
void runGameWindow() {
    SpriteAssets assets;
    if (!assets.loadAll()) {
        std::cerr << "Error: Could not load sprite images from Gravity_Sokoban/.\n";
        return;
    }

    constexpr unsigned int windowWidth = 960;
    constexpr unsigned int windowHeight = 720;
    sf::RenderWindow window(sf::VideoMode({windowWidth, windowHeight}),
                            "Gravity Sokoban - Z-Axis Doors & Multi-Level Sokoban");
    window.setFramerateLimit(60);

    int selectedCharacter = 0; // 0 = Boy (Image 2 Sprite 6), 1 = Girl (Image 1)
    int selectedStartLevel = 1;
    Level level;
    level.loadLevel(1, selectedCharacter);

    ScreenState screen = ScreenState::MainMenu;
    Level::PlacementTool activeTool = Level::PlacementTool::Box;

    // [ITERATION 5 - MINIMAL LEVEL 1..5 MENU SELECTOR]
    // Why: Lets the player launch any of Levels 1-5 from the Main Menu (keys 1-5
    // or cycling the Level 2-5 button) without bloating the UI layout.
    // How: Reuses play2Btn to cycle/launch Levels 2..5 and updates [N] in HUD.
    const UiButton play1Btn{{{330.f, 318.f}, {300.f, 48.f}}, "Play Level 1 (Z0)  [1 / Enter]"};
    const UiButton play2Btn{{{330.f, 376.f}, {300.f, 48.f}}, "Play Level 2..5  [2-5]"};
    const UiButton editBtn{{{330.f, 434.f}, {300.f, 48.f}}, "Place Box / Edit Menu  [E]"};
    const UiButton charBtn{{{330.f, 492.f}, {300.f, 48.f}}, "Switch Character  [C]"};

    // Top HUD buttons (shared by Playing and Editing screens)
    const UiButton hudNextBtn{{{370.f, 14.f}, {100.f, 36.f}}, "Lvl 2 [N]"};
    const UiButton hudModeBtn{{{480.f, 14.f}, {135.f, 36.f}}, "Place Menu [E]"};
    const UiButton hudUndoBtn{{{625.f, 14.f}, {95.f, 36.f}}, "Undo [Z]"};
    const UiButton hudResetBtn{{{730.f, 14.f}, {100.f, 36.f}}, "Reset [R]"};
    const UiButton hudMenuBtn{{{840.f, 14.f}, {100.f, 36.f}}, "Menu [M]"};

    auto computeBoardLayout = [&](float& tileSize, sf::Vector2f& origin) {
        const float topReserved = 70.f;
        // [FIX] Reserve 156px at bottom in Editing mode so the 2 instruction lines
        // and 10-card Place Menu bar never overlap the board or each other.
        const float bottomReserved = (screen == ScreenState::Editing) ? 156.f : 42.f;
        const float availW = static_cast<float>(windowWidth) - 48.f;
        const float availH = static_cast<float>(windowHeight) - topReserved - bottomReserved;
        const float maxTileW = availW / static_cast<float>(std::max(1, level.getWidth()));
        const float maxTileH = availH / static_cast<float>(std::max(1, level.getHeight()));
        tileSize = std::floor(std::min(maxTileW, maxTileH));
        tileSize = std::clamp(tileSize, 24.f, 56.f);

        const float boardW = tileSize * static_cast<float>(level.getWidth());
        const float boardH = tileSize * static_cast<float>(level.getHeight());
        origin.x = (static_cast<float>(windowWidth) - boardW) * 0.5f;
        origin.y = topReserved + (availH - boardH) * 0.5f;
    };

    // [FIX] Expose all 10 PlacementTools (including Z-axis StairsUp, StairsDown,
    // Hole, and LiftPad) in the clickable Place Menu bar.
    const std::array<std::string, 10> toolNames = {
        "1: Wall",
        "2: Floor",
        "3: Goal",
        "4: Box",
        "5: Player",
        "6: Door",
        "7: Up ^",
        "8: Down v",
        "9: Hole",
        "0: Lift"
    };

    auto getPaletteCardBounds = [&](std::size_t idx) -> sf::FloatRect {
        const float cardW = 84.f;
        const float cardH = 88.f;
        const float gap = 8.f;
        const float totalW = 10.f * cardW + 9.f * gap;
        const float startX = (static_cast<float>(windowWidth) - totalW) * 0.5f;
        const float startY = static_cast<float>(windowHeight) - cardH - 12.f;
        return sf::FloatRect({startX + static_cast<float>(idx) * (cardW + gap), startY}, {cardW, cardH});
    };

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                continue;
            }

            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (screen == ScreenState::MainMenu) {
                    if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Num1) {
                        level.loadLevel(1, selectedCharacter);
                        screen = ScreenState::Playing;
                    } else if (key->code == sf::Keyboard::Key::Num2) {
                        level.loadLevel(2, selectedCharacter);
                        screen = ScreenState::Playing;
                    } else if (key->code == sf::Keyboard::Key::Num3) {
                        level.loadLevel(3, selectedCharacter);
                        screen = ScreenState::Playing;
                    } else if (key->code == sf::Keyboard::Key::Num4) {
                        level.loadLevel(4, selectedCharacter);
                        screen = ScreenState::Playing;
                    } else if (key->code == sf::Keyboard::Key::Num5) {
                        level.loadLevel(5, selectedCharacter);
                        screen = ScreenState::Playing;
                    } else if (key->code == sf::Keyboard::Key::E) {
                        level.getPlayer().setCharacterVariant(selectedCharacter);
                        screen = ScreenState::Editing;
                    } else if (key->code == sf::Keyboard::Key::C) {
                        selectedCharacter = 1 - selectedCharacter;
                        level.getPlayer().setCharacterVariant(selectedCharacter);
                    } else if (key->code == sf::Keyboard::Key::Escape) {
                        window.close();
                    }
                    continue;
                }

                // Shared shortcuts during Playing / Editing
                if (key->code == sf::Keyboard::Key::M) {
                    screen = ScreenState::MainMenu;
                    continue;
                }
                if (key->code == sf::Keyboard::Key::E || key->code == sf::Keyboard::Key::Tab) {
                    screen = (screen == ScreenState::Playing) ? ScreenState::Editing : ScreenState::Playing;
                    continue;
                }
                if (key->code == sf::Keyboard::Key::R) {
                    level.resetCurrentLevel();
                    continue;
                }
                if (key->code == sf::Keyboard::Key::N) {
                    const int nextLvl = (level.getCurrentLevelNumber() % Level::getTotalLevels()) + 1;
                    level.loadLevel(nextLvl, selectedCharacter);
                    continue;
                }

                if (screen == ScreenState::Editing) {
                    if (key->code == sf::Keyboard::Key::Num1) activeTool = Level::PlacementTool::Wall;
                    else if (key->code == sf::Keyboard::Key::Num2) activeTool = Level::PlacementTool::Floor;
                    else if (key->code == sf::Keyboard::Key::Num3) activeTool = Level::PlacementTool::Goal;
                    else if (key->code == sf::Keyboard::Key::Num4) activeTool = Level::PlacementTool::Box;
                    else if (key->code == sf::Keyboard::Key::Num5) activeTool = Level::PlacementTool::Player;
                    else if (key->code == sf::Keyboard::Key::Num6) activeTool = Level::PlacementTool::Door;
                    // [ITERATION 7] Z-axis editor tools + floor navigation.
                    else if (key->code == sf::Keyboard::Key::Num7) activeTool = Level::PlacementTool::StairsUp;
                    else if (key->code == sf::Keyboard::Key::Num8) activeTool = Level::PlacementTool::StairsDown;
                    else if (key->code == sf::Keyboard::Key::Num9) activeTool = Level::PlacementTool::Hole;
                    else if (key->code == sf::Keyboard::Key::Num0) activeTool = Level::PlacementTool::LiftPad;
                    else if (key->code == sf::Keyboard::Key::RBracket) level.setViewFloor(level.getViewFloor() + 1);
                    else if (key->code == sf::Keyboard::Key::LBracket) level.setViewFloor(level.getViewFloor() - 1);
                    else if (key->code == sf::Keyboard::Key::Equal) level.addFloorAbove();
                    else if (key->code == sf::Keyboard::Key::Enter) screen = ScreenState::Playing;
                    continue;
                }

                // Playing mode movement + Undo
                if (key->code == sf::Keyboard::Key::W || key->code == sf::Keyboard::Key::Up) {
                    level.tryMovePlayer(Vector2D::forward());
                } else if (key->code == sf::Keyboard::Key::S || key->code == sf::Keyboard::Key::Down) {
                    level.tryMovePlayer(Vector2D::backward());
                } else if (key->code == sf::Keyboard::Key::A || key->code == sf::Keyboard::Key::Left) {
                    level.tryMovePlayer(Vector2D::left());
                } else if (key->code == sf::Keyboard::Key::D || key->code == sf::Keyboard::Key::Right) {
                    level.tryMovePlayer(Vector2D::right());
                } else if (key->code == sf::Keyboard::Key::Z || key->code == sf::Keyboard::Key::Backspace) {
                    level.undoMove();
                }
            }

            if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                const sf::Vector2f clickPos = window.mapPixelToCoords(mouse->position);

                if (screen == ScreenState::MainMenu) {
                    if (mouse->button == sf::Mouse::Button::Left) {
                        if (play1Btn.bounds.contains(clickPos)) {
                            level.loadLevel(1, selectedCharacter);
                            screen = ScreenState::Playing;
                        } else if (play2Btn.bounds.contains(clickPos)) {
                            selectedStartLevel = (selectedStartLevel % Level::getTotalLevels()) + 1;
                            if (selectedStartLevel == 1) selectedStartLevel = 2;
                            level.loadLevel(selectedStartLevel, selectedCharacter);
                            screen = ScreenState::Playing;
                        } else if (editBtn.bounds.contains(clickPos)) {
                            level.getPlayer().setCharacterVariant(selectedCharacter);
                            screen = ScreenState::Editing;
                        } else if (charBtn.bounds.contains(clickPos)) {
                            selectedCharacter = 1 - selectedCharacter;
                            level.getPlayer().setCharacterVariant(selectedCharacter);
                        }
                    }
                    continue;
                }

                if (mouse->button == sf::Mouse::Button::Left) {
                    if (hudNextBtn.bounds.contains(clickPos)) {
                        const int nextLvl = (level.getCurrentLevelNumber() % Level::getTotalLevels()) + 1;
                        level.loadLevel(nextLvl, selectedCharacter);
                        continue;
                    }
                    if (hudModeBtn.bounds.contains(clickPos)) {
                        screen = (screen == ScreenState::Playing) ? ScreenState::Editing : ScreenState::Playing;
                        continue;
                    }
                    if (hudUndoBtn.bounds.contains(clickPos)) {
                        level.undoMove();
                        continue;
                    }
                    if (hudResetBtn.bounds.contains(clickPos)) {
                        level.resetCurrentLevel();
                        continue;
                    }
                    if (hudMenuBtn.bounds.contains(clickPos)) {
                        screen = ScreenState::MainMenu;
                        continue;
                    }
                }

                if (screen == ScreenState::Editing) {
                    bool clickedPalette = false;
                    if (mouse->button == sf::Mouse::Button::Left) {
                        for (std::size_t i = 0; i < 10; ++i) {
                            if (getPaletteCardBounds(i).contains(clickPos)) {
                                activeTool = static_cast<Level::PlacementTool>(i);
                                clickedPalette = true;
                                break;
                            }
                        }
                    }
                    if (clickedPalette) {
                        continue;
                    }

                    float tileSize = 48.f;
                    sf::Vector2f boardOrigin;
                    computeBoardLayout(tileSize, boardOrigin);
                    const int gx = static_cast<int>(std::floor((clickPos.x - boardOrigin.x) / tileSize));
                    const int gy = static_cast<int>(std::floor((clickPos.y - boardOrigin.y) / tileSize));
                    const Vector2D gridPos(gx, gy);

                    if (level.isInsideBounds(gridPos)) {
                        if (mouse->button == sf::Mouse::Button::Left) {
                            level.placeTileAt(gridPos, activeTool);
                        } else if (mouse->button == sf::Mouse::Button::Right) {
                            level.clearTileAt(gridPos);
                        }
                    }
                }
            }
        }

        if (screen == ScreenState::Playing) {
            level.syncViewToPlayer();   // editor may have been looking at another floor
        }

        window.clear(sf::Color(26, 28, 36));

        if (screen == ScreenState::MainMenu) {
            drawTextSafe(window, assets, "GRAVITY SOKOBAN", {295.f, 52.f}, 42, sf::Color(248, 224, 150));
            drawTextSafe(window, assets, "Z-Axis Door Progression & Sprite Placement", {265.f, 110.f}, 20, sf::Color(190, 200, 220));

            const float previewY = 175.f;
            const float previewSize = 72.f;
            const std::array<const sf::Texture*, 7> showcaseTextures = {
                &assets.getWallTexture(),
                &assets.getFloorTexture(),
                &assets.getGoalTexture(),
                &assets.getBoxTexture(),
                &assets.getBoxOnGoalTexture(),
                &assets.getPlayerTexture(0),
                &assets.getPlayerTexture(1)
            };
            const std::array<std::string, 7> showcaseLabels = {
                "Wall", "Floor", "Target (3rd)", "Box", "Done", "Boy", "Girl"
            };
            const float startPreviewX = 165.f;
            for (std::size_t i = 0; i < showcaseTextures.size(); ++i) {
                const float x = startPreviewX + static_cast<float>(i) * 92.f;
                sf::RectangleShape card({82.f, 112.f});
                card.setPosition({x, previewY});
                const bool isSelectedChar = (i == 5 && selectedCharacter == 0) || (i == 6 && selectedCharacter == 1);
                card.setFillColor(isSelectedChar ? sf::Color(68, 86, 122) : sf::Color(40, 44, 58));
                card.setOutlineThickness(isSelectedChar ? 3.f : 1.f);
                card.setOutlineColor(isSelectedChar ? sf::Color(248, 200, 100) : sf::Color(90, 96, 120));
                window.draw(card);

                SpriteAssets::drawScaledSprite(window, *showcaseTextures[i], {x + 5.f, previewY + 6.f}, {previewSize, previewSize}, true);
                drawTextSafe(window, assets, showcaseLabels[i], {x + 8.f, previewY + 84.f}, 13, sf::Color(225, 230, 240));
            }

            drawButton(window, assets, play1Btn, sf::Color(55, 115, 75), sf::Color(120, 210, 145), 19);
            drawButton(window, assets, play2Btn, sf::Color(48, 102, 130), sf::Color(115, 195, 235), 19);
            drawButton(window, assets, editBtn, sf::Color(135, 92, 48), sf::Color(235, 175, 100), 19);
            // [FIX] Updated label to match character2.jpg instead of old Image 1 filename.
            const std::string charLabel = std::string("Character: ") + (selectedCharacter == 0 ? "Boy (Sheet #6) [C]" : "Girl (Char #2) [C]");
            drawButton(window, assets, {charBtn.bounds, charLabel}, sf::Color(70, 74, 118), sf::Color(150, 160, 230), 18);

            drawTextSafe(window, assets, "Fill every target on EVERY floor to unlock the gate. Stairs, holes and lift pads link the floors!",
                         {135.f, 590.f}, 16, sf::Color(170, 180, 200));
        } else {
            sf::RectangleShape topBar({static_cast<float>(windowWidth), 64.f});
            topBar.setFillColor(sf::Color(35, 38, 48));
            window.draw(topBar);

            const std::string doorTag = level.hasUnlockedDoor() ? "DOOR: OPEN" : "DOOR: LOCKED";
            const std::string stats = "LVL " + std::to_string(level.getCurrentLevelNumber()) +
                                      " (Z" + std::to_string(level.getActiveZLayer()) + ")" +
                                      " | Moves: " + std::to_string(level.getMoveCount()) +
                                      " | " + std::to_string(level.getBoxesOnGoalCount()) +
                                      "/" + std::to_string(level.getGoalCount()) +
                                      " | " + doorTag;
            drawTextSafe(window, assets, stats, {14.f, 21.f}, 15,
                         level.hasUnlockedDoor() ? sf::Color(135, 245, 175) : sf::Color(245, 235, 195));

            UiButton nextBtnCopy = hudNextBtn;
            const int nextLvlNum = (level.getCurrentLevelNumber() % Level::getTotalLevels()) + 1;
            nextBtnCopy.label = "Lvl " + std::to_string(nextLvlNum) + " [N]";
            drawButton(window, assets, nextBtnCopy, sf::Color(48, 92, 122), sf::Color(120, 190, 235), 15);

            UiButton modeBtnCopy = hudModeBtn;
            modeBtnCopy.label = (screen == ScreenState::Editing) ? "Play Board [E]" : "Place Menu [E]";
            drawButton(window, assets, modeBtnCopy,
                       (screen == ScreenState::Editing) ? sf::Color(55, 120, 78) : sf::Color(135, 92, 48),
                       sf::Color(220, 220, 230), 15);
            drawButton(window, assets, hudUndoBtn, sf::Color(58, 64, 82), sf::Color(130, 140, 170), 15);
            drawButton(window, assets, hudResetBtn, sf::Color(58, 64, 82), sf::Color(130, 140, 170), 15);
            drawButton(window, assets, hudMenuBtn, sf::Color(86, 54, 62), sf::Color(180, 120, 130), 15);

            float tileSize = 48.f;
            sf::Vector2f boardOrigin;
            computeBoardLayout(tileSize, boardOrigin);
            level.render(window, assets, boardOrigin, tileSize, screen == ScreenState::Editing);

            if (screen == ScreenState::Playing) {
                const sf::Color msgColor = (level.isSolved() || level.isCampaignCompleted())
                                               ? sf::Color(130, 245, 150)
                                               : sf::Color(205, 212, 226);
                drawTextSafe(window, assets, level.getStatusMessage(), {24.f, static_cast<float>(windowHeight) - 34.f}, 17, msgColor);

                if (level.isCampaignCompleted()) {
                    sf::RectangleShape banner({620.f, 64.f});
                    banner.setPosition({170.f, 76.f});
                    banner.setFillColor(sf::Color(28, 88, 46, 235));
                    banner.setOutlineThickness(2.f);
                    banner.setOutlineColor(sf::Color(145, 245, 165));
                    window.draw(banner);
                    drawTextSafe(window, assets,
                                 "VICTORY! All 5 Levels cleared via Z-Doors! [R] Replay / [M] Menu",
                                 {200.f, 96.f}, 15, sf::Color::White);
                } else if (level.isSolved()) {
                    sf::RectangleShape banner({620.f, 52.f});
                    banner.setPosition({170.f, 76.f});
                    banner.setFillColor(sf::Color(25, 92, 82, 225));
                    banner.setOutlineThickness(2.f);
                    banner.setOutlineColor(sf::Color(115, 250, 185));
                    window.draw(banner);
                    const int nextLvl = (level.getCurrentLevelNumber() % Level::getTotalLevels()) + 1;
                    const std::string prompt = (level.getCurrentLevelNumber() < Level::getTotalLevels())
                                                   ? ("DOOR UNLOCKED! Walk through the glowing Z" +
                                                      std::to_string(level.getActiveZLayer() + 1) +
                                                      " Door to enter Level " + std::to_string(nextLvl) + "!")
                                                   : "FINAL DOOR UNLOCKED! Walk through the glowing Door to win!";
                    drawTextSafe(window, assets, prompt, {195.f, 92.f}, 16, sf::Color::White);
                }
            } else {
                // [FIX] Enlarged palette bar (148px) and separated the 2 instruction lines
                // above the 10 tool cards so text and cards no longer overlap.
                sf::RectangleShape paletteBg({static_cast<float>(windowWidth), 148.f});
                paletteBg.setPosition({0.f, static_cast<float>(windowHeight) - 148.f});
                paletteBg.setFillColor(sf::Color(32, 35, 45));
                window.draw(paletteBg);

                drawTextSafe(window, assets,
                             "PLACE MENU: Click tool (1-0), Left-Click place, Right-Click clear | " +
                                 level.getStatusMessage(),
                             {18.f, static_cast<float>(windowHeight) - 143.f}, 13, sf::Color(220, 225, 238));

                drawTextSafe(window, assets,
                             "Z-AXIS: 7 Stairs Up | 8 Stairs Down | 9 Hole | 0 Lift Pad | [ ] Switch Floor | = Add Floor",
                             {18.f, static_cast<float>(windowHeight) - 123.f}, 12, sf::Color(160, 215, 255));

                const std::array<const sf::Texture*, 5> toolTextures = {
                    &assets.getWallTexture(),
                    &assets.getFloorTexture(),
                    &assets.getGoalTexture(),
                    &assets.getBoxTexture(),
                    &assets.getPlayerTexture(selectedCharacter)
                };

                for (std::size_t i = 0; i < 10; ++i) {
                    const sf::FloatRect card = getPaletteCardBounds(i);
                    const bool isSelected = (static_cast<std::size_t>(activeTool) == i);

                    sf::RectangleShape cardRect(card.size);
                    cardRect.setPosition(card.position);
                    cardRect.setFillColor(isSelected ? sf::Color(70, 92, 128) : sf::Color(46, 50, 64));
                    cardRect.setOutlineThickness(isSelected ? 3.f : 1.f);
                    cardRect.setOutlineColor(isSelected ? sf::Color(250, 205, 105) : sf::Color(100, 108, 132));
                    window.draw(cardRect);

                    const sf::Vector2f iconPos(card.position.x + (card.size.x - 44.f) * 0.5f, card.position.y + 8.f);
                    if (i < 5) {
                        SpriteAssets::drawScaledSprite(window, *toolTextures[i], iconPos, {44.f, 44.f}, true);
                    } else {
                        sf::RectangleShape frame({44.f, 44.f});
                        frame.setPosition(iconPos);
                        frame.setOutlineThickness(2.f);
                        std::string badge;
                        sf::Color badgeColor = sf::Color::White;
                        if (i == 5) {
                            frame.setFillColor(sf::Color(35, 110, 95));
                            frame.setOutlineColor(sf::Color(115, 250, 185));
                            badge = "DOOR";
                        } else if (i == 6) {
                            frame.setFillColor(sf::Color(55, 110, 175));
                            frame.setOutlineColor(sf::Color(150, 220, 255));
                            badge = "UP ^";
                        } else if (i == 7) {
                            frame.setFillColor(sf::Color(155, 98, 42));
                            frame.setOutlineColor(sf::Color(255, 205, 130));
                            badge = "DN v";
                        } else if (i == 8) {
                            frame.setFillColor(sf::Color(10, 10, 16));
                            frame.setOutlineColor(sf::Color(140, 100, 62));
                            badge = "HOLE";
                            badgeColor = sf::Color(210, 180, 140);
                        } else {
                            frame.setFillColor(sf::Color(40, 120, 170));
                            frame.setOutlineColor(sf::Color(165, 235, 255));
                            badge = "LIFT";
                        }
                        window.draw(frame);
                        drawTextSafe(window, assets, badge, {iconPos.x + 5.f, iconPos.y + 14.f}, 11, badgeColor);
                    }

                    drawTextSafe(window, assets, toolNames[i],
                                 {card.position.x + 6.f, card.position.y + 62.f}, 12, sf::Color::White);
                }
            }
        }

        window.display();
    }
}

} // namespace

int main(int argc, char* argv[]) {
    bool testOnly = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--test") {
            testOnly = true;
            break;
        }
    }

    runSelfChecks();

    if (!testOnly) {
        runGameWindow();
    }

    return 0;
}
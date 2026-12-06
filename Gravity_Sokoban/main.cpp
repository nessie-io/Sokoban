#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <string>

#include "Level.h"
#include "SpriteAssets.h"
#include "Tests.h"
#include "Vector2D.h"

namespace {

constexpr unsigned int WINDOW_W = 960;
constexpr unsigned int WINDOW_H = 720;

enum class ScreenState {
    MainMenu,
    Playing,
    Editing
};

struct UiButton {
    sf::FloatRect bounds;
    std::string label;
};

struct ToolBadge {
    const char* name;
    const char* badge;
    sf::Color fill;
    sf::Color outline;
    sf::Color textColor;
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

sf::FloatRect getCharCardBounds(int index) {
    const float cardW = 140.f;
    const float cardH = 145.f;
    const float gap = 36.f;
    const float startX = (static_cast<float>(WINDOW_W) - (2.f * cardW + gap)) * 0.5f;
    return sf::FloatRect({startX + static_cast<float>(index) * (cardW + gap), 160.f}, {cardW, cardH});
}

sf::FloatRect getPaletteCardBounds(std::size_t idx) {
    const float cardW = 84.f;
    const float cardH = 88.f;
    const float gap = 8.f;
    const float totalW = 10.f * cardW + 9.f * gap;
    const float startX = (static_cast<float>(WINDOW_W) - totalW) * 0.5f;
    const float startY = static_cast<float>(WINDOW_H) - cardH - 12.f;
    return sf::FloatRect({startX + static_cast<float>(idx) * (cardW + gap), startY}, {cardW, cardH});
}

void computeBoardLayout(const Level& level, ScreenState screen, float& tileSize, sf::Vector2f& origin) {
    const float topReserved = 70.f;
    const float bottomReserved = (screen == ScreenState::Editing) ? 156.f : 42.f;
    const float availW = static_cast<float>(WINDOW_W) - 48.f;
    const float availH = static_cast<float>(WINDOW_H) - topReserved - bottomReserved;
    const float maxTileW = availW / static_cast<float>(std::max(1, level.getWidth()));
    const float maxTileH = availH / static_cast<float>(std::max(1, level.getHeight()));
    tileSize = std::clamp(std::floor(std::min(maxTileW, maxTileH)), 24.f, 56.f);

    const float boardW = tileSize * static_cast<float>(level.getWidth());
    const float boardH = tileSize * static_cast<float>(level.getHeight());
    origin.x = (static_cast<float>(WINDOW_W) - boardW) * 0.5f;
    origin.y = topReserved + (availH - boardH) * 0.5f;
}

struct AppState {
    Level level;
    ScreenState screen = ScreenState::MainMenu;
    Level::PlacementTool activeTool = Level::PlacementTool::Box;
    int selectedCharacter = 0;
    int selectedStartLevel = 1;
};

void handleKeyPressed(const sf::Event::KeyPressed& key, sf::RenderWindow& window, AppState& app) {
    if (app.screen == ScreenState::MainMenu) {
        if (key.code == sf::Keyboard::Key::Enter || key.code == sf::Keyboard::Key::Num1) {
            app.level.loadLevel(1, app.selectedCharacter);
            app.screen = ScreenState::Playing;
        } else if (key.code >= sf::Keyboard::Key::Num2 && key.code <= sf::Keyboard::Key::Num5) {
            const int lvl = 2 + (static_cast<int>(key.code) - static_cast<int>(sf::Keyboard::Key::Num2));
            app.level.loadLevel(lvl, app.selectedCharacter);
            app.screen = ScreenState::Playing;
        } else if (key.code == sf::Keyboard::Key::E) {
            app.level.getPlayer().setCharacterVariant(app.selectedCharacter);
            app.screen = ScreenState::Editing;
        } else if (key.code == sf::Keyboard::Key::C) {
            app.selectedCharacter = 1 - app.selectedCharacter;
            app.level.getPlayer().setCharacterVariant(app.selectedCharacter);
        } else if (key.code == sf::Keyboard::Key::Escape) {
            window.close();
        }
        return;
    }

    if (key.code == sf::Keyboard::Key::M) {
        app.screen = ScreenState::MainMenu;
        return;
    }
    if (key.code == sf::Keyboard::Key::E || key.code == sf::Keyboard::Key::Tab) {
        app.screen = (app.screen == ScreenState::Playing) ? ScreenState::Editing : ScreenState::Playing;
        return;
    }
    if (key.code == sf::Keyboard::Key::R) {
        app.level.resetCurrentLevel();
        return;
    }
    if (key.code == sf::Keyboard::Key::N) {
        const int nextLvl = (app.level.getCurrentLevelNumber() % Level::getTotalLevels()) + 1;
        app.level.loadLevel(nextLvl, app.selectedCharacter);
        return;
    }

    if (app.screen == ScreenState::Editing) {
        if (key.code >= sf::Keyboard::Key::Num1 && key.code <= sf::Keyboard::Key::Num9) {
            app.activeTool = static_cast<Level::PlacementTool>(
                static_cast<int>(key.code) - static_cast<int>(sf::Keyboard::Key::Num1));
        } else if (key.code == sf::Keyboard::Key::Num0) {
            app.activeTool = Level::PlacementTool::LiftPad;
        } else if (key.code == sf::Keyboard::Key::RBracket) {
            app.level.setViewFloor(app.level.getViewFloor() + 1);
        } else if (key.code == sf::Keyboard::Key::LBracket) {
            app.level.setViewFloor(app.level.getViewFloor() - 1);
        } else if (key.code == sf::Keyboard::Key::Equal) {
            app.level.addFloorAbove();
        } else if (key.code == sf::Keyboard::Key::Enter) {
            app.screen = ScreenState::Playing;
        }
        return;
    }

    if (key.code == sf::Keyboard::Key::W || key.code == sf::Keyboard::Key::Up) {
        app.level.tryMovePlayer(Vector2D::forward());
    } else if (key.code == sf::Keyboard::Key::S || key.code == sf::Keyboard::Key::Down) {
        app.level.tryMovePlayer(Vector2D::backward());
    } else if (key.code == sf::Keyboard::Key::A || key.code == sf::Keyboard::Key::Left) {
        app.level.tryMovePlayer(Vector2D::left());
    } else if (key.code == sf::Keyboard::Key::D || key.code == sf::Keyboard::Key::Right) {
        app.level.tryMovePlayer(Vector2D::right());
    } else if (key.code == sf::Keyboard::Key::Z || key.code == sf::Keyboard::Key::Backspace) {
        app.level.undoMove();
    }
}

void drawMainMenu(sf::RenderTarget& target,
                  const SpriteAssets& assets,
                  const AppState& app,
                  const UiButton& play1Btn,
                  const UiButton& play2Btn,
                  const UiButton& editBtn,
                  const UiButton& charBtn) {
    drawTextSafe(target, assets, "GRAVITY SOKOBAN", {295.f, 44.f}, 42, sf::Color(248, 224, 150));
    drawTextSafe(target, assets, "Choose Your Character (click a card or press [C])",
                 {255.f, 114.f}, 19, sf::Color(190, 205, 230));

    // [SIMPLIFIED] Main menu shows only the Boy and Girl character cards to choose from.
    const std::array<std::string, 2> charNames = {"Boy", "Girl"};
    for (int i = 0; i < 2; ++i) {
        const sf::FloatRect cardBounds = getCharCardBounds(i);
        const bool isSelected = (app.selectedCharacter == i);
        sf::RectangleShape card(cardBounds.size);
        card.setPosition(cardBounds.position);
        card.setFillColor(isSelected ? sf::Color(68, 86, 122) : sf::Color(40, 44, 58));
        card.setOutlineThickness(isSelected ? 3.f : 1.f);
        card.setOutlineColor(isSelected ? sf::Color(248, 200, 100) : sf::Color(90, 96, 120));
        target.draw(card);

        SpriteAssets::drawScaledSprite(
            target,
            assets.getPlayerTexture(i),
            {cardBounds.position.x + 22.f, cardBounds.position.y + 12.f},
            {96.f, 96.f},
            true);

        const std::string caption = charNames[static_cast<std::size_t>(i)] + (isSelected ? "  [Selected]" : "");
        drawTextSafe(target, assets, caption,
                     {cardBounds.position.x + (isSelected ? 16.f : 52.f), cardBounds.position.y + 116.f},
                     14, isSelected ? sf::Color(250, 220, 130) : sf::Color(215, 222, 235));
    }

    drawButton(target, assets, play1Btn, sf::Color(55, 115, 75), sf::Color(120, 210, 145), 19);
    drawButton(target, assets, play2Btn, sf::Color(48, 102, 130), sf::Color(115, 195, 235), 19);
    drawButton(target, assets, editBtn, sf::Color(135, 92, 48), sf::Color(235, 175, 100), 19);
    const std::string charLabel = std::string("Character: ") + (app.selectedCharacter == 0 ? "Boy [C]" : "Girl [C]");
    drawButton(target, assets, {charBtn.bounds, charLabel}, sf::Color(70, 74, 118), sf::Color(150, 160, 230), 18);

    drawTextSafe(target, assets,
                 "Fill every target on EVERY floor to unlock the gate. Stairs, holes and lift pads link the floors!",
                 {135.f, 608.f}, 16, sf::Color(170, 180, 200));
}

void drawBoardView(sf::RenderTarget& target,
                   const SpriteAssets& assets,
                   const AppState& app,
                   const UiButton& hudNextBtn,
                   const UiButton& hudModeBtn,
                   const UiButton& hudUndoBtn,
                   const UiButton& hudResetBtn,
                   const UiButton& hudMenuBtn) {
    sf::RectangleShape topBar({static_cast<float>(WINDOW_W), 64.f});
    topBar.setFillColor(sf::Color(35, 38, 48));
    target.draw(topBar);

    const std::string doorTag = app.level.hasUnlockedDoor() ? "DOOR: OPEN" : "DOOR: LOCKED";
    const std::string stats = "LVL " + std::to_string(app.level.getCurrentLevelNumber()) +
                              " (Z" + std::to_string(app.level.getActiveZLayer()) + ")" +
                              " | Moves: " + std::to_string(app.level.getMoveCount()) +
                              " | " + std::to_string(app.level.getBoxesOnGoalCount()) +
                              "/" + std::to_string(app.level.getGoalCount()) +
                              " | " + doorTag;
    drawTextSafe(target, assets, stats, {14.f, 21.f}, 15,
                 app.level.hasUnlockedDoor() ? sf::Color(135, 245, 175) : sf::Color(245, 235, 195));

    UiButton nextBtnCopy = hudNextBtn;
    const int nextLvlNum = (app.level.getCurrentLevelNumber() % Level::getTotalLevels()) + 1;
    nextBtnCopy.label = "Lvl " + std::to_string(nextLvlNum) + " [N]";
    drawButton(target, assets, nextBtnCopy, sf::Color(48, 92, 122), sf::Color(120, 190, 235), 15);

    UiButton modeBtnCopy = hudModeBtn;
    modeBtnCopy.label = (app.screen == ScreenState::Editing) ? "Play Board [E]" : "Place Menu [E]";
    drawButton(target, assets, modeBtnCopy,
               (app.screen == ScreenState::Editing) ? sf::Color(55, 120, 78) : sf::Color(135, 92, 48),
               sf::Color(220, 220, 230), 15);
    drawButton(target, assets, hudUndoBtn, sf::Color(58, 64, 82), sf::Color(130, 140, 170), 15);
    drawButton(target, assets, hudResetBtn, sf::Color(58, 64, 82), sf::Color(130, 140, 170), 15);
    drawButton(target, assets, hudMenuBtn, sf::Color(86, 54, 62), sf::Color(180, 120, 130), 15);

    float tileSize = 48.f;
    sf::Vector2f boardOrigin;
    computeBoardLayout(app.level, app.screen, tileSize, boardOrigin);
    app.level.render(target, assets, boardOrigin, tileSize, app.screen == ScreenState::Editing);

    if (app.screen == ScreenState::Playing) {
        const sf::Color msgColor = (app.level.isSolved() || app.level.isCampaignCompleted())
                                       ? sf::Color(130, 245, 150)
                                       : sf::Color(205, 212, 226);
        drawTextSafe(target, assets, app.level.getStatusMessage(),
                     {24.f, static_cast<float>(WINDOW_H) - 34.f}, 17, msgColor);

        if (app.level.isCampaignCompleted() || app.level.isSolved()) {
            const bool won = app.level.isCampaignCompleted();
            sf::RectangleShape banner({620.f, won ? 64.f : 52.f});
            banner.setPosition({170.f, 76.f});
            banner.setFillColor(won ? sf::Color(28, 88, 46, 235) : sf::Color(25, 92, 82, 225));
            banner.setOutlineThickness(2.f);
            banner.setOutlineColor(won ? sf::Color(145, 245, 165) : sf::Color(115, 250, 185));
            target.draw(banner);

            const int nextLvl = (app.level.getCurrentLevelNumber() % Level::getTotalLevels()) + 1;
            const std::string prompt = won
                ? "VICTORY! All 5 Levels cleared via Z-Doors! [R] Replay / [M] Menu"
                : ((app.level.getCurrentLevelNumber() < Level::getTotalLevels())
                       ? ("DOOR UNLOCKED! Walk through the glowing Z" +
                          std::to_string(app.level.getActiveZLayer() + 1) +
                          " Door to enter Level " + std::to_string(nextLvl) + "!")
                       : "FINAL DOOR UNLOCKED! Walk through the glowing Door to win!");
            drawTextSafe(target, assets, prompt, {195.f, won ? 96.f : 92.f}, won ? 15 : 16, sf::Color::White);
        }
        return;
    }

    sf::RectangleShape paletteBg({static_cast<float>(WINDOW_W), 148.f});
    paletteBg.setPosition({0.f, static_cast<float>(WINDOW_H) - 148.f});
    paletteBg.setFillColor(sf::Color(32, 35, 45));
    target.draw(paletteBg);

    drawTextSafe(target, assets,
                 "PLACE MENU: Click tool (1-0), Left-Click place, Right-Click clear | " +
                     app.level.getStatusMessage(),
                 {18.f, static_cast<float>(WINDOW_H) - 143.f}, 13, sf::Color(220, 225, 238));
    drawTextSafe(target, assets,
                 "Z-AXIS: 7 Stairs Up | 8 Stairs Down | 9 Hole | 0 Lift Pad | [ ] Switch Floor | = Add Floor",
                 {18.f, static_cast<float>(WINDOW_H) - 123.f}, 12, sf::Color(160, 215, 255));

    const std::array<const sf::Texture*, 5> toolTextures = {
        &assets.getWallTexture(),
        &assets.getFloorTexture(),
        &assets.getGoalTexture(),
        &assets.getBoxTexture(),
        &assets.getPlayerTexture(app.selectedCharacter)
    };
    const std::array<ToolBadge, 10> tools = {{
        {"1: Wall",   "",     {}, {}, {}},
        {"2: Floor",  "",     {}, {}, {}},
        {"3: Goal",   "",     {}, {}, {}},
        {"4: Box",    "",     {}, {}, {}},
        {"5: Player", "",     {}, {}, {}},
        {"6: Door",   "DOOR", sf::Color(35, 110, 95),  sf::Color(115, 250, 185), sf::Color::White},
        {"7: Up ^",   "UP ^", sf::Color(55, 110, 175), sf::Color(150, 220, 255), sf::Color::White},
        {"8: Down v", "DN v", sf::Color(155, 98, 42),  sf::Color(255, 205, 130), sf::Color::White},
        {"9: Hole",   "HOLE", sf::Color(10, 10, 16),   sf::Color(140, 100, 62),  sf::Color(210, 180, 140)},
        {"0: Lift",   "LIFT", sf::Color(40, 120, 170), sf::Color(165, 235, 255), sf::Color::White}
    }};

    for (std::size_t i = 0; i < tools.size(); ++i) {
        const sf::FloatRect card = getPaletteCardBounds(i);
        const bool isSelected = (static_cast<std::size_t>(app.activeTool) == i);

        sf::RectangleShape cardRect(card.size);
        cardRect.setPosition(card.position);
        cardRect.setFillColor(isSelected ? sf::Color(70, 92, 128) : sf::Color(46, 50, 64));
        cardRect.setOutlineThickness(isSelected ? 3.f : 1.f);
        cardRect.setOutlineColor(isSelected ? sf::Color(250, 205, 105) : sf::Color(100, 108, 132));
        target.draw(cardRect);

        const sf::Vector2f iconPos(card.position.x + (card.size.x - 44.f) * 0.5f, card.position.y + 8.f);
        if (i < 5) {
            SpriteAssets::drawScaledSprite(target, *toolTextures[i], iconPos, {44.f, 44.f}, true);
        } else {
            sf::RectangleShape frame({44.f, 44.f});
            frame.setPosition(iconPos);
            frame.setFillColor(tools[i].fill);
            frame.setOutlineThickness(2.f);
            frame.setOutlineColor(tools[i].outline);
            target.draw(frame);
            drawTextSafe(target, assets, tools[i].badge, {iconPos.x + 5.f, iconPos.y + 14.f}, 11, tools[i].textColor);
        }
        drawTextSafe(target, assets, tools[i].name, {card.position.x + 6.f, card.position.y + 62.f}, 12, sf::Color::White);
    }
}

void runGameWindow() {
    SpriteAssets assets;
    if (!assets.loadAll()) {
        std::cerr << "Error: Could not load sprite images from Gravity_Sokoban/sprites/.\n";
        return;
    }

    sf::RenderWindow window(sf::VideoMode({WINDOW_W, WINDOW_H}),
                            "Gravity Sokoban - Z-Axis Doors & Multi-Level Sokoban");
    window.setFramerateLimit(60);

    AppState app;
    app.level.loadLevel(1, app.selectedCharacter);

    const UiButton play1Btn{{{330.f, 332.f}, {300.f, 48.f}}, "Play Level 1 (Z0)  [1 / Enter]"};
    const UiButton play2Btn{{{330.f, 390.f}, {300.f, 48.f}}, "Play Level 2..5  [2-5]"};
    const UiButton editBtn{{{330.f, 448.f}, {300.f, 48.f}}, "Place Box / Edit Menu  [E]"};
    const UiButton charBtn{{{330.f, 506.f}, {300.f, 48.f}}, "Switch Character  [C]"};

    const UiButton hudNextBtn{{{370.f, 14.f}, {100.f, 36.f}}, "Lvl 2 [N]"};
    const UiButton hudModeBtn{{{480.f, 14.f}, {135.f, 36.f}}, "Place Menu [E]"};
    const UiButton hudUndoBtn{{{625.f, 14.f}, {95.f, 36.f}}, "Undo [Z]"};
    const UiButton hudResetBtn{{{730.f, 14.f}, {100.f, 36.f}}, "Reset [R]"};
    const UiButton hudMenuBtn{{{840.f, 14.f}, {100.f, 36.f}}, "Menu [M]"};

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                continue;
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                handleKeyPressed(*key, window, app);
                continue;
            }
            if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                const sf::Vector2f clickPos = window.mapPixelToCoords(mouse->position);

                if (app.screen == ScreenState::MainMenu && mouse->button == sf::Mouse::Button::Left) {
                    if (getCharCardBounds(0).contains(clickPos)) {
                        app.selectedCharacter = 0;
                        app.level.getPlayer().setCharacterVariant(0);
                    } else if (getCharCardBounds(1).contains(clickPos)) {
                        app.selectedCharacter = 1;
                        app.level.getPlayer().setCharacterVariant(1);
                    } else if (play1Btn.bounds.contains(clickPos)) {
                        app.level.loadLevel(1, app.selectedCharacter);
                        app.screen = ScreenState::Playing;
                    } else if (play2Btn.bounds.contains(clickPos)) {
                        app.selectedStartLevel = (app.selectedStartLevel % Level::getTotalLevels()) + 1;
                        if (app.selectedStartLevel == 1) app.selectedStartLevel = 2;
                        app.level.loadLevel(app.selectedStartLevel, app.selectedCharacter);
                        app.screen = ScreenState::Playing;
                    } else if (editBtn.bounds.contains(clickPos)) {
                        app.level.getPlayer().setCharacterVariant(app.selectedCharacter);
                        app.screen = ScreenState::Editing;
                    } else if (charBtn.bounds.contains(clickPos)) {
                        app.selectedCharacter = 1 - app.selectedCharacter;
                        app.level.getPlayer().setCharacterVariant(app.selectedCharacter);
                    }
                    continue;
                }

                if (mouse->button == sf::Mouse::Button::Left) {
                    if (hudNextBtn.bounds.contains(clickPos)) {
                        const int nextLvl = (app.level.getCurrentLevelNumber() % Level::getTotalLevels()) + 1;
                        app.level.loadLevel(nextLvl, app.selectedCharacter);
                        continue;
                    }
                    if (hudModeBtn.bounds.contains(clickPos)) {
                        app.screen = (app.screen == ScreenState::Playing) ? ScreenState::Editing : ScreenState::Playing;
                        continue;
                    }
                    if (hudUndoBtn.bounds.contains(clickPos)) { app.level.undoMove(); continue; }
                    if (hudResetBtn.bounds.contains(clickPos)) { app.level.resetCurrentLevel(); continue; }
                    if (hudMenuBtn.bounds.contains(clickPos)) { app.screen = ScreenState::MainMenu; continue; }
                }

                if (app.screen == ScreenState::Editing) {
                    bool clickedPalette = false;
                    if (mouse->button == sf::Mouse::Button::Left) {
                        for (std::size_t i = 0; i < 10; ++i) {
                            if (getPaletteCardBounds(i).contains(clickPos)) {
                                app.activeTool = static_cast<Level::PlacementTool>(i);
                                clickedPalette = true;
                                break;
                            }
                        }
                    }
                    if (clickedPalette) continue;

                    float tileSize = 48.f;
                    sf::Vector2f boardOrigin;
                    computeBoardLayout(app.level, app.screen, tileSize, boardOrigin);
                    const Vector2D gridPos(
                        static_cast<int>(std::floor((clickPos.x - boardOrigin.x) / tileSize)),
                        static_cast<int>(std::floor((clickPos.y - boardOrigin.y) / tileSize)));
                    if (app.level.isInsideBounds(gridPos)) {
                        if (mouse->button == sf::Mouse::Button::Left) {
                            app.level.placeTileAt(gridPos, app.activeTool);
                        } else if (mouse->button == sf::Mouse::Button::Right) {
                            app.level.clearTileAt(gridPos);
                        }
                    }
                }
            }
        }

        if (app.screen == ScreenState::Playing) {
            app.level.syncViewToPlayer();
        }

        window.clear(sf::Color(26, 28, 36));
        if (app.screen == ScreenState::MainMenu) {
            drawMainMenu(window, assets, app, play1Btn, play2Btn, editBtn, charBtn);
        } else {
            drawBoardView(window, assets, app, hudNextBtn, hudModeBtn, hudUndoBtn, hudResetBtn, hudMenuBtn);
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

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

#include "Level.h"
#include "SoundManager.h"
#include "SpriteAssets.h"
#include "Tests.h"
#include "Vector2D.h"

using namespace std;

// Author: Nisma and Farooq

namespace {

constexpr unsigned int WINDOW_W = 960;
constexpr unsigned int WINDOW_H = 720;

enum class ScreenState {
    MainMenu,
    Playing
};

// Author: Nisma
void drawTextSafe(sf::RenderTarget& target,
                  const SpriteAssets& assets,
                  const string& text,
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

// Author: Nisma
void drawButton(sf::RenderTarget& target,
                const SpriteAssets& assets,
                const sf::FloatRect& bounds,
                const string& label,
                sf::Color fill,
                sf::Color outline,
                unsigned int fontSize = 18) {
    sf::RectangleShape rect(bounds.size);
    rect.setPosition(bounds.position);
    rect.setFillColor(fill);
    rect.setOutlineThickness(2.f);
    rect.setOutlineColor(outline);
    target.draw(rect);

    if (assets.hasFont()) {
        sf::Text txt(assets.getFont(), label, fontSize);
        const sf::FloatRect tb = txt.getLocalBounds();
        const float tx = bounds.position.x + (bounds.size.x - tb.size.x) * 0.5f - tb.position.x;
        const float ty = bounds.position.y + (bounds.size.y - tb.size.y) * 0.5f - tb.position.y;
        txt.setPosition({tx, ty});
        txt.setFillColor(sf::Color::White);
        target.draw(txt);
    }
}

// Author: Farooq
sf::FloatRect getCharCardBounds(int index) {
    const float cardW = 140.f;
    const float cardH = 145.f;
    const float gap = 36.f;
    const float startX = (static_cast<float>(WINDOW_W) - (2.f * cardW + gap)) * 0.5f;
    return sf::FloatRect({startX + static_cast<float>(index) * (cardW + gap), 160.f}, {cardW, cardH});
}

void computeBoardLayout(const Level& level, float& tileSize, sf::Vector2f& origin) {
    const float topReserved = 70.f;
    const float bottomReserved = 42.f;
    const float availW = static_cast<float>(WINDOW_W) - 48.f;
    const float availH = static_cast<float>(WINDOW_H) - topReserved - bottomReserved;
    const float maxTileW = availW / static_cast<float>(max(1, level.getWidth()));
    const float maxTileH = availH / static_cast<float>(max(1, level.getHeight()));
    tileSize = clamp(floor(min(maxTileW, maxTileH)), 24.f, 56.f);

    const float boardW = tileSize * static_cast<float>(level.getWidth());
    const float boardH = tileSize * static_cast<float>(level.getHeight());
    origin.x = (static_cast<float>(WINDOW_W) - boardW) * 0.5f;
    origin.y = topReserved + (availH - boardH) * 0.5f;
}

// Author: Nisma
void playSoundForEvent(SoundManager& sounds, Level::SoundEvent event) {
    switch (event) {
        case Level::SoundEvent::GoalPlaced:
        case Level::SoundEvent::DoorUnlocked:
        case Level::SoundEvent::StairsUsed:
            sounds.playEffect(SoundManager::Effect::GoalChime);
            break;
        case Level::SoundEvent::DoorEntered:
            sounds.playEffect(SoundManager::Effect::Teleport);
            break;
        case Level::SoundEvent::HoleDrop:
            sounds.playEffect(SoundManager::Effect::HoleDrop);
            break;
        case Level::SoundEvent::LavaBurn:
            sounds.playEffect(SoundManager::Effect::Lava);
            break;
        case Level::SoundEvent::WaterSplash:
            sounds.playEffect(SoundManager::Effect::Water);
            break;
        case Level::SoundEvent::LiftPad:
            sounds.playEffect(SoundManager::Effect::LiftJump);
            break;
        case Level::SoundEvent::DoorLocked:
        case Level::SoundEvent::None:
        default:
            break;
    }
}

// Author: Farooq
void handleKeyPressed(const sf::Event::KeyPressed& key,
                      sf::RenderWindow& window,
                      Level& level,
                      ScreenState& screen,
                      int& selectedCharacter) {
    if (screen == ScreenState::MainMenu) {
        if (key.code == sf::Keyboard::Key::Enter || key.code == sf::Keyboard::Key::Num1) {
            level.loadLevel(1, selectedCharacter);
            screen = ScreenState::Playing;
        } else if (key.code >= sf::Keyboard::Key::Num2 && key.code <= sf::Keyboard::Key::Num5) {
            const int lvl = 2 + (static_cast<int>(key.code) - static_cast<int>(sf::Keyboard::Key::Num2));
            level.loadLevel(lvl, selectedCharacter);
            screen = ScreenState::Playing;
        } else if (key.code == sf::Keyboard::Key::C) {
            selectedCharacter = 1 - selectedCharacter;
            level.getPlayer().setCharacterVariant(selectedCharacter);
        } else if (key.code == sf::Keyboard::Key::Escape) {
            window.close();
        }
        return;
    }

    if (key.code == sf::Keyboard::Key::M) {
        screen = ScreenState::MainMenu;
        return;
    }
    if (key.code == sf::Keyboard::Key::R) {
        level.resetCurrentLevel();
        return;
    }
    if (key.code == sf::Keyboard::Key::N) {
        const int nextLvl = (level.getCurrentLevelNumber() % Level::getTotalLevels()) + 1;
        level.loadLevel(nextLvl, selectedCharacter);
        return;
    }

    if (key.code == sf::Keyboard::Key::W || key.code == sf::Keyboard::Key::Up) {
        level.tryMovePlayer(Vector2D::forward());
    } else if (key.code == sf::Keyboard::Key::S || key.code == sf::Keyboard::Key::Down) {
        level.tryMovePlayer(Vector2D::backward());
    } else if (key.code == sf::Keyboard::Key::A || key.code == sf::Keyboard::Key::Left) {
        level.tryMovePlayer(Vector2D::left());
    } else if (key.code == sf::Keyboard::Key::D || key.code == sf::Keyboard::Key::Right) {
        level.tryMovePlayer(Vector2D::right());
    } else if (key.code == sf::Keyboard::Key::Z || key.code == sf::Keyboard::Key::Backspace) {
        level.undoMove();
    }
}

// Author: Nisma
void drawMainMenu(sf::RenderTarget& target,
                  const SpriteAssets& assets,
                  int selectedCharacter,
                  const sf::FloatRect& play1Bounds,
                  const sf::FloatRect& play2Bounds,
                  const sf::FloatRect& charBounds) {
    drawTextSafe(target, assets, "GRAVITY SOKOBAN", {295.f, 44.f}, 42, sf::Color(248, 224, 150));
    drawTextSafe(target, assets, "Choose Your Character (click a card or press [C])",
                 {255.f, 114.f}, 19, sf::Color(190, 205, 230));

    const string charNames[2] = {"Boy", "Girl"};
    for (int i = 0; i < 2; ++i) {
        const sf::FloatRect cardBounds = getCharCardBounds(i);
        const bool isSelected = (selectedCharacter == i);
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

        const string caption = charNames[i] + (isSelected ? "  [Selected]" : "");
        drawTextSafe(target, assets, caption,
                     {cardBounds.position.x + (isSelected ? 16.f : 52.f), cardBounds.position.y + 116.f},
                     14, isSelected ? sf::Color(250, 220, 130) : sf::Color(215, 222, 235));
    }

    drawButton(target, assets, play1Bounds, "Play Level 1 (Z0)  [1 / Enter]",
               sf::Color(55, 115, 75), sf::Color(120, 210, 145), 19);
    drawButton(target, assets, play2Bounds, "Play Level 2..5  [2-5]",
               sf::Color(48, 102, 130), sf::Color(115, 195, 235), 19);
    const string charLabel = string("Character: ") + (selectedCharacter == 0 ? "Boy [C]" : "Girl [C]");
    drawButton(target, assets, charBounds, charLabel,
               sf::Color(70, 74, 118), sf::Color(150, 160, 230), 18);

    drawTextSafe(target, assets,
                 "Fill every target on EVERY floor to unlock the gate. Stairs, holes and lift pads link the floors!",
                 {135.f, 560.f}, 16, sf::Color(170, 180, 200));
}

// Author: Nisma
void drawBoardView(sf::RenderTarget& target,
                   const SpriteAssets& assets,
                   const Level& level,
                   const sf::FloatRect& hudNextBounds,
                   const sf::FloatRect& hudUndoBounds,
                   const sf::FloatRect& hudResetBounds,
                   const sf::FloatRect& hudMenuBounds) {
    sf::RectangleShape topBar({static_cast<float>(WINDOW_W), 64.f});
    topBar.setFillColor(sf::Color(35, 38, 48));
    target.draw(topBar);

    const string doorTag = level.hasUnlockedDoor() ? "DOOR: OPEN" : "DOOR: LOCKED";
    const string stats = "LVL " + to_string(level.getCurrentLevelNumber()) +
                              " (Z" + to_string(level.getActiveZLayer()) + ")" +
                              " | Moves: " + to_string(level.getMoveCount()) +
                              " | " + to_string(level.getBoxesOnGoalCount()) +
                              "/" + to_string(level.getGoalCount()) +
                              " | " + doorTag;
    drawTextSafe(target, assets, stats, {14.f, 21.f}, 15,
                 level.hasUnlockedDoor() ? sf::Color(135, 245, 175) : sf::Color(245, 235, 195));

    const int nextLvlNum = (level.getCurrentLevelNumber() % Level::getTotalLevels()) + 1;
    drawButton(target, assets, hudNextBounds, "Lvl " + to_string(nextLvlNum) + " [N]",
               sf::Color(48, 92, 122), sf::Color(120, 190, 235), 15);
    drawButton(target, assets, hudUndoBounds, "Undo [Z]",
               sf::Color(58, 64, 82), sf::Color(130, 140, 170), 15);
    drawButton(target, assets, hudResetBounds, "Reset [R]",
               sf::Color(58, 64, 82), sf::Color(130, 140, 170), 15);
    drawButton(target, assets, hudMenuBounds, "Menu [M]",
               sf::Color(86, 54, 62), sf::Color(180, 120, 130), 15);

    float tileSize = 48.f;
    sf::Vector2f boardOrigin;
    computeBoardLayout(level, tileSize, boardOrigin);
    level.render(target, assets, boardOrigin, tileSize);

    const sf::Color msgColor = (level.isSolved() || level.isCampaignCompleted())
                                   ? sf::Color(130, 245, 150)
                                   : sf::Color(205, 212, 226);
    drawTextSafe(target, assets, level.getStatusMessage(),
                 {24.f, static_cast<float>(WINDOW_H) - 34.f}, 17, msgColor);

    if (level.isCampaignCompleted() || level.isSolved()) {
        const bool won = level.isCampaignCompleted();
        sf::RectangleShape banner({620.f, won ? 64.f : 52.f});
        banner.setPosition({170.f, 76.f});
        banner.setFillColor(won ? sf::Color(28, 88, 46, 235) : sf::Color(25, 92, 82, 225));
        banner.setOutlineThickness(2.f);
        banner.setOutlineColor(won ? sf::Color(145, 245, 165) : sf::Color(115, 250, 185));
        target.draw(banner);

        const int nextLvl = (level.getCurrentLevelNumber() % Level::getTotalLevels()) + 1;
        const string prompt = won
            ? "VICTORY! All 5 Levels cleared via Z-Doors! [R] Replay / [M] Menu"
            : ((level.getCurrentLevelNumber() < Level::getTotalLevels())
                   ? ("DOOR UNLOCKED! Walk through the glowing Z" +
                      to_string(level.getActiveZLayer() + 1) +
                      " Door to enter Level " + to_string(nextLvl) + "!")
                   : "FINAL DOOR UNLOCKED! Walk through the glowing Door to win!");
        drawTextSafe(target, assets, prompt, {195.f, won ? 96.f : 92.f}, won ? 15 : 16, sf::Color::White);
    }
}

// Author: Farooq
void runGameWindow() {
    SpriteAssets assets;
    if (!assets.loadAll()) {
        cerr << "Error: Could not load sprite images from Gravity_Sokoban/sprites/.\n";
        return;
    }

    SoundManager sounds;
    sounds.loadAll();
    sounds.playMusic(SoundManager::MusicTrack::Base);

    sf::RenderWindow window(sf::VideoMode({WINDOW_W, WINDOW_H}),
                            "Gravity Sokoban - Z-Axis Doors & Multi-Level Sokoban");
    window.setFramerateLimit(60);

    Level level;
    ScreenState screen = ScreenState::MainMenu;
    int selectedCharacter = 0;
    int selectedStartLevel = 1;
    level.loadLevel(1, selectedCharacter);

    const sf::FloatRect play1Bounds({330.f, 336.f}, {300.f, 48.f});
    const sf::FloatRect play2Bounds({330.f, 398.f}, {300.f, 48.f});
    const sf::FloatRect charBounds({330.f, 460.f}, {300.f, 48.f});

    const sf::FloatRect hudNextBounds({515.f, 14.f}, {100.f, 36.f});
    const sf::FloatRect hudUndoBounds({625.f, 14.f}, {95.f, 36.f});
    const sf::FloatRect hudResetBounds({730.f, 14.f}, {100.f, 36.f});
    const sf::FloatRect hudMenuBounds({840.f, 14.f}, {100.f, 36.f});

    while (window.isOpen()) {
        while (const optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                continue;
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                handleKeyPressed(*key, window, level, screen, selectedCharacter);
                playSoundForEvent(sounds, level.consumeSoundEvent());
                continue;
            }
            if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouse->button != sf::Mouse::Button::Left) {
                    continue;
                }
                const sf::Vector2f clickPos = window.mapPixelToCoords(mouse->position);

                if (screen == ScreenState::MainMenu) {
                    if (getCharCardBounds(0).contains(clickPos)) {
                        selectedCharacter = 0;
                        level.getPlayer().setCharacterVariant(0);
                    } else if (getCharCardBounds(1).contains(clickPos)) {
                        selectedCharacter = 1;
                        level.getPlayer().setCharacterVariant(1);
                    } else if (play1Bounds.contains(clickPos)) {
                        level.loadLevel(1, selectedCharacter);
                        screen = ScreenState::Playing;
                    } else if (play2Bounds.contains(clickPos)) {
                        selectedStartLevel = (selectedStartLevel % Level::getTotalLevels()) + 1;
                        if (selectedStartLevel == 1) selectedStartLevel = 2;
                        level.loadLevel(selectedStartLevel, selectedCharacter);
                        screen = ScreenState::Playing;
                    } else if (charBounds.contains(clickPos)) {
                        selectedCharacter = 1 - selectedCharacter;
                        level.getPlayer().setCharacterVariant(selectedCharacter);
                    }
                    continue;
                }

                if (hudNextBounds.contains(clickPos)) {
                    const int nextLvl = (level.getCurrentLevelNumber() % Level::getTotalLevels()) + 1;
                    level.loadLevel(nextLvl, selectedCharacter);
                } else if (hudUndoBounds.contains(clickPos)) {
                    level.undoMove();
                } else if (hudResetBounds.contains(clickPos)) {
                    level.resetCurrentLevel();
                } else if (hudMenuBounds.contains(clickPos)) {
                    screen = ScreenState::MainMenu;
                }
            }
        }

        if (screen == ScreenState::Playing) {
            level.syncViewToPlayer();
            const SoundManager::MusicTrack track = (level.getViewFloor() > 0)
                                                       ? SoundManager::MusicTrack::UpperLayer
                                                       : SoundManager::MusicTrack::Base;
            sounds.playMusic(track);
        } else {
            sounds.playMusic(SoundManager::MusicTrack::Base);
        }

        window.clear(sf::Color(26, 28, 36));
        if (screen == ScreenState::MainMenu) {
            drawMainMenu(window, assets, selectedCharacter, play1Bounds, play2Bounds, charBounds);
        } else {
            drawBoardView(window, assets, level, hudNextBounds, hudUndoBounds, hudResetBounds, hudMenuBounds);
        }
        window.display();
    }
}

}

// Author: Farooq
int main(int argc, char* argv[]) {
    bool testOnly = false;
    for (int i = 1; i < argc; ++i) {
        if (string(argv[i]) == "--test") {
            testOnly = true;
            break;
        }
    }

    if (testOnly) {
        Tests::runSelfChecks();
        return 0;
    }
    runGameWindow();
    return 0;
}

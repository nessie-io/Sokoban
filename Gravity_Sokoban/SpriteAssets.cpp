#include "SpriteAssets.h"

#include <algorithm>
#include <iostream>

using namespace std;

// Author: Nisma
SpriteAssets::SpriteAssets() : loaded(false), fontLoaded(false) {}

bool SpriteAssets::loadTextureFile(sf::Texture& target, const string& filename) {
    const filesystem::path path = filesystem::path("Gravity_Sokoban") / "sprites" / filename;
    if (!target.loadFromFile(path)) {
        cerr << "Failed to load sprite: " << path << "\n";
        return false;
    }
    target.setSmooth(true);
    return true;
}

bool SpriteAssets::loadAll() {
    bool ok = true;
    if (!loadTextureFile(wallTexture,       "wall.png"))        ok = false;
    if (!loadTextureFile(floorTexture,      "floor.png"))       ok = false;
    if (!loadTextureFile(goalTexture,       "goal.png"))        ok = false;
    if (!loadTextureFile(boxTexture,        "box.png"))         ok = false;
    if (!loadTextureFile(boxOnGoalTexture,  "box_on_goal.png")) ok = false;
    if (!loadTextureFile(playerBoyTexture,  "player_boy.png"))  ok = false;
    if (!loadTextureFile(playerGirlTexture, "player_girl.png")) ok = false;
    if (!loadTextureFile(waterTexture,      "water.png"))       ok = false;
    if (!loadTextureFile(lavaTexture,       "lava.png"))        ok = false;
    if (!loadTextureFile(bushTexture,       "bush.png"))        ok = false;
    if (!loadTextureFile(boxWaterTexture,   "box_water.png"))   ok = false;
    if (!loadTextureFile(boxLavaTexture,    "box_lava.png"))    ok = false;
    if (!loadTextureFile(boxBushTexture,    "box_bush.png"))    ok = false;
    loaded = ok;

    const string fontCandidates[3] = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/consola.ttf"
    };
    fontLoaded = false;
    for (const auto& fp : fontCandidates) {
        if (filesystem::exists(fp) && uiFont.openFromFile(fp)) {
            fontLoaded = true;
            break;
        }
    }

    return loaded;
}

bool SpriteAssets::isLoaded() const { return loaded; }
bool SpriteAssets::hasFont() const { return fontLoaded; }

const sf::Texture& SpriteAssets::getWallTexture() const { return wallTexture; }
const sf::Texture& SpriteAssets::getFloorTexture() const { return floorTexture; }
const sf::Texture& SpriteAssets::getGoalTexture() const { return goalTexture; }
const sf::Texture& SpriteAssets::getBoxTexture() const { return boxTexture; }
const sf::Texture& SpriteAssets::getBoxOnGoalTexture() const { return boxOnGoalTexture; }
const sf::Texture& SpriteAssets::getPlayerTexture(int characterIndex) const {
    return (characterIndex == 1) ? playerGirlTexture : playerBoyTexture;
}
const sf::Texture& SpriteAssets::getWaterTexture() const { return waterTexture; }
const sf::Texture& SpriteAssets::getLavaTexture() const { return lavaTexture; }
const sf::Texture& SpriteAssets::getBushTexture() const { return bushTexture; }
const sf::Texture& SpriteAssets::getBoxWaterTexture() const { return boxWaterTexture; }
const sf::Texture& SpriteAssets::getBoxLavaTexture() const { return boxLavaTexture; }
const sf::Texture& SpriteAssets::getBoxBushTexture() const { return boxBushTexture; }
const sf::Font& SpriteAssets::getFont() const { return uiFont; }

void SpriteAssets::drawScaledSprite(sf::RenderTarget& target,
                                    const sf::Texture& texture,
                                    sf::Vector2f position,
                                    sf::Vector2f targetSize,
                                    bool preserveAspectRatio) {
    const sf::Vector2u texSize = texture.getSize();
    if (texSize.x == 0 || texSize.y == 0) {
        return;
    }

    sf::Sprite sprite(texture);
    float scaleX = targetSize.x / static_cast<float>(texSize.x);
    float scaleY = targetSize.y / static_cast<float>(texSize.y);

    if (preserveAspectRatio) {
        const float uniformScale = min(scaleX, scaleY);
        scaleX = uniformScale;
        scaleY = uniformScale;
        const float drawnW = static_cast<float>(texSize.x) * uniformScale;
        const float drawnH = static_cast<float>(texSize.y) * uniformScale;
        position.x += (targetSize.x - drawnW) * 0.5f;
        position.y += (targetSize.y - drawnH) * 0.5f;
    }

    sprite.setScale({scaleX, scaleY});
    sprite.setPosition(position);
    target.draw(sprite);
}

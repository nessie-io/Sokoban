#include "SpriteAssets.h"

#include <algorithm>
#include <array>
#include <iostream>

// [SIMPLIFIED] Loads clean transparent PNG sprites from Gravity_Sokoban/sprites/
// directly via sf::Texture::loadFromFile(), replacing runtime JPG slicing + BFS.
SpriteAssets::SpriteAssets() : loaded(false), fontLoaded(false) {}

std::filesystem::path SpriteAssets::resolveSpritePath(const std::string& filename) {
    const std::array<std::filesystem::path, 3> candidates = {
        std::filesystem::path("Gravity_Sokoban") / "sprites" / filename,
        std::filesystem::path("sprites") / filename,
        std::filesystem::path("..") / "Gravity_Sokoban" / "sprites" / filename
    };

    for (const auto& path : candidates) {
        if (std::filesystem::exists(path)) {
            return path;
        }
    }
    return candidates[0];
}

bool SpriteAssets::loadTextureFile(sf::Texture& target, const std::string& filename) {
    const std::filesystem::path path = resolveSpritePath(filename);
    if (!target.loadFromFile(path)) {
        std::cerr << "Failed to load sprite: " << path << "\n";
        return false;
    }
    target.setSmooth(true);
    return true;
}

bool SpriteAssets::loadAll() {
    bool ok = true;
    ok &= loadTextureFile(wallTexture,       "wall.png");
    ok &= loadTextureFile(floorTexture,      "floor.png");
    ok &= loadTextureFile(goalTexture,       "goal.png");
    ok &= loadTextureFile(boxTexture,        "box.png");
    ok &= loadTextureFile(boxOnGoalTexture,  "box_on_goal.png");
    ok &= loadTextureFile(playerBoyTexture,  "player_boy.png");
    ok &= loadTextureFile(playerGirlTexture, "player_girl.png");
    ok &= loadTextureFile(waterTexture,      "water.png");
    ok &= loadTextureFile(lavaTexture,       "lava.png");
    ok &= loadTextureFile(bushTexture,       "bush.png");
    ok &= loadTextureFile(boxWaterTexture,   "box_water.png");
    ok &= loadTextureFile(boxLavaTexture,    "box_lava.png");
    ok &= loadTextureFile(boxBushTexture,    "box_bush.png");
    loaded = ok;

    const std::array<std::string, 3> fontCandidates = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/consola.ttf"
    };
    fontLoaded = false;
    for (const auto& fp : fontCandidates) {
        if (std::filesystem::exists(fp) && uiFont.openFromFile(fp)) {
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
        const float uniformScale = std::min(scaleX, scaleY);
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

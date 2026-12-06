#include "SpriteAssets.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <queue>
#include <vector>

// ADDED SFML SPRITE SHEET SLICING AND TRANSPARENCY KEYING IMPLEMENTATION
// How & Why:
// 1. resolveAssetPath() searches common working directories ("Gravity_Sokoban/",
//    "./", "../Gravity_Sokoban/") so the binary finds the JPG files whether run
//    from the repository root, the source folder, or inside build/.
// 2. extractSpriteImage() copies the exact IntRect for each sprite out of the
//    master sheet. For non-square foreground sprites (boxes and characters),
//    a BFS flood-fill starts from all outer edge pixels and clears connected
//    near-white pixels (R,G,B > 235) to alpha=0. Flood-filling from the edges
//    rather than replacing every white pixel globally preserves white interior
//    details like hoodie drawstrings and eyes.
// 3. drawScaledSprite() scales any texture cleanly to fit a tile or menu button
//    using sf::Sprite (which requires a texture reference in SFML 3).

SpriteAssets::SpriteAssets() : loaded(false), fontLoaded(false) {}

std::filesystem::path SpriteAssets::resolveAssetPath(const std::string& filename) {
    const std::array<std::filesystem::path, 3> candidates = {
        std::filesystem::path("Gravity_Sokoban") / filename,
        std::filesystem::path(filename),
        std::filesystem::path("..") / "Gravity_Sokoban" / filename
    };

    for (const auto& path : candidates) {
        if (std::filesystem::exists(path)) {
            return path;
        }
    }
    return candidates[0];
}

sf::Image SpriteAssets::extractSpriteImage(const sf::Image& source,
                                           const sf::IntRect& region,
                                           bool removeWhiteBackground,
                                           bool stripWoodBorder) {
    const unsigned int width = static_cast<unsigned int>(region.size.x);
    const unsigned int height = static_cast<unsigned int>(region.size.y);
    const unsigned int startX = static_cast<unsigned int>(region.position.x);
    const unsigned int startY = static_cast<unsigned int>(region.position.y);

    sf::Image cropped({width, height}, sf::Color::Transparent);
    for (unsigned int y = 0; y < height; ++y) {
        for (unsigned int x = 0; x < width; ++x) {
            cropped.setPixel({x, y}, source.getPixel({startX + x, startY + y}));
        }
    }

    if (!removeWhiteBackground || width == 0 || height == 0) {
        return cropped;
    }

    // [FIX] Slightly wider neutral near-white check removes JPEG compression halos around
    // foreground sprites, and optional stripWoodBorder removes baked-in tan wood floor
    // frames from bushes.jpg and waterandlava.jpg without touching dark outlines or green/blue art.
    auto isRemovableBackground = [&](unsigned int x, unsigned int y) {
        const sf::Color c = cropped.getPixel({x, y});
        const int maxC = std::max({c.r, c.g, c.b});
        const int minC = std::min({c.r, c.g, c.b});
        if (c.r >= 224 && c.g >= 224 && c.b >= 224 && (maxC - minC) <= 24) {
            return true;
        }
        if (stripWoodBorder) {
            if (c.r >= 150 && c.g >= 95 && c.b >= 60 &&
                (static_cast<int>(c.r) - static_cast<int>(c.b)) >= 35 &&
                (static_cast<int>(c.r) - static_cast<int>(c.g)) >= 15) {
                return true;
            }
        }
        return false;
    };

    std::vector<std::uint8_t> visited(static_cast<std::size_t>(width) * height, 0);
    std::queue<sf::Vector2u> q;

    auto tryEnqueue = [&](unsigned int x, unsigned int y) {
        const std::size_t idx = static_cast<std::size_t>(y) * width + x;
        if (!visited[idx] && isRemovableBackground(x, y)) {
            visited[idx] = 1;
            q.push({x, y});
        }
    };

    for (unsigned int x = 0; x < width; ++x) {
        tryEnqueue(x, 0);
        tryEnqueue(x, height - 1);
    }
    for (unsigned int y = 0; y < height; ++y) {
        tryEnqueue(0, y);
        tryEnqueue(width - 1, y);
    }

    while (!q.empty()) {
        const sf::Vector2u cur = q.front();
        q.pop();
        cropped.setPixel(cur, sf::Color::Transparent);

        if (cur.x > 0) tryEnqueue(cur.x - 1, cur.y);
        if (cur.x + 1 < width) tryEnqueue(cur.x + 1, cur.y);
        if (cur.y > 0) tryEnqueue(cur.x, cur.y - 1);
        if (cur.y + 1 < height) tryEnqueue(cur.x, cur.y + 1);
    }

    return cropped;
}

bool SpriteAssets::loadTextureFromRegion(sf::Texture& target,
                                         const sf::Image& source,
                                         const sf::IntRect& region,
                                         bool removeWhiteBackground,
                                         bool stripWoodBorder) {
    const sf::Image cropped = extractSpriteImage(source, region, removeWhiteBackground, stripWoodBorder);
    if (!target.loadFromImage(cropped)) {
        return false;
    }
    target.setSmooth(true);
    return true;
}

bool SpriteAssets::loadAll() {
    // [FIX] Updated asset filenames from deleted Gemini_Generated_Image_*.jpg files
    // to the renamed JPG files in Gravity_Sokoban/ (spriteset1.jpg, character2.jpg,
    // spriteset2.jpg, waterandlava.jpg, bushes.jpg).
    const std::filesystem::path sheetPath =
        resolveAssetPath("spriteset1.jpg");
    sf::Image sheetImage;
    if (!sheetImage.loadFromFile(sheetPath)) {
        std::cerr << "Failed to load sprite sheet: " << sheetPath << "\n";
        loaded = false;
        return false;
    }

    // Load the alternate girl character sprite (character2.jpg).
    const std::filesystem::path girlPath =
        resolveAssetPath("character2.jpg");
    sf::Image girlImage;
    if (!girlImage.loadFromFile(girlPath)) {
        std::cerr << "Failed to load girl sprite image: " << girlPath << "\n";
        loaded = false;
        return false;
    }

    // Load Water, Lava, and Bush obstacle sprite sheets.
    sf::Image hazardSheetImage;
    sf::Image boxHazardImage;
    sf::Image bushSheetImage;
    if (!hazardSheetImage.loadFromFile(resolveAssetPath("spriteset2.jpg")) ||
        !boxHazardImage.loadFromFile(resolveAssetPath("waterandlava.jpg")) ||
        !bushSheetImage.loadFromFile(resolveAssetPath("bushes.jpg"))) {
        std::cerr << "Failed to load obstacle sprite sheets from Gravity_Sokoban/.\n";
        loaded = false;
        return false;
    }

    // [FIX] Trim 3px off full-tile crops (wall, floor, goal, water, lava) to remove
    // white/grey JPEG border seams, and pass stripWoodBorder=true for boxWater, bush,
    // and boxBush so baked-in dark-brown wood frames become transparent.
    bool ok = true;
    ok &= loadTextureFromRegion(wallTexture,       sheetImage, sf::IntRect({129, 570},  {408, 396}), false);
    ok &= loadTextureFromRegion(floorTexture,      sheetImage, sf::IntRect({588, 570},  {407, 396}), false);
    ok &= loadTextureFromRegion(goalTexture,       sheetImage, sf::IntRect({1046, 570}, {408, 396}), false);
    ok &= loadTextureFromRegion(boxTexture,        sheetImage, sf::IntRect({1502, 567}, {391, 402}), true);
    ok &= loadTextureFromRegion(boxOnGoalTexture,  sheetImage, sf::IntRect({1937, 567}, {378, 402}), true);
    ok &= loadTextureFromRegion(playerBoyTexture,  sheetImage, sf::IntRect({2359, 578}, {252, 391}), true);
    ok &= loadTextureFromRegion(playerGirlTexture, girlImage,  sf::IntRect({1146, 406}, {540, 713}), true);

    ok &= loadTextureFromRegion(waterTexture,    hazardSheetImage, sf::IntRect({1402, 570}, {382, 397}), false);
    ok &= loadTextureFromRegion(lavaTexture,     hazardSheetImage, sf::IntRect({1837, 570}, {380, 397}), false);
    ok &= loadTextureFromRegion(boxWaterTexture, boxHazardImage,   sf::IntRect({413, 383},  {734, 804}), true, true);
    ok &= loadTextureFromRegion(boxLavaTexture,  boxHazardImage,   sf::IntRect({1582, 257}, {757, 930}), true);
    ok &= loadTextureFromRegion(bushTexture,     bushSheetImage,   sf::IntRect({229, 280},  {1021, 1022}), true, true);
    ok &= loadTextureFromRegion(boxBushTexture,  bushSheetImage,   sf::IntRect({1502, 280}, {1021, 1022}), true, true);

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

bool SpriteAssets::isLoaded() const {
    return loaded;
}

bool SpriteAssets::hasFont() const {
    return fontLoaded;
}

const sf::Texture& SpriteAssets::getWallTexture() const {
    return wallTexture;
}

const sf::Texture& SpriteAssets::getFloorTexture() const {
    return floorTexture;
}

const sf::Texture& SpriteAssets::getGoalTexture() const {
    return goalTexture;
}

const sf::Texture& SpriteAssets::getBoxTexture() const {
    return boxTexture;
}

const sf::Texture& SpriteAssets::getBoxOnGoalTexture() const {
    return boxOnGoalTexture;
}

const sf::Texture& SpriteAssets::getPlayerTexture(int characterIndex) const {
    return (characterIndex == 1) ? playerGirlTexture : playerBoyTexture;
}

const sf::Texture& SpriteAssets::getWaterTexture() const { return waterTexture; }
const sf::Texture& SpriteAssets::getLavaTexture() const { return lavaTexture; }
const sf::Texture& SpriteAssets::getBushTexture() const { return bushTexture; }
const sf::Texture& SpriteAssets::getBoxWaterTexture() const { return boxWaterTexture; }
const sf::Texture& SpriteAssets::getBoxLavaTexture() const { return boxLavaTexture; }
const sf::Texture& SpriteAssets::getBoxBushTexture() const { return boxBushTexture; }

const sf::Font& SpriteAssets::getFont() const {
    return uiFont;
}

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

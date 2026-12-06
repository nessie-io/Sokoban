#ifndef SPRITE_ASSETS_H
#define SPRITE_ASSETS_H

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>

// [SIMPLIFIED] Loads pre-extracted transparent PNG sprites directly instead of
// slicing and flood-filling JPG sheets on every startup.
class SpriteAssets {
private:
    sf::Texture wallTexture;
    sf::Texture floorTexture;
    sf::Texture goalTexture;
    sf::Texture boxTexture;
    sf::Texture boxOnGoalTexture;
    sf::Texture playerBoyTexture;
    sf::Texture playerGirlTexture;
    sf::Texture waterTexture;
    sf::Texture lavaTexture;
    sf::Texture bushTexture;
    sf::Texture boxWaterTexture;
    sf::Texture boxLavaTexture;
    sf::Texture boxBushTexture;
    sf::Font uiFont;
    bool loaded;
    bool fontLoaded;

    static std::filesystem::path resolveSpritePath(const std::string& filename);
    static bool loadTextureFile(sf::Texture& target, const std::string& filename);

public:
    SpriteAssets();

    bool loadAll();
    bool isLoaded() const;
    bool hasFont() const;

    const sf::Texture& getWallTexture() const;
    const sf::Texture& getFloorTexture() const;
    const sf::Texture& getGoalTexture() const;
    const sf::Texture& getBoxTexture() const;
    const sf::Texture& getBoxOnGoalTexture() const;
    const sf::Texture& getPlayerTexture(int characterIndex) const;
    const sf::Texture& getWaterTexture() const;
    const sf::Texture& getLavaTexture() const;
    const sf::Texture& getBushTexture() const;
    const sf::Texture& getBoxWaterTexture() const;
    const sf::Texture& getBoxLavaTexture() const;
    const sf::Texture& getBoxBushTexture() const;
    const sf::Font& getFont() const;

    static void drawScaledSprite(sf::RenderTarget& target,
                                 const sf::Texture& texture,
                                 sf::Vector2f position,
                                 sf::Vector2f targetSize,
                                 bool preserveAspectRatio = false);
};

#endif

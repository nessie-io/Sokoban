#ifndef SPRITE_ASSETS_H
#define SPRITE_ASSETS_H

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>

// ADDED SPRITE ASSETS MANAGER FOR LOADING AND SLICING USER-PROVIDED IMAGES
// Why: The user provided a 6-sprite horizontal sprite sheet (.jpg) and a second
// character image (.jpg) on white backgrounds. SFML cannot directly remove white
// JPEG backgrounds with a single texture load, so this class loads the source
// images into sf::Image, crops each sprite by its exact pixel bounding box,
// strips connected white border pixels into transparent alpha for overlays
// (boxes and characters), and uploads each sprite into its own sf::Texture.
class SpriteAssets {
private:
    sf::Texture wallTexture;
    sf::Texture floorTexture;
    sf::Texture goalTexture;
    sf::Texture boxTexture;
    sf::Texture boxOnGoalTexture;
    sf::Texture playerBoyTexture;
    sf::Texture playerGirlTexture;
    // [ITERATION 5 - OBSTACLE SPRITES]
    // Why: Adds textures for Water, Lava, Bush tiles and their matching box
    // interaction states (wet box, burning box, bush-tangled box).
    // How: Cropped from the 3 newly added JPG sprite sheets via loadTextureFromRegion().
    sf::Texture waterTexture;
    sf::Texture lavaTexture;
    sf::Texture bushTexture;
    sf::Texture boxWaterTexture;
    sf::Texture boxLavaTexture;
    sf::Texture boxBushTexture;
    sf::Font uiFont;
    bool loaded;
    bool fontLoaded;

    static std::filesystem::path resolveAssetPath(const std::string& filename);
    // [FIX] Added optional stripWoodBorder flag so overlay sprites (bushes, wet crate)
    // can remove baked-in brown wood floor borders in addition to white JPEG margins.
    static sf::Image extractSpriteImage(const sf::Image& source,
                                        const sf::IntRect& region,
                                        bool removeWhiteBackground,
                                        bool stripWoodBorder = false);
    static bool loadTextureFromRegion(sf::Texture& target,
                                      const sf::Image& source,
                                      const sf::IntRect& region,
                                      bool removeWhiteBackground,
                                      bool stripWoodBorder = false);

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

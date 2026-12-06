#ifndef BOX_H
#define BOX_H

#include "BoardObject.h"
#include <string>

// Movable, solid box placed on the board.
class Box : public BoardObject {
private:
    std::string materialType;
    int weight;
    // [ITERATION 5 - OBSTACLE STATE ON BOX]
    // Why: Tracks per-box Lava destruction (`burned`), Water slip state (`wet`),
    // and Bush 3-push escape progress (`bushPushCount`, `bushPushDir`).
    // How: Minimal state fields updated during Level::tryPushBox() and rendered
    // using the corresponding obstacle crate textures.
    bool burned;
    bool wet;
    int bushPushCount;
    Vector2D bushPushDir;

public:
    Box();
    Box(const Vector2D& pos, int layer, const std::string& materialType = "wood", int weight = 1);

    const std::string& getMaterialType() const;
    int getWeight() const;
    void setMaterialType(const std::string& newMaterialType);
    void setWeight(int newWeight);

    bool isBurned() const;
    void setBurned(bool isBurnedNow);
    bool isWet() const;
    void setWet(bool isWetNow);
    int getBushPushCount() const;
    const Vector2D& getBushPushDir() const;
    void setBushState(int count, const Vector2D& dir);
    int recordBushPush(const Vector2D& dir);
    void resetBushProgress();

    void draw() const override;
    void update(Level& level) override;
    void OnInteract(Player& player, Level& level) override;
    BoardObject* clone() const override;
};

#endif

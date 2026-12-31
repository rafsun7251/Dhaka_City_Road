#ifndef DHAKA_CITY_ROAD_HATIRJHEEL_H
#define DHAKA_CITY_ROAD_HATIRJHEEL_H

namespace hatirjheel {

constexpr int width = 1280;
constexpr int height = 720;

struct SceneState {
    bool night = false;
    bool rain = false;
    float speedMultiplier = 1.0f;
    float trafficPhase = 0.12f;
    float boatPhase = 0.20f;
    float walkPhase = 0.24f;
    float rainPhase = 0.0f;
};

void adjustSpeed(SceneState& state, float change);
void update(SceneState& state, float elapsedSeconds);

// Draws into the current viewport and restores the OpenGL state it changes.
void draw(const SceneState& state);

}  // namespace hatirjheel

#endif

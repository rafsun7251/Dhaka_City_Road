#ifndef DHAKA_CITY_ROAD_GULSHAN_H
#define DHAKA_CITY_ROAD_GULSHAN_H

namespace gulshan {

constexpr int width = 1280;
constexpr int height = 720;

struct SceneState {
    bool night = false;
    bool rain = false;
    float speedMultiplier = 1.0f;
    float trafficPhase = 0.10f;
    float rainPhase = 0.0f;
};

void draw(const SceneState& state);
void update(SceneState& state, float elapsedSeconds);
void adjustSpeed(SceneState& state, float change);

}  // namespace gulshan

#endif

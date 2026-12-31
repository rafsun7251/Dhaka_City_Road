#include "hatirjheel.h"

#include <GL/glut.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>

namespace hatirjheel {
namespace {

constexpr float pi = 3.14159265359f;

struct Point {
    float x;
    float y;
};

struct Color {
    float r;
    float g;
    float b;
};

Color rgb(int r, int g, int b) {
    return {r / 255.0f, g / 255.0f, b / 255.0f};
}

Color mix(Color a, Color b, float t) {
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}

Color shade(const SceneState& state, Color day, Color night) {
    Color base = state.night ? night : day;
    return state.rain ? mix(base, rgb(79, 94, 111), 0.26f) : base;
}

float wrap(float phase) {
    return phase - std::floor(phase);
}

float variation(int index) {
    return wrap(std::sin(index * 17.14159f + 2.24f) * 1191.183f);
}

void color(Color c, float alpha = 1.0f) {
    glColor4f(c.r, c.g, c.b, alpha);
}

void vertex(Point point) {
    glVertex2f(point.x, point.y);
}

void polygon(Color fill, std::initializer_list<Point> points, float alpha = 1.0f) {
    color(fill, alpha);
    glBegin(GL_TRIANGLE_FAN);
    for (Point point : points) {
        vertex(point);
    }
    glEnd();
}

void rectangle(float x, float y, float w, float h, Color fill, float alpha = 1.0f) {
    polygon(fill, {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}}, alpha);
}

void gradient(float y0, float y1, Color bottom, Color top) {
    glBegin(GL_QUADS);
    color(bottom);
    vertex({0.0f, y0});
    vertex({static_cast<float>(width), y0});
    color(top);
    vertex({static_cast<float>(width), y1});
    vertex({0.0f, y1});
    glEnd();
}

void ellipse(Point center, float rx, float ry, Color fill, float alpha = 1.0f) {
    constexpr int segments = 28;
    color(fill, alpha);
    glBegin(GL_TRIANGLE_FAN);
    vertex(center);
    for (int i = 0; i <= segments; ++i) {
        const float angle = i * 2.0f * pi / segments;
        vertex({center.x + std::cos(angle) * rx, center.y + std::sin(angle) * ry});
    }
    glEnd();
}

// A tapered strip gives each beam a consistent thickness at any viewport size.
void beam(Point from, Point to, float startWidth, float endWidth, Color fill, float alpha = 1.0f) {
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float length = std::sqrt(dx * dx + dy * dy);
    if (length < 0.001f) {
        return;
    }
    const Point normal{-dy / (2.0f * length), dx / (2.0f * length)};
    polygon(fill, {
        {from.x + normal.x * startWidth, from.y + normal.y * startWidth},
        {from.x - normal.x * startWidth, from.y - normal.y * startWidth},
        {to.x - normal.x * endWidth, to.y - normal.y * endWidth},
        {to.x + normal.x * endWidth, to.y + normal.y * endWidth}
    }, alpha);
}

Point roadPoint(float depth, float lane) {
    const float distanceFromFarEnd = 1.0f - depth;
    const float halfWidth = 46.0f + 507.0f * distanceFromFarEnd * distanceFromFarEnd;
    const float centerX = 620.0f + 476.0f * depth * depth * (2.2f - 1.2f * depth);
    const float y = -62.0f + 546.0f * depth - 93.0f * depth * depth;
    return {centerX + lane * halfWidth, y};
}

float roadScale(float depth) {
    const float distanceFromFarEnd = 1.0f - depth;
    return 0.095f + 0.905f * distanceFromFarEnd * distanceFromFarEnd;
}

Point railPoint(float depth, float lane, float elevation) {
    Point result = roadPoint(depth, lane);
    result.y += elevation * roadScale(depth);
    return result;
}

void roadStrip(float from, float to, float left, float right, Color fill, float alpha = 1.0f) {
    const int segments = std::max(2, static_cast<int>(std::ceil((to - from) * 120.0f)));
    color(fill, alpha);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; ++i) {
        const float depth = from + (to - from) * i / segments;
        vertex(roadPoint(depth, left));
        vertex(roadPoint(depth, right));
    }
    glEnd();
}

void drawSky(const SceneState& state) {
    gradient(407.0f, height,
             shade(state, rgb(221, 235, 226), rgb(57, 85, 116)),
             shade(state, rgb(105, 163, 197), rgb(13, 25, 51)));

    if (state.night) {
        for (int i = 0; i < 34; ++i) {
            const Point p{38.0f + variation(i * 3) * 1210.0f,
                          505.0f + variation(i * 3 + 1) * 196.0f};
            ellipse(p, 1.1f + variation(i * 3 + 2), 1.1f, rgb(230, 240, 244),
                    state.rain ? 0.19f : 0.63f);
        }
        ellipse({1007, 626}, 46, 46, rgb(205, 229, 255), 0.10f);
        ellipse({1007, 626}, 31, 31, rgb(230, 240, 236), state.rain ? 0.61f : 1.0f);
        ellipse({1020, 634}, 29, 29, shade(state, rgb(98, 145, 179), rgb(26, 45, 71)));
    } else {
        ellipse({276, 599}, 76, 76, rgb(255, 239, 198), 0.15f);
        ellipse({276, 599}, 54, 54, rgb(255, 239, 198), 0.25f);
        ellipse({276, 599}, 38, 38, rgb(255, 244, 208), state.rain ? 0.41f : 0.94f);
    }

    const Color cloud = shade(state, rgb(240, 247, 238), rgb(124, 151, 178));
    for (int i = 0; i < 7; ++i) {
        const float x = 88.0f + i * 184.0f + 35.0f * variation(i);
        const float y = 523.0f + variation(i + 40) * 155.0f;
        ellipse({x, y}, 46.0f + 41.0f * variation(i + 69), 6.0f + i % 3 * 3.0f,
                cloud, state.night ? 0.15f : 0.42f);
        ellipse({x + 21.0f, y + 7.0f}, 37.0f, 8.0f, cloud, state.night ? 0.09f : 0.32f);
    }
}

void drawSkyline(const SceneState& state) {
    const Color bank = shade(state, rgb(79, 122, 113), rgb(25, 60, 72));

    for (int i = 0; i < 31; ++i) {
        const float x = i * 43.0f - 14.0f;
        const float w = 24.0f + variation(i * 7 + 1) * 34.0f;
        const float h = 16.0f + variation(i * 7 + 2) * 49.0f + (i % 9 == 4 ? 34.0f : 0.0f);
        const float y = 421.0f + 7.0f * variation(i * 7 + 3);
        const Color wall = mix(shade(state, rgb(112, 152, 154), rgb(41, 67, 86)),
                               shade(state, rgb(181, 190, 174), rgb(72, 87, 112)),
                               variation(i * 7 + 4));
        rectangle(x, y, w, h, wall);
        rectangle(x + w * 0.75f, y, w * 0.25f, h, mix(wall, bank, 0.4f));
        rectangle(x + 3.0f, y + h, w * 0.43f, 4.0f + variation(i) * 9.0f, wall);
        if (i % 9 == 4) {
            rectangle(x + w * 0.25f, y + h, 1.0f, 18.0f, wall);
        }
        for (int row = 11; row < h - 7.0f; row += 9) {
            for (int col = 5; col < w - 5.0f; col += 8) {
                const bool lit = state.night && variation(i * 11 + row * 3 + col) > 0.59f;
                const Color pane = lit ? rgb(242, 205, 133)
                                       : mix(wall, rgb(40, 81, 100), 0.37f);
                rectangle(x + col, y + row, 3.5f, 3.0f, pane, lit ? 0.88f : 0.62f);
            }
        }
    }

    rectangle(0, 414, width, 11, bank);
    for (int i = 0; i < 51; ++i) {
        const float w = 7.0f + 14.0f * variation(i * 2);
        const float h = 3.0f + 7.0f * variation(i * 2 + 1);
        ellipse({i * 26.0f, 425.0f}, w, h, mix(bank, rgb(43, 89, 69), variation(i) * 0.4f));
    }
    rectangle(0, 413, width, 2.0f, shade(state, rgb(151, 166, 144), rgb(70, 102, 110)));
}

void drawLake(const SceneState& state) {
    gradient(0, 414,
             shade(state, rgb(36, 122, 135), rgb(9, 40, 62)),
             shade(state, rgb(124, 169, 165), rgb(43, 78, 97)));
    for (int i = 0; i < 87; ++i) {
        const float x = variation(i * 3 + 100) * width;
        const float y = 46.0f + variation(i * 3 + 101) * 364.0f;
        const float size = 8.0f + (417.0f - y) * 0.23f * variation(i * 3 + 102);
        const Color glint = shade(state, rgb(216, 239, 219), rgb(118, 153, 178));
        polygon(glint, {{x, y}, {x + size * 0.2f, y + 1.2f},
                        {x + size, y}, {x + size * 0.52f, y - 1.15f}},
                0.13f + 0.16f * variation(i * 2));
    }
    for (int i = 0; i < 43; ++i) {
        const float x = i * 30.0f + 9.0f;
        const Color reflection = state.night && i % 3 == 0
            ? rgb(243, 191, 107) : shade(state, rgb(67, 111, 107), rgb(83, 121, 150));
        for (int j = 0; j < 10; ++j) {
            const float w = 3.0f + variation(i * 31 + j) * 14.0f;
            rectangle(x - w / 2, 409.0f - j * 3.5f, w, 1.05f, reflection, (10 - j) * 0.031f);
        }
    }
}

void drawBoat(const SceneState& state) {
    const float angle = 2.0f * pi * state.boatPhase;
    const Point center{375.0f - 267.0f * std::cos(angle), 309.0f + 11.0f * std::sin(angle)};
    const float motion = std::sin(angle);
    const Color wood = shade(state, rgb(80, 55, 45), rgb(39, 49, 65));
    const Color trim = shade(state, rgb(176, 94, 58), rgb(133, 93, 80));
    const Color canopy = shade(state, rgb(222, 193, 139), rgb(161, 146, 111));
    const Color wake = shade(state, rgb(211, 238, 224), rgb(111, 166, 179));

    glPushMatrix();
    glTranslatef(center.x, center.y, 0.0f);
    ellipse({0, -12}, 58, 6, wood, 0.17f);
    for (int i = 0; i < 4; ++i) {
        const float length = 75.0f + 8.0f * i;
        const float x = -motion * (24.0f + 9.0f * i);
        const float y = -6.0f - i * 4.5f;
        beam({x - length / 2, y}, {x + length / 2, y},
             1.6f, 0.8f, wake, (0.33f - 0.045f * i) * std::abs(motion));
    }
    polygon(wood, {{-59, 10}, {-50, -1}, {-36, -8}, {34, -8}, {49, -1}, {60, 10}});
    beam({-57, 9}, {57, 9}, 3, 3, trim);
    beam({-32, 0}, {31, 0}, 1.2f, 1.2f, mix(wood, trim, 0.70f));
    for (float x : {-24.0f, 24.0f}) {
        beam({x, 9}, {x, 29}, 2.7f, 1.8f, wood);
    }
    polygon(canopy, {{-31, 26}, {-26, 34}, {-15, 38}, {17, 38},
                     {28, 34}, {33, 26}});
    beam({-26, 32}, {27, 32}, 1.4f, 1.4f, mix(canopy, wood, 0.30f));
    beam({-30, 27}, {32, 27}, 1.2f, 1.2f, mix(canopy, wood, 0.42f));

    const Color shirt = shade(state, rgb(104, 157, 142), rgb(88, 116, 125));
    const Color skin = shade(state, rgb(166, 108, 77), rgb(117, 92, 82));
    const float rowerX = -41.0f;
    ellipse({rowerX, 14}, 5, 6, shirt);
    ellipse({rowerX, 22}, 3.7f, 4.0f, skin);
    const float oarX = rowerX + 16.0f * std::sin(angle * 16.0f);
    beam({rowerX, 15}, {oarX, -11}, 1.7f, 1.1f, wood);
    beam({oarX, -11}, {oarX + 2.5f, -15}, 3.0f, 1.9f, trim);
    glPopMatrix();
}

void drawBanks(const SceneState& state) {
    const Color green = shade(state, rgb(70, 120, 77), rgb(24, 61, 60));
    polygon(green, {{0, 0}, {389, 0}, {441, 113}, {349, 151}, {183, 166}, {0, 160}});
    polygon(mix(green, rgb(114, 145, 89), 0.22f),
            {{0, 0}, {212, 0}, {167, 62}, {74, 92}, {0, 91}});
    polygon(green, {{1025, 0}, {1280, 0}, {1280, 210}, {1177, 177}, {1105, 108}});
    polygon(mix(green, rgb(132, 155, 99), 0.28f),
            {{1163, 0}, {1280, 0}, {1280, 162}, {1210, 141}, {1165, 66}});
}

void drawRoad(const SceneState& state) {
    constexpr float farBank = 1.085f;
    const Color curb = shade(state, rgb(223, 214, 188), rgb(146, 155, 160));
    const Color asphalt = shade(state, rgb(76, 87, 95), rgb(33, 47, 67));
    const Color sidewalk = shade(state, rgb(180, 140, 118), rgb(82, 79, 92));
    const Color paint = shade(state, rgb(229, 223, 191), rgb(180, 185, 187));

    roadStrip(0, farBank, -1.23f, 1.23f, shade(state, rgb(74, 99, 101), rgb(28, 55, 70)));
    roadStrip(0, farBank, -1.18f, 1.18f, sidewalk);
    roadStrip(0, farBank, -1.18f, -1.15f, curb);
    roadStrip(0, farBank, 1.15f, 1.18f, curb);
    roadStrip(0, farBank, -1.0f, 1.0f, asphalt);
    roadStrip(0, farBank, -1.00f, -0.97f, curb);
    roadStrip(0, farBank, 0.97f, 1.00f, curb);
    roadStrip(0, farBank, -0.071f, 0.071f, mix(asphalt, rgb(39, 52, 53), 0.55f));
    roadStrip(0, farBank, -0.066f, -0.048f, paint);
    roadStrip(0, farBank, 0.048f, 0.066f, paint);

    for (int i = 0; i < 19; ++i) {
        const float t = i * 0.055f;
        const float stroke = 0.034f;
        roadStrip(t, t + stroke, -0.507f, -0.486f, paint);
        roadStrip(t, t + stroke, 0.486f, 0.507f, paint);
    }
    for (int i = 1; i < 35; ++i) {
        const float t = i * 0.028f;
        const Color seam = mix(sidewalk, asphalt, 0.31f);
        roadStrip(t, t + 0.003f, -1.15f, -1.003f, seam);
        roadStrip(t, t + 0.003f, 1.003f, 1.15f, seam);
    }
    for (int i = 0; i < 13; ++i) {
        const float t = 0.16f + i * 0.063f;
        const float scale = roadScale(t);
        const Point p = roadPoint(t, 0);
        const Color amber = shade(state, rgb(235, 179, 80), rgb(245, 178, 69));
        ellipse({p.x, p.y - 1.0f}, 9 * scale, 4 * scale, rgb(31, 40, 47), 0.7f);
        rectangle(p.x - 3 * scale, p.y, 6 * scale, 19 * scale, amber);
        rectangle(p.x - 3 * scale, p.y + 11 * scale, 6 * scale, 3 * scale, paint);
    }
}

void drawRailing(const SceneState& state, float lane) {
    const Color post = shade(state, rgb(66, 86, 87), rgb(41, 59, 77));
    const Color top = shade(state, rgb(198, 206, 189), rgb(114, 138, 154));
    for (int i = 0; i < 35; ++i) {
        const float t0 = i / 35.0f;
        const float t1 = (i + 1) / 35.0f;
        const float s0 = roadScale(t0);
        const float s1 = roadScale(t1);
        const Point foot = roadPoint(t0, lane);
        beam(foot, railPoint(t0, lane, 47.0f), 7.7f * s0, 6.0f * s0, post);
        beam(railPoint(t0, lane, 20.0f), railPoint(t1, lane, 20.0f),
             3.2f * s0 + 0.5f, 3.2f * s1 + 0.5f, post);
        beam(railPoint(t0, lane, 43.0f), railPoint(t1, lane, 43.0f),
             6.1f * s0 + 0.7f, 6.1f * s1 + 0.7f, top);
    }
}

Point archPoint(float from, float to, float lane, float rise, float step) {
    Point p = roadPoint(from + (to - from) * step, lane);
    p.y += rise * std::max(0.0f, std::sin(pi * step));
    return p;
}

void drawArch(const SceneState& state, float from, float to, float lane, float rise, float thick) {
    const Color steel = shade(state, rgb(104, 126, 126), rgb(70, 92, 116));
    const Color highlight = shade(state, rgb(196, 208, 194), rgb(140, 164, 183));
    for (int i = 1; i < 9; ++i) {
        const float step = i / 9.0f;
        beam(railPoint(from + (to - from) * step, lane, 10.0f),
             archPoint(from, to, lane, rise, step), thick * 0.32f, thick * 0.31f, steel, 0.79f);
    }
    Point last = archPoint(from, to, lane, rise, 0);
    for (int i = 1; i <= 38; ++i) {
        const Point next = archPoint(from, to, lane, rise, i / 38.0f);
        beam(last, next, thick, thick, steel);
        beam({last.x - thick / 5, last.y + thick / 4}, {next.x - thick / 5, next.y + thick / 4},
             thick * 0.34f, thick * 0.34f, highlight);
        last = next;
    }
    for (float t : {from, to}) {
        const Point base = roadPoint(t, lane);
        rectangle(base.x - thick * 0.67f, base.y - thick * 0.44f,
                  thick * 1.34f, thick, steel);
    }
}

void drawBridge(const SceneState& state) {
    drawArch(state, 0.76f, 0.998f, 1.042f, 86, 7.5f);
    drawArch(state, 0.76f, 0.998f, -1.042f, 86, 7.5f);
    drawArch(state, 0.47f, 0.76f, 1.042f, 121, 10.2f);
    drawArch(state, 0.47f, 0.76f, -1.042f, 121, 10.2f);
}

void drawTree(const SceneState& state, Point base, float s, int seed) {
    const Color trunk = shade(state, rgb(92, 81, 63), rgb(50, 62, 67));
    const Color shadow = shade(state, rgb(35, 82, 64), rgb(19, 47, 54));
    const Color leaf = shade(state, rgb(65, 126, 77), rgb(33, 74, 68));
    const Color tip = shade(state, rgb(130, 160, 93), rgb(58, 101, 84));

    ellipse({base.x + 17 * s, base.y}, 47 * s, 8 * s, rgb(22, 47, 54), 0.30f);
    beam(base, {base.x - 3 * s, base.y + 94 * s}, 15 * s, 5 * s, trunk);
    beam({base.x - 1 * s, base.y + 44 * s}, {base.x - 38 * s, base.y + 95 * s},
         7 * s, 3 * s, trunk);
    beam({base.x - 2 * s, base.y + 57 * s}, {base.x + 42 * s, base.y + 112 * s},
         8 * s, 2 * s, trunk);

    ellipse({base.x, base.y + 110 * s}, 57 * s, 40 * s, shadow);
    for (int i = 0; i < 20; ++i) {
        const float x = (variation(seed + i * 4) - 0.5f) * 120 * s;
        const float y = (79 + variation(seed + i * 4 + 1) * 76) * s;
        const float radius = (13 + variation(seed + i * 4 + 2) * 16) * s;
        const float light = variation(seed + i * 4 + 3) * 0.68f;
        ellipse({base.x + x, base.y + y}, radius, radius * 0.81f, mix(leaf, tip, light));
    }
}

void drawStreetlights(const SceneState& state) {
    const Color metal = shade(state, rgb(60, 83, 84), rgb(100, 127, 143));
    const Color glass = shade(state, rgb(214, 216, 177), rgb(255, 221, 147));
    for (float t : {0.87f, 0.70f, 0.49f, 0.33f, 0.16f}) {
        const float s = roadScale(t);
        for (float side : {-1.0f, 1.0f}) {
            const Point p = roadPoint(t, side * 1.105f);
            const Point top{p.x, p.y + 178 * s};
            const Point arm{top.x - side * 33 * s, top.y + 10 * s};
            beam(p, top, 7 * s, 4 * s, metal);
            beam(top, arm, 4 * s, 3 * s, metal);
            if (state.night) {
                ellipse(arm, 26 * s, 17 * s, glass, 0.16f);
            }
            ellipse(arm, 11 * s, 3.8f * s, glass);
        }
    }
}

void drawPedestrian(const SceneState& state, Point p, float scale, float stride, Color shirt,
                    bool longGarment, float alpha) {
    const Color skin = shade(state, rgb(168, 108, 77), rgb(111, 82, 75));
    const Color hair = shade(state, rgb(49, 49, 46), rgb(25, 36, 50));
    const Color pants = shade(state, rgb(57, 69, 78), rgb(38, 54, 77));
    shirt = shade(state, shirt, mix(shirt, rgb(52, 65, 89), 0.47f));

    glPushMatrix();
    glTranslatef(p.x, p.y, 0);
    glScalef(scale, scale, 1);
    ellipse({0, -1}, 14, 3.1f, rgb(30, 52, 62), 0.39f * alpha);
    beam({-5, 22}, {-5 + stride * 7, 2}, 6.3f, 3.5f, pants, alpha);
    beam({5, 22}, {5 - stride * 7, 1}, 6.3f, 3.5f, pants, alpha);
    beam({-7 + stride * 7, 1}, {-1 + stride * 7, 1}, 2.8f, 2.8f, hair, alpha);
    beam({3 - stride * 7, 1}, {9 - stride * 7, 1}, 2.8f, 2.8f, hair, alpha);
    beam({-9, 39}, {-13 - 3 * stride, 22}, 6, 3, shirt, alpha);
    beam({9, 39}, {13 + 3 * stride, 22}, 6, 3, shirt, alpha);
    ellipse({-13 - 3 * stride, 22}, 2.6f, 3.1f, skin, alpha);
    ellipse({13 + 3 * stride, 22}, 2.6f, 3.1f, skin, alpha);
    const float hem = longGarment ? 14.0f : 23.0f;
    polygon(shirt, {{-10, 40}, {-4, 44}, {5, 44}, {10, 38}, {10, hem}, {-10, hem}}, alpha);
    if (longGarment) {
        beam({-6, 40}, {7, 21}, 4, 3, mix(shirt, rgb(232, 191, 103), 0.50f), alpha);
    }
    ellipse({0, 49}, 7.3f, 8.4f, skin, alpha);
    ellipse({0, 54}, 7.5f, 4.3f, hair, alpha);
    glPopMatrix();
}

void drawPedestrians(const SceneState& state) {
    struct Walker {
        float lane;
        float start;
        float distance;
        float offset;
        Color shirt;
        bool longGarment;
    };
    const std::array<Walker, 5> walkers{{
        {-1.08f, 0.23f, 0.17f, 0.09f, rgb(231, 169, 93), true},
        {-1.08f, 0.46f, 0.12f, 0.49f, rgb(193, 97, 101), true},
        {-1.08f, 0.66f, 0.16f, 0.62f, rgb(101, 161, 160), false},
        { 1.08f, 0.40f, 0.15f, 0.27f, rgb(94, 119, 163), true},
        { 1.08f, 0.22f, 0.16f, 0.58f, rgb(225, 218, 176), false}
    }};
    for (const Walker& walker : walkers) {
        const float phase = wrap(state.walkPhase + walker.offset);
        const float t = walker.start + walker.distance * phase;
        const float alpha = std::min(1.0f, std::min(phase, 1.0f - phase) * 16);
        const float stride = std::sin(36 * pi * phase);
        drawPedestrian(state, roadPoint(t, walker.lane), roadScale(t) * 1.13f, stride,
                       walker.shirt, walker.longGarment, alpha);
    }
}

void drawCar(const SceneState& state, Color paint, bool towardViewer, float alpha) {
    const Color dark = shade(state, rgb(36, 54, 64), rgb(18, 28, 46));
    const Color window = shade(state, rgb(67, 105, 124), rgb(37, 56, 82));
    if (state.night) {
        paint = mix(paint, rgb(31, 44, 69), 0.48f);
    }
    const Color trim = mix(paint, dark, 0.50f);
    const Color roof = mix(paint, rgb(238, 237, 206), 0.24f);
    const Color lamp = towardViewer ? rgb(255, 229, 175) : rgb(247, 89, 63);

    if (state.night && towardViewer) {
        polygon(lamp, {{-30, 12}, {30, 12}, {58, -46}, {-58, -46}}, 0.10f * alpha);
    }
    ellipse({3, -4}, 54, 12, dark, 0.52f * alpha);
    rectangle(-44, -6, 14, 19, dark, alpha);
    rectangle(30, -6, 14, 19, dark, alpha);
    polygon(trim, {{-49, 4}, {-50, 20}, {-43, 34}, {-22, 60}, {20, 60},
                   {40, 36}, {49, 19}, {47, 4}}, alpha);
    polygon(paint, {{-47, 8}, {-46, 23}, {-33, 30}, {33, 30}, {46, 22}, {46, 8}}, alpha);
    polygon(roof, {{-39, 30}, {-25, 50}, {-17, 57}, {16, 57}, {26, 49}, {38, 30}}, alpha);
    polygon(window, {{-32, 33}, {-21, 50}, {19, 50}, {31, 33}}, alpha);
    polygon(rgb(170, 199, 205), {{-28, 35}, {-19, 48}, {-10, 48}, {-17, 35}}, 0.35f * alpha);
    rectangle(-34, 8, 68, 3.5f, trim, alpha);
    rectangle(-11, 11, 22, 5, rgb(221, 221, 201), alpha);
    for (float lampX : {-38.0f, 26.0f}) {
        if (state.night) {
            ellipse({lampX + 6, 20}, 15, 8, lamp, 0.24f * alpha);
        }
        rectangle(lampX, 17, 12, 5, lamp, alpha);
    }
}

void drawAutoRickshaw(const SceneState& state, bool towardViewer, float alpha) {
    const Color rubber = shade(state, rgb(34, 46, 47), rgb(16, 28, 42));
    const Color roof = shade(state, rgb(42, 58, 56), rgb(28, 45, 62));
    const Color green = shade(state, rgb(53, 139, 80), rgb(41, 93, 75));
    const Color trim = shade(state, rgb(164, 200, 126), rgb(106, 150, 122));
    const Color glass = shade(state, rgb(116, 162, 168), rgb(54, 78, 99));
    const Color lamp = towardViewer ? rgb(255, 229, 157) : rgb(228, 101, 75);
    const float lampY = towardViewer ? 17.0f : 15.0f;

    ellipse({0, -2}, 34, 8, rubber, 0.37f * alpha);
    for (float x : {-23.0f, 23.0f}) {
        rectangle(x - 5, -3, 10, 14, rubber, alpha);
    }
    if (towardViewer) {
        rectangle(-5, -5, 10, 23, rubber, alpha);
    }
    polygon(roof, {{-31, 12}, {-27, 50}, {-19, 57}, {20, 57}, {27, 50}, {31, 12}}, alpha);
    polygon(glass, {{-22, 27}, {-19, 48}, {19, 48}, {22, 27}}, alpha);
    if (towardViewer) {
        beam({6, 28}, {12, 41}, 1.6f, 1.2f, rubber, alpha);
    } else {
        rectangle(-21, 31, 42, 5, roof, 0.81f * alpha);
    }
    polygon(green, {{-30, 8}, {-30, 22}, {-23, 29}, {23, 29}, {30, 22}, {30, 8}}, alpha);
    rectangle(-27, 23, 54, 2.3f, trim, alpha);
    rectangle(-18, 11, 36, 1.8f, trim, alpha);
    if (towardViewer) {
        if (state.night) {
            ellipse({0, lampY}, 13, 8, lamp, 0.27f * alpha);
        }
        ellipse({0, lampY}, 5, 4, lamp, alpha);
    } else {
        for (float x : {-20.0f, 20.0f}) {
            ellipse({x, lampY}, 4, 2.7f, lamp, alpha);
        }
        rectangle(-8, 12, 16, 4, rgb(222, 224, 195), alpha);
    }
}

void drawPaintedTruck(const SceneState& state, bool towardViewer, float alpha) {
    const Color chassis = shade(state, rgb(45, 53, 56), rgb(22, 34, 52));
    const Color blue = shade(state, rgb(41, 109, 161), rgb(48, 75, 113));
    const Color red = shade(state, rgb(191, 62, 55), rgb(125, 56, 70));
    const Color green = shade(state, rgb(62, 144, 96), rgb(56, 106, 84));
    const Color gold = shade(state, rgb(243, 190, 85), rgb(194, 141, 81));
    const Color ivory = shade(state, rgb(248, 226, 155), rgb(197, 183, 144));
    const Color glass = shade(state, rgb(82, 132, 148), rgb(48, 71, 102));

    ellipse({4, -3}, 72, 14, chassis, 0.53f * alpha);
    rectangle(-57, -7, 16, 24, chassis, alpha);
    rectangle(41, -7, 16, 24, chassis, alpha);
    polygon(chassis, {{-65, 7}, {-64, 62}, {-49, 85}, {51, 85}, {64, 69}, {64, 7}}, alpha);
    polygon(red, {{-61, 9}, {-61, 63}, {-49, 81}, {49, 81}, {61, 64}, {61, 9}}, alpha);
    polygon(gold, {{-60, 65}, {-49, 82}, {-25, 83}, {0, 89}, {27, 83}, {49, 82}, {60, 65}}, alpha);
    polygon(blue, {{-54, 63}, {-44, 76}, {0, 82}, {45, 76}, {55, 63}}, alpha);
    rectangle(-55, 18, 110, 43, gold, alpha);
    rectangle(-51, 22, 102, 35, towardViewer ? glass : blue, alpha);
    if (towardViewer) {
        rectangle(-1.4f, 23, 2.8f, 35, gold, alpha);
        polygon(ivory, {{-48, 26}, {-37, 54}, {-26, 54}, {-39, 26}}, 0.32f * alpha);
    } else {
        for (float x : {-33.0f, 0.0f, 33.0f}) {
            polygon(green, {{x, 24}, {x + 5, 31}, {x, 38}, {x - 5, 31}}, alpha);
            for (int i = 0; i < 6; ++i) {
                const float angle = i * pi / 3.0f;
                ellipse({x + 7 * std::cos(angle), 42 + 7 * std::sin(angle)}, 4.1f, 3.4f,
                        i % 2 == 0 ? red : ivory, alpha);
            }
            ellipse({x, 42}, 3.8f, 3.5f, gold, alpha);
        }
    }
    for (int i = 0; i < 9; ++i) {
        const float x = -48.0f + 12 * i;
        polygon(i % 2 == 0 ? gold : ivory, {{x - 4, 63}, {x, 68}, {x + 4, 63}, {x, 59}}, alpha);
    }
    rectangle(-61, 6, 122, 7, green, alpha);
    rectangle(-54, 12, 108, 3, ivory, alpha);
    rectangle(-12, 6, 24, 5, chassis, alpha);
    const Color lamp = towardViewer ? rgb(255, 230, 171) : rgb(243, 104, 77);
    for (float x : {-46.0f, 46.0f}) {
        if (state.night) {
            ellipse({x, 16}, 14, 8, lamp, 0.25f * alpha);
        }
        ellipse({x, 16}, 6, 4, lamp, alpha);
    }
}

void drawTraffic(const SceneState& state) {
    enum class Kind { Car, Truck, AutoRickshaw };
    struct Vehicle {
        float lane;
        float offset;
        Color paint;
        Kind kind;
    };
    const std::array<Vehicle, 8> vehicles{{
        {-0.72f, 0.05f, {}, Kind::Truck},
        {-0.72f, 0.57f, rgb(189, 205, 207), Kind::Car},
        {-0.27f, 0.23f, {}, Kind::AutoRickshaw},
        {-0.27f, 0.76f, rgb(229, 176, 86), Kind::Car},
        {0.27f, 0.18f, rgb(219, 220, 203), Kind::Car},
        {0.27f, 0.73f, rgb(139, 89, 106), Kind::Car},
        {0.72f, 0.66f, {}, Kind::AutoRickshaw},
        {0.72f, 0.25f, rgb(190, 112, 81), Kind::Car}
    }};
    struct Position {
        size_t vehicleIndex;
        float depth;
    };
    std::array<Position, vehicles.size()> positions{};
    for (size_t i = 0; i < vehicles.size(); ++i) {
        const float phase = wrap(state.trafficPhase + vehicles[i].offset);
        positions[i] = {i, vehicles[i].lane > 0.0f ? 1.0f - phase : phase};
    }
    std::sort(positions.begin(), positions.end(), [](Position a, Position b) {
        return a.depth > b.depth;
    });
    for (const Position& position : positions) {
        const Vehicle& vehicle = vehicles[position.vehicleIndex];
        const float t = position.depth;
        const float alpha = std::min(1.0f, (1.0f - t) * 19.0f);
        const Point p = roadPoint(t, vehicle.lane);
        const float scale = roadScale(t);
        const bool towardViewer = vehicle.lane > 0;
        glPushMatrix();
        glTranslatef(p.x, p.y, 0);
        glScalef(scale, scale, 1);
        switch (vehicle.kind) {
            case Kind::Car: drawCar(state, vehicle.paint, towardViewer, alpha); break;
            case Kind::Truck: drawPaintedTruck(state, towardViewer, alpha); break;
            case Kind::AutoRickshaw: drawAutoRickshaw(state, towardViewer, alpha); break;
        }
        glPopMatrix();
    }
}

void drawRain(const SceneState& state) {
    const Color rain = state.night ? rgb(177, 209, 239) : rgb(228, 246, 252);
    for (int i = 0; i < 185; ++i) {
        const float pace = 0.75f + 0.55f * variation(i * 4);
        const float y = height * wrap(variation(i * 4 + 1) - state.rainPhase * pace);
        const float x = width * wrap(variation(i * 4 + 2) - y / 6200.0f);
        const float length = 8.0f + 15.0f * pace;
        beam({x, y}, {x - length * 0.21f, y + length}, 0.45f, 1.0f, rain,
             0.16f + 0.30f * variation(i * 4 + 3));
    }
}

}  // namespace

void adjustSpeed(SceneState& state, float change) {
    const float speed = state.speedMultiplier + change;
    state.speedMultiplier = std::max(0.0f, std::min(3.0f, speed));
}

void update(SceneState& state, float elapsedSeconds) {
    if (!std::isfinite(elapsedSeconds) || elapsedSeconds <= 0.0f) {
        return;
    }
    const float travel = elapsedSeconds * 0.105f * state.speedMultiplier;
    state.trafficPhase = wrap(state.trafficPhase + travel);
    state.boatPhase = wrap(state.boatPhase + elapsedSeconds * 0.041f);
    state.walkPhase = wrap(state.walkPhase + elapsedSeconds * 0.092f);
    if (state.rain) {
        state.rainPhase += elapsedSeconds * 0.88f;
    }
}

void draw(const SceneState& state) {
    GLint previousMode = GL_MODELVIEW;
    glGetIntegerv(GL_MATRIX_MODE, &previousMode);
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_POLYGON_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_FOG);
    glDisable(GL_ALPHA_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    drawSky(state);
    drawLake(state);
    drawSkyline(state);
    drawBoat(state);
    drawBanks(state);
    drawRoad(state);
    drawBridge(state);
    drawPedestrians(state);
    drawRailing(state, -1.17f);
    drawRailing(state, 1.17f);
    drawStreetlights(state);
    drawTraffic(state);
    drawTree(state, {318, 123}, 0.44f, 38);
    drawTree(state, {202, 112}, 0.68f, 7);
    drawTree(state, {71, 72}, 1.01f, 202);
    drawTree(state, {1216, 144}, 0.49f, 80);
    drawTree(state, {1267, 114}, 0.78f, 109);
    drawTree(state, {1220, 32}, 0.86f, 67);
    if (state.rain) {
        drawRain(state);
    }

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(previousMode);
    glPopAttrib();
}

}  // namespace hatirjheel

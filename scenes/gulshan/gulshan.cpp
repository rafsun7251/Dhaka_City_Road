#include "gulshan.h"

#include <GL/glut.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>

namespace gulshan {
namespace {

constexpr float pi = 3.14159265359f;

struct Point { float x, y; };
struct Color { float r, g, b; };

struct Palette {
    Color skyLow, skyHigh, haze, asphalt, sidewalk, curb, paint, leaves, foliage, trunk;
    Color concrete, glass, dark, brass, lamp, white;
};

Color rgb(int r, int g, int b) {
    return {r / 255.0f, g / 255.0f, b / 255.0f};
}

Color mix(Color a, Color b, float t) {
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}

Palette scenePalette(const SceneState& scene) {
    if (scene.night) {
        return {rgb(52, 81, 114), rgb(13, 24, 53), rgb(70, 96, 121),
                rgb(37, 52, 73), rgb(76, 89, 99), rgb(141, 155, 160), rgb(193, 201, 196),
                rgb(36, 79, 71), rgb(18, 45, 52), rgb(48, 57, 61),
                rgb(103, 129, 151), rgb(40, 66, 94), rgb(22, 34, 52),
                rgb(142, 94, 71), rgb(255, 217, 137), rgb(221, 230, 218)};
    }
    if (scene.rain) {
        return {rgb(200, 221, 223), rgb(112, 150, 169), rgb(150, 180, 189),
                rgb(64, 82, 95), rgb(136, 149, 149), rgb(202, 208, 193), rgb(226, 228, 206),
                rgb(72, 123, 94), rgb(43, 86, 72), rgb(86, 77, 65),
                rgb(170, 185, 191), rgb(73, 117, 139), rgb(35, 58, 72),
                rgb(164, 112, 88), rgb(250, 219, 157), rgb(238, 240, 222)};
    }
    return {rgb(235, 245, 225), rgb(108, 179, 205), rgb(165, 197, 199),
            rgb(71, 83, 93), rgb(153, 158, 151), rgb(225, 218, 200), rgb(239, 233, 205),
            rgb(78, 139, 93), rgb(36, 81, 66), rgb(102, 87, 70),
            rgb(195, 208, 208), rgb(64, 123, 157), rgb(41, 62, 76),
            rgb(169, 111, 84), rgb(255, 224, 154), rgb(247, 241, 217)};
}

float wrap(float value) {
    return value - std::floor(value);
}

float sample(int index) {
    return wrap(std::sin(index * 11.531f + 2.172f) * 1327.097f);
}

Point tween(Point a, Point b, float t) {
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}

void color(Color fill, float alpha = 1) {
    glColor4f(fill.r, fill.g, fill.b, alpha);
}

void vertex(Point point) {
    glVertex2f(point.x, point.y);
}

void polygon(Color fill, std::initializer_list<Point> points, float alpha = 1) {
    color(fill, alpha);
    glBegin(GL_TRIANGLE_FAN);
    for (Point point : points) {
        vertex(point);
    }
    glEnd();
}

void rectangle(float x, float y, float w, float h, Color fill, float alpha = 1) {
    polygon(fill, {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}}, alpha);
}

void gradient(float bottom, float top, Color low, Color high) {
    glBegin(GL_QUADS);
    color(low);
    vertex({0, bottom});
    vertex({width, bottom});
    color(high);
    vertex({width, top});
    vertex({0, top});
    glEnd();
}

void ellipse(Point center, float rx, float ry, Color fill, float alpha = 1) {
    color(fill, alpha);
    glBegin(GL_TRIANGLE_FAN);
    vertex(center);
    for (int i = 0; i <= 26; ++i) {
        const float angle = i * 2 * pi / 26;
        vertex({center.x + rx * std::cos(angle), center.y + ry * std::sin(angle)});
    }
    glEnd();
}

void beam(Point a, Point b, float start, float end, Color fill, float alpha = 1) {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float length = std::sqrt(dx * dx + dy * dy);
    if (length < 0.001f) {
        return;
    }
    const float nx = -dy / (2 * length);
    const float ny = dx / (2 * length);
    polygon(fill, {{a.x + nx * start, a.y + ny * start}, {a.x - nx * start, a.y - ny * start},
                   {b.x - nx * end, b.y - ny * end}, {b.x + nx * end, b.y + ny * end}}, alpha);
}

float perspectiveScale(float depth) {
    const float distanceFromHorizon = 1.0f - depth;
    return 0.038f + 0.962f * distanceFromHorizon * distanceFromHorizon;
}

Point avenuePoint(float depth, float lane) {
    const float scale = perspectiveScale(depth);
    return {648.0f + (lane * 650.0f - 36.0f) * scale, 271.0f - 332.0f * scale};
}

void avenueStrip(float from, float to, float left, float right, Color fill, float alpha = 1) {
    polygon(fill, {avenuePoint(from, left), avenuePoint(from, right),
                   avenuePoint(to, right), avenuePoint(to, left)}, alpha);
}

void drawSky(const SceneState& state, const Palette& p) {
    gradient(243, height, p.skyLow, p.skyHigh);
    if (state.night) {
        for (int i = 0; i < 35; ++i) {
            ellipse({74 + sample(i * 2) * 1130, 449 + sample(i * 2 + 1) * 250},
                    1.3f, 1.3f, p.white, state.rain ? 0.16f : 0.57f);
        }
        ellipse({735, 619}, 42, 42, p.haze, 0.20f);
        ellipse({735, 619}, 27, 27, p.white, 0.87f);
        ellipse({745, 629}, 25, 25, mix(p.skyHigh, p.haze, 0.18f), 0.98f);
    } else if (!state.rain) {
        ellipse({726, 594}, 71, 71, p.white, 0.13f);
        ellipse({726, 594}, 49, 49, p.lamp, 0.22f);
        ellipse({726, 594}, 34, 34, p.white, 0.97f);
    }
    for (int i = 0; i < 7; ++i) {
        const float x = 260 + i * 128 + 43 * sample(37 + i);
        const float y = 451 + sample(61 + i) * 177;
        const Color cloud = state.rain || state.night ? p.haze : p.white;
        ellipse({x, y}, 61 + 41 * sample(i + 3), 7 + i % 3 * 2, cloud, 0.26f);
        ellipse({x + 26, y + 6}, 38, 7, cloud, 0.20f);
    }
}

void drawDistantBuildings(const SceneState& state, const Palette& p) {
    for (int i = 0; i < 23; ++i) {
        const float x = 262 + i * 33;
        const float w = 17 + sample(i * 2) * 29;
        const float h = 35 + sample(i * 2 + 1) * 76;
        const Color wall = mix(p.haze, p.concrete, sample(i + 9) * 0.55f);
        rectangle(x, 255, w, h, wall);
        rectangle(x + 4, 255 + h, w * 0.69f, 3, wall);
        for (int floor = 8; floor < h - 5; floor += 9) {
            for (int bay = 5; bay < w - 4; bay += 7) {
                const bool lit = state.night && sample(floor * 18 + i * 4 + bay) > 0.69f;
                rectangle(x + bay, 255 + floor, 3.3f, 2.4f, lit ? p.lamp : p.glass, lit ? 0.77f : 0.3f);
            }
        }
    }
}

void drawAvenue(const SceneState& state, const Palette& p) {
    gradient(0, 261, p.foliage, p.haze);
    avenueStrip(0, 1, -1.46f, 1.46f, p.sidewalk);
    avenueStrip(0, 1, -1.34f, -1.29f, mix(p.sidewalk, p.white, 0.27f));
    avenueStrip(0, 1, 1.24f, 1.28f, mix(p.sidewalk, p.white, 0.27f));
    for (int i = 0; i < 31; ++i) {
        const float t = i * 0.032f;
        const Color joint = mix(p.sidewalk, p.dark, 0.21f);
        avenueStrip(t, t + 0.003f, -1.45f, -1.01f, joint);
        avenueStrip(t, t + 0.003f, 1.01f, 1.45f, joint);
    }
    avenueStrip(0, 1, -1.02f, 1.02f, p.curb);
    for (int i = 0; i < 32; ++i) {
        const float t = i * 0.03125f;
        avenueStrip(t, t + 0.015f, -1.022f, -0.985f, p.dark, 0.71f);
        avenueStrip(t, t + 0.015f, 0.985f, 1.022f, p.dark, 0.71f);
    }
    avenueStrip(0, 1, -0.984f, 0.984f, p.asphalt);
    avenueStrip(0, 1, -0.979f, -0.965f, p.paint, 0.96f);
    avenueStrip(0, 1, 0.963f, 0.978f, p.paint, 0.96f);
    avenueStrip(0, 1, -0.80f, -0.58f, p.dark, state.rain ? 0.15f : 0.05f);
    avenueStrip(0, 1, 0.60f, 0.81f, p.glass, state.rain ? 0.27f : 0.06f);
    for (int i = 0; i < 15; ++i) {
        const float t = 0.012f + i * 0.064f;
        avenueStrip(t, t + 0.037f, -0.337f, -0.31f, p.paint);
        avenueStrip(t, t + 0.037f, 0.31f, 0.337f, p.paint);
    }
    if (state.rain) {
        for (int i = 0; i < 58; ++i) {
            const float t = 0.10f + 0.80f * sample(i * 2);
            const float area = sample(i * 2 + 1) * 1.78f - 0.89f;
            const Point surface = avenuePoint(t, area);
            const float scale = perspectiveScale(t);
            ellipse(surface, (10 + sample(i * 3) * 34) * scale, 2.7f * scale, p.haze, 0.17f);
        }
    }
}

struct Facade {
    Point nearBase, farBase, nearRoof, farRoof;

    Point at(float column, float floor) const {
        return tween(tween(nearBase, farBase, column), tween(nearRoof, farRoof, column), floor);
    }
};

void facadePanel(const Facade& wall, float from, float to, float low, float high,
                 Color fill, float alpha = 1) {
    polygon(fill, {wall.at(from, low), wall.at(to, low), wall.at(to, high), wall.at(from, high)}, alpha);
}

struct Office {
    float side, start, end, elevation, endWidth;
    int floors, bays, tint;
};

void drawFacade(const SceneState& state, const Palette& p, const Facade& wall,
                int floors, int bays, int tint) {
    const std::array<Color, 3> glassColors{{p.glass,
        mix(p.glass, p.foliage, 0.27f), mix(p.glass, p.dark, 0.26f)}};
    const Color glass = glassColors[tint];
    const Color structure = tint == 2 ? mix(p.concrete, p.dark, 0.20f) : p.concrete;
    facadePanel(wall, 0, 1, 0, 1, structure);
    const float floorHeight = 1.0f / floors;
    const float bayWidth = 1.0f / bays;
    for (int level = 0; level < floors; ++level) {
        const float bottom = (level + 0.13f) * floorHeight;
        const float top = (level + 0.92f) * floorHeight;
        for (int bay = 0; bay < bays; ++bay) {
            const float left = (bay + 0.09f) * bayWidth;
            const float right = (bay + 0.94f) * bayWidth;
            const float variation = sample(level * 11 + bay * 22 + tint * 19);
            const bool lit = state.night && (variation > 0.77f || (level == 0 && bay % 2 == 0));
            const Color pane = lit ? mix(p.brass, p.lamp, 0.65f + variation * 0.29f)
                                   : mix(glass, p.haze, variation * 0.32f + level * 0.007f);
            facadePanel(wall, left, right, bottom, top, pane);
            if (lit || (level + bay) % 4 == 0) {
                facadePanel(wall, left, right, top - floorHeight * 0.09f, top,
                            lit ? p.white : p.haze, 0.45f);
            }
        }
        const float slab = level * floorHeight;
        facadePanel(wall, 0, 1, slab, slab + floorHeight * 0.092f, p.dark, 0.59f);
    }
    if (!state.night) {
        polygon(p.white, {wall.at(0.06f, 0.58f), wall.at(0.20f, 0.41f),
                          wall.at(0.88f, 0.87f), wall.at(0.88f, 0.98f)}, 0.10f);
    }
    facadePanel(wall, 0, 0.035f, 0, 1, structure);
    facadePanel(wall, 0.971f, 1, 0, 1, structure);
    facadePanel(wall, 0, 1, 0.978f, 1, structure);
}

void drawOfficeBuildings(const SceneState& state, const Palette& p) {
    const std::array<Office, 10> offices{{
        {-1, 0.698f, 0.88f, 716, 91, 10, 4, 1},  {1, 0.683f, 0.86f, 706, 130, 10, 4, 0},
        {-1, 0.563f, 0.71f, 752, 171, 11, 4, 0}, {1, 0.559f, 0.70f, 630, 144, 9, 4, 1},
        {-1, 0.389f, 0.58f, 795, 176, 11, 5, 2}, {1, 0.405f, 0.57f, 815, 200, 12, 4, 2},
        {-1, 0.223f, 0.398f, 1090, 217, 16, 6, 0},{1, 0.208f, 0.418f, 936, 236, 13, 6, 0},
        {-1, 0.090f, 0.234f, 884, 228, 13, 5, 2},{1, 0.084f, 0.218f, 580, 223, 8, 5, 1}
    }};
    for (const Office& office : offices) {
        const Point nearEdge = avenuePoint(office.start, office.side * 1.40f);
        const Point farEdge = avenuePoint(office.end, office.side * 1.40f);
        const float closeScale = perspectiveScale(office.start);
        const Point nearRoof{nearEdge.x, nearEdge.y + office.elevation * closeScale};
        const Point farRoof{farEdge.x, farEdge.y + office.elevation * perspectiveScale(office.end)};
        const Facade side{nearEdge, farEdge, nearRoof, farRoof};
        const float projection = office.endWidth * closeScale * office.side;
        const Facade end{{nearEdge.x + projection, nearEdge.y + 11 * closeScale}, nearEdge,
                         {nearRoof.x + projection, nearRoof.y + 11 * closeScale}, nearRoof};
        drawFacade(state, p, end, office.floors, 4, office.tint);
        drawFacade(state, p, side, office.floors, office.bays, office.tint);
        if (office.start < 0.42f) {
            const float lobbyTop = 1.10f / office.floors;
            facadePanel(side, 0.17f, 0.66f, 0.0f, lobbyTop, p.dark);
            const Color door = state.night ? p.lamp : p.glass;
            facadePanel(side, 0.30f, 0.53f, 0.008f, lobbyTop * 0.83f, door, 0.67f);
            const Point a = side.at(0.13f, lobbyTop);
            const Point b = side.at(0.70f, lobbyTop);
            const float offset = -office.side * 17 * closeScale;
            polygon(p.concrete, {a, b, {b.x + offset, b.y - 8 * closeScale},
                                        {a.x + offset, a.y - 8 * closeScale}});
        }
        if (office.tint == 0 && office.start < 0.24f && office.side < 0) {
            facadePanel(side, 0.035f, 0.16f, 0.11f, 0.978f, mix(p.concrete, p.glass, 0.26f));
            facadePanel(side, 0.085f, 0.118f, 0.11f, 0.978f, p.glass);
        }
        if (office.tint == 0 && office.start < 0.24f && office.side > 0) {
            for (float level : {0.21f, 0.40f, 0.60f, 0.80f}) {
                const Point a = side.at(0.06f + 0.17f * level, level);
                const Point b = side.at(0.82f + 0.12f * level, level);
                const Point edgeA{a.x - 26 * closeScale, a.y - 10 * closeScale};
                const Point edgeB{b.x - 16 * closeScale, b.y - 6 * closeScale};
                polygon(p.concrete, {a, b, edgeB, edgeA});
                beam(edgeA, edgeB, 9 * closeScale, 6 * closeScale, mix(p.concrete, p.dark, 0.23f));
                for (float position : {0.12f, 0.24f, 0.65f, 0.79f}) {
                    const Point planter = tween(edgeA, edgeB, position);
                    ellipse({planter.x, planter.y + 5 * closeScale},
                            8 * closeScale, 5 * closeScale, p.leaves);
                }
            }
        }
    }
}

void drawTree(const Palette& p, Point base, float scale, int seed) {
    ellipse({base.x + 18 * scale, base.y - 1}, 48 * scale, 8 * scale, p.dark, 0.30f);
    beam(base, {base.x + 4 * scale, base.y + 109 * scale}, 13 * scale, 5 * scale, p.trunk);
    beam({base.x + 2 * scale, base.y + 55 * scale},
         {base.x - 28 * scale, base.y + 111 * scale}, 7 * scale, 3 * scale, p.trunk);
    beam({base.x + 2 * scale, base.y + 60 * scale},
         {base.x + 33 * scale, base.y + 118 * scale}, 7 * scale, 2 * scale, p.trunk);
    ellipse({base.x + 4 * scale, base.y + 116 * scale}, 62 * scale, 35 * scale, p.foliage);
    for (int i = 0; i < 20; ++i) {
        const float x = (sample(seed + i * 4) - 0.5f) * 112 * scale;
        const float y = (89 + sample(seed + i * 4 + 1) * 64) * scale;
        const float size = (15 + sample(seed + i * 4 + 2) * 17) * scale;
        ellipse({base.x + x, base.y + y}, size, size * 0.80f,
                mix(p.foliage, p.leaves, 0.32f + sample(seed + i * 4 + 3) * 0.61f));
    }
}

void drawStreetPlanting(const Palette& p) {
    avenueStrip(0, 0.99f, 1.15f, 1.31f, mix(p.curb, p.dark, 0.30f));
    avenueStrip(0, 0.99f, 1.168f, 1.31f, p.foliage);
    for (int i = 26; i >= 0; --i) {
        const float depth = 0.13f + i * 0.031f;
        const float scale = perspectiveScale(depth);
        const Point garden = avenuePoint(depth, 1.236f);
        ellipse({garden.x, garden.y + 13 * scale}, 42 * scale, 17 * scale, p.foliage);
        ellipse({garden.x - 7 * scale, garden.y + 23 * scale}, 33 * scale, 14 * scale,
                mix(p.foliage, p.leaves, 0.44f + 0.45f * sample(i)));
    }
    for (int i = 0; i < 8; ++i) {
        const float depth = 0.85f - i * 0.088f;
        const Point left = avenuePoint(depth, -1.26f);
        const Point right = avenuePoint(depth + 0.024f, 1.35f);
        const float scale = perspectiveScale(depth);
        drawTree(p, left, scale, 20 + 91 * i);
        if (i != 7) {
            drawTree(p, right, scale * 1.2f, 177 + 15 * i);
        }
    }
}

void drawStreetlights(const SceneState& state, const Palette& p) {
    const Color post = mix(p.dark, p.concrete, state.night ? 0.58f : 0.23f);
    for (float side : {-1.0f, 1.0f}) {
        for (int i = 0; i < 7; ++i) {
            const float depth = 0.90f - i * 0.107f + (side < 0 ? 0.030f : 0);
            const float scale = perspectiveScale(depth);
            const Point base = avenuePoint(depth, side * 1.065f);
            const Point top{base.x, base.y + 256 * scale};
            const Point arm{top.x - side * 58 * scale, top.y + 24 * scale};
            beam(base, top, 8 * scale, 4.2f * scale, post);
            beam(top, {top.x - side * 20 * scale, top.y + 18 * scale},
                 4.2f * scale, 3.2f * scale, post);
            beam({top.x - side * 20 * scale, top.y + 18 * scale}, arm,
                 3.2f * scale, 2.7f * scale, post);
            if (state.night) {
                ellipse(arm, 30 * scale, 24 * scale, p.lamp, 0.14f);
                ellipse(arm, 19 * scale, 14 * scale, p.lamp, 0.15f);
                if (state.rain) {
                    const Point wetSurface = avenuePoint(depth, side * 0.86f);
                    ellipse(wetSurface, 26 * scale, 19 * scale, p.lamp, 0.16f);
                }
            }
            ellipse(arm, 13 * scale, 3.9f * scale, state.night ? p.lamp : p.white);
        }
    }
}

void streetLabel(float x, float y, float size, const char* text, Color fill) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(size, size, 1);
    color(fill);
    glLineWidth(1.8f);
    for (const char* character = text; *character; ++character) {
        glutStrokeCharacter(GLUT_STROKE_ROMAN, *character);
    }
    glPopMatrix();
}

void drawStreetSign(const SceneState& state, const Palette& p) {
    const Point base = avenuePoint(0.255f, -1.16f);
    constexpr float signWidth = 128;
    constexpr float letteringScale = 0.089f;
    const char* label = "GULSHAN AVENUE";
    const float letteringWidth = glutStrokeLength(
        GLUT_STROKE_ROMAN, reinterpret_cast<const unsigned char*>(label)) * letteringScale;
    const float x = base.x - signWidth / 2;
    const float y = base.y + 74;
    beam(base, {base.x, y + 32}, 5.5f, 4.3f, p.curb);
    rectangle(x, y, signWidth, 38, p.curb);
    rectangle(x + 2, y + 2, signWidth - 4, 34, state.night ? rgb(27, 72, 75) : rgb(43, 100, 91));
    streetLabel(x + (signWidth - letteringWidth) / 2, y + 14, letteringScale, label, p.white);
}

void drawPrivateCar(const SceneState& state, const Palette& p, Point center, float scale, Color paint,
                    float alpha) {
    if (state.night) {
        paint = mix(paint, p.dark, 0.40f);
    }
    const Color shadow = mix(paint, p.dark, 0.68f);
    const Color roof = mix(paint, p.white, 0.43f);
    const Color glass = mix(p.glass, p.dark, 0.48f);
    const Color brake = state.night ? rgb(255, 91, 75) : rgb(202, 75, 73);
    glPushMatrix();
    glTranslatef(center.x, center.y, 0);
    glScalef(scale, scale, 1);
    if (state.rain) {
        ellipse({0, -19}, 44, 17, roof, 0.20f * alpha);
        if (state.night) {
            ellipse({-39, -24}, 8, 20, brake, 0.21f * alpha);
            ellipse({39, -24}, 8, 20, brake, 0.21f * alpha);
        }
    }
    ellipse({0, -2}, 62, 13, p.dark, 0.48f * alpha);
    rectangle(-51, -6, 16, 20, p.dark, alpha);
    rectangle(35, -6, 16, 20, p.dark, alpha);
    polygon(shadow, {{-56, 5}, {-58, 28}, {-47, 43}, {-30, 65}, {-21, 70},
                     {22, 70}, {32, 63}, {49, 42}, {58, 30}, {57, 7}}, alpha);
    polygon(roof, {{-47, 42}, {-32, 63}, {-23, 68}, {23, 68}, {32, 62}, {46, 42}}, alpha);
    polygon(glass, {{-39, 43}, {-28, 60}, {-20, 63}, {20, 63}, {29, 59}, {39, 43}}, alpha);
    polygon(p.haze, {{-33, 45}, {-25, 59}, {-16, 60}, {-23, 45}}, 0.31f * alpha);
    polygon(paint, {{-54, 12}, {-55, 29}, {-47, 40}, {47, 40}, {54, 29}, {53, 12}}, alpha);
    beam({-50, 31}, {50, 31}, 2, 2, roof, 0.61f * alpha);
    rectangle(-12, 19, 24, 6, p.white, alpha);
    rectangle(-49, 9, 98, 4, shadow, alpha);
    for (float x : {-45.0f, 45.0f}) {
        if (state.night) {
            ellipse({x, 26}, 14, 9, brake, 0.23f * alpha);
        }
        rectangle(x - 8, 24, 16, 5.5f, brake, alpha);
    }
    glPopMatrix();
}

void drawTraffic(const SceneState& state, const Palette& p) {
    struct Car { float lane, offset; int red, green, blue; };
    const std::array<Car, 9> cars{{
        {-0.65f, 0.11f, 52, 72, 103}, {-0.65f, 0.46f, 231, 217, 175}, {-0.65f, 0.78f, 107, 139, 142},
        { 0.00f, 0.24f, 169, 181, 188},{ 0.00f, 0.57f, 158, 90, 86},  { 0.00f, 0.88f, 73, 112, 137},
        { 0.66f, 0.07f, 229, 231, 219},{ 0.66f, 0.40f, 166, 123, 83}, { 0.66f, 0.68f, 117, 139, 154}
    }};
    std::array<float, cars.size()> depths{};
    std::array<unsigned, cars.size()> order{};
    for (unsigned i = 0; i < cars.size(); ++i) {
        order[i] = i;
        depths[i] = wrap(state.trafficPhase + cars[i].offset);
    }
    std::sort(order.begin(), order.end(), [&depths](unsigned a, unsigned b) {
        return depths[a] > depths[b];
    });
    for (unsigned index : order) {
        const Car& car = cars[index];
        const float t = depths[index];
        const float opacity = std::min(1.0f, std::min(t * 20, (1.0f - t) * 17));
        drawPrivateCar(state, p, avenuePoint(t, car.lane), perspectiveScale(t),
                       rgb(car.red, car.green, car.blue), opacity);
    }
}

void drawRain(const SceneState& state, const Palette& p) {
    for (int i = 0; i < 235; ++i) {
        const float speed = 0.78f + sample(i * 4) * 0.44f;
        const float y = height * wrap(sample(i * 4 + 1) - state.rainPhase * speed);
        const float x = width * wrap(sample(i * 4 + 2) - y / 6300.0f);
        const float length = 7 + 18 * speed;
        beam({x, y}, {x - length * 0.23f, y + length}, 0.50f, 1.1f, p.white,
             0.20f + sample(i * 4 + 3) * 0.34f);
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
    const float travel = elapsedSeconds * 0.092f * state.speedMultiplier;
    state.trafficPhase = wrap(state.trafficPhase + travel);
    if (state.rain) {
        state.rainPhase += elapsedSeconds * 0.92f;
    }
}

void draw(const SceneState& state) {
    GLint previousMode = GL_MODELVIEW;
    glGetIntegerv(GL_MATRIX_MODE, &previousMode);
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_POLYGON_BIT | GL_LINE_BIT);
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

    const Palette palette = scenePalette(state);
    drawSky(state, palette);
    drawDistantBuildings(state, palette);
    drawAvenue(state, palette);
    drawOfficeBuildings(state, palette);
    drawStreetPlanting(palette);
    drawStreetlights(state, palette);
    drawTraffic(state, palette);
    drawStreetSign(state, palette);
    if (state.rain) {
        drawRain(state, palette);
    }

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(previousMode);
    glPopAttrib();
}

}  // namespace gulshan

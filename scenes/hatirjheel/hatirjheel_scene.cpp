#include "hatirjheel.h"
#include "hatirjheel_sound.h"

#include <GL/glut.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace HatirjheelScene {

hatirjheel::SceneState scene;
int previousTick = 0;
bool soundEnabled = true;
bool soundPlaying = false;

void refreshSound() {
    if (soundEnabled) {
        soundPlaying = hatirjheel::playAmbientSound(scene.rain);
    } else {
        hatirjheel::stopAmbientSound();
        soundPlaying = false;
    }
}

void textAt(float x, float y, const char* text) {
    glRasterPos2f(x, y);
    for (const char* c = text; *c; ++c) {
        glutBitmapCharacter(GLUT_BITMAP_8_BY_13, *c);
    }
}

void drawControls() {
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    const int width = viewport[2];
    const int height = viewport[3];
    if (width < 354 || height < 130) {
        return;
    }
    const char* wideControls = "D Day/Night   R Rain   M Sound   Up/Down Speed";
    const char* modeControls = "D Day/Night   R Rain   M Sound";
    const char* speedControls = "Up/Down Traffic speed";
    const bool stacked = width < 416;
    const char* controls = stacked ? modeControls : wideControls;
    const char* audio = soundEnabled ? (soundPlaying ? "Sound on" : "No audio") : "Muted";
    char status[64];
    std::snprintf(status, sizeof(status), "%s | %s | %.2fx speed | %s",
                  scene.night ? "Night" : "Day", scene.rain ? "Rain" : "Clear",
                  scene.speedMultiplier, audio);

    constexpr int margin = 15;
    constexpr int pad = 10;
    const int menuWidth = 8 * static_cast<int>(std::max(std::strlen(controls), std::strlen(status)));
    const int panelRight = std::min(width - margin, margin + menuWidth + 2 * pad);
    const int panelTop = height - margin;
    const int panelHeight = stacked ? 66 : 49;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.05f, 0.10f, 0.16f, 0.85f);
    glRecti(margin, panelTop - panelHeight, panelRight, panelTop);
    glDisable(GL_BLEND);

    glColor3f(0.94f, 0.97f, 0.97f);
    textAt(margin + pad, panelTop - 18, controls);
    if (stacked) {
        textAt(margin + pad, panelTop - 35, speedControls);
    }
    glColor3f(0.72f, 0.85f, 0.88f);
    textAt(margin + pad, panelTop - panelHeight + 13, status);
}

void display() {
    glClearColor(0.035f, 0.058f, 0.09f, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    hatirjheel::draw(scene);
    drawControls();
    glutSwapBuffers();
}

void reshape(int width, int height) {
    if (width <= 0 || height <= 0) {
        return;
    }
    const double scale = std::min(static_cast<double>(width) / hatirjheel::width,
                                  static_cast<double>(height) / hatirjheel::height);
    const int viewWidth = std::max(1, static_cast<int>(std::round(hatirjheel::width * scale)));
    const int viewHeight = std::max(1, static_cast<int>(std::round(hatirjheel::height * scale)));
    glViewport((width - viewWidth) / 2, (height - viewHeight) / 2, viewWidth, viewHeight);
}

void keyboard(unsigned char key, int, int) {
    switch (key) {
        case 'd':
        case 'D':
            scene.night = !scene.night;
            break;
        case 'r':
        case 'R':
            scene.rain = !scene.rain;
            refreshSound();
            break;
        case 'm':
        case 'M':
            soundEnabled = !soundEnabled;
            refreshSound();
            break;
        case 27:
            hatirjheel::stopAmbientSound();
            std::exit(EXIT_SUCCESS);
        default:
            return;
    }
    glutPostRedisplay();
}

void specialKey(int key, int, int) {
    switch (key) {
        case GLUT_KEY_UP:
            hatirjheel::adjustSpeed(scene, 0.25f);
            break;
        case GLUT_KEY_DOWN:
            hatirjheel::adjustSpeed(scene, -0.25f);
            break;
        default:
            return;
    }
    glutPostRedisplay();
}

void tick(int) {
    const int now = glutGet(GLUT_ELAPSED_TIME);
    const float seconds = std::min(0.05f, (now - previousTick) / 1000.0f);
    previousTick = now;
    hatirjheel::update(scene, seconds);
    glutPostRedisplay();
    // Shared main.cpp schedules the next timer.
}

void activate() {
    previousTick = glutGet(GLUT_ELAPSED_TIME);
    refreshSound();
}

void deactivate() {
    hatirjheel::stopAmbientSound();
    soundPlaying = false;
}
} // namespace HatirjheelScene


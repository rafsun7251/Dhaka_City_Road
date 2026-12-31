// Dhaka City Road: single-window controller for all five original scenes.
#include <GL/freeglut.h>
#include <cstdlib>
#include "scenes/shahbag/Shahbag_Mor.h"
#include "scenes/ahsanmanzil/ahsanmanzil.h"
#include "scenes/airport/airport.h"
#include "scenes/gulshan/gulshan_scene.h"
#include "scenes/hatirjheel/hatirjheel_scene.h"

int currentScene = 0; // 0 = intro menu; 1-5 = original scenes
int windowWidth = 1280, windowHeight = 800;
bool closing = false;

const char* titles[] = {
    "Dhaka City Road | Intro - Select a Scene (1-5)",
    "Dhaka City Road | Scene 01 - Shahbag Mor | 1-5 switch | F1 menu",
    "Dhaka City Road | Scene 02 - Ahsan Manzil | 1-5 switch | F1 menu",
    "Dhaka City Road | Scene 03 - Airport Road | 1-5 switch | F1 menu",
    "Dhaka City Road | Scene 04 - Gulshan | 1-5 switch | F1 menu",
    "Dhaka City Road | Scene 05 - Hatirjheel | 1-5 switch | F1 menu"
};

// Scene 0 is a keyboard/mouse welcome menu. It uses only OpenGL/FreeGLUT
// primitives, so no image, font file, or extra library is required.
namespace IntroMenu {
    const int width = 1280, height = 800;
    const int left = 56, right = 1224, firstTop = 174, rowHeight = 98, rowGap = 9;
    int hovered = 0;

    struct RGB { float r, g, b; };
    struct SceneEntry {
        const char* name;
        const char* line1;
        const char* line2;
        const char* line3;
    };
    const SceneEntry entries[5] = {
        {"Shahbag Mor", "D  Day / Night     R  Rain     M  Sound",
         "Up / Down  Traffic speed", ""},
        {"Ahsan Manzil", "Space  Pause / Resume     N  Moving clouds",
         "Left click  Speed (1x / 2x / 3x)     Right click  Reset", "Q  Exit"},
        {"Airport Road", "D  Day     N  Night     R  Rain     M  Sound",
         "Space / P / F  Pause / Resume     Arrows / +/-  Speed",
         "A  Airplane     V  Vehicles     S  Sign     H  Help     0  Reset"},
        {"Gulshan", "D  Day / Night     R  Rain     M  Sound",
         "Up / Down  Traffic speed", ""},
        {"Hatirjheel", "D  Day / Night     R  Rain     M  Sound",
         "Up / Down  Traffic speed", ""}
    };

    // GL viewport coordinates are bottom-left; GLUT mouse coordinates are
    // top-left. Both rendering and hit-testing use this same fitting function.
    void viewport(int w, int h, int& vx, int& vy, int& vw, int& vh)
    {
        vw = w; vh = w * height / width;
        if (vh > h) { vh = h; vw = h * width / height; }
        if (vw < 1) vw = 1;
        if (vh < 1) vh = 1;
        vx = (w - vw) / 2;
        vy = (h - vh) / 2;
    }

    void reshape(int w, int h)
    {
        int vx, vy, vw, vh;
        viewport(w, h, vx, vy, vw, vh);
        glViewport(vx, vy, vw, vh);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0, width, height, 0, -1, 1);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
    }

    void rect(float x1, float y1, float x2, float y2, RGB c)
    {
        glColor3f(c.r, c.g, c.b);
        glBegin(GL_QUADS);
        glVertex2f(x1, y1); glVertex2f(x2, y1);
        glVertex2f(x2, y2); glVertex2f(x1, y2);
        glEnd();
    }

    // Scalable GLUT stroke text fits the layout even if the window is resized.
    // A nominal size is approximately the height of a Roman capital letter.
    void text(float x, float y, const char* label, float size, RGB color,
              float maxWidth = 1000, float lineWeight = 1.5f)
    {
        if (!label || !*label) return;
        const unsigned char* bytes = reinterpret_cast<const unsigned char*>(label);
        float scale = size / 100.0f;
        float length = static_cast<float>(glutStrokeLength(GLUT_STROKE_ROMAN, bytes));
        if (length > 0 && length * scale > maxWidth)
            scale = maxWidth / length;
        glColor3f(color.r, color.g, color.b);
        glLineWidth(lineWeight);
        glPushMatrix();
        glTranslatef(x, y, 0);
        glScalef(scale, -scale, 1);
        for (const unsigned char* ch = bytes; *ch; ++ch)
            glutStrokeCharacter(GLUT_STROKE_ROMAN, *ch);
        glPopMatrix();
        glLineWidth(1.0f);
    }

    int hitTest(int mouseX, int mouseY, int w, int h)
    {
        int vx, vy, vw, vh;
        viewport(w, h, vx, vy, vw, vh);
        int top = h - vy - vh;
        if (mouseX < vx || mouseX >= vx + vw ||
            mouseY < top || mouseY >= top + vh) return 0;
        float x = (mouseX - vx) * static_cast<float>(width) / vw;
        float y = (mouseY - top) * static_cast<float>(height) / vh;
        if (x < left || x > right) return 0;
        for (int i = 0; i < 5; ++i) {
            float row = firstTop + i * (rowHeight + rowGap);
            if (y >= row && y <= row + rowHeight) return i + 1;
        }
        return 0;
    }

    void display()
    {
        const RGB white = {0.94f, 0.97f, 0.98f};
        const RGB muted = {0.72f, 0.81f, 0.86f};
        const RGB accent = {0.33f, 0.86f, 0.76f};
        const RGB gold = {1.0f, 0.79f, 0.31f};

        // Gradient background and a small geometric road mark.
        glBegin(GL_QUADS);
        glColor3f(0.045f, 0.11f, 0.16f);
        glVertex2f(0,0); glVertex2f(width,0);
        glColor3f(0.075f, 0.18f, 0.23f);
        glVertex2f(width,height); glVertex2f(0,height);
        glEnd();
        rect(left, 39, left+6, 103, accent);
        text(80, 82, "DHAKA CITY ROAD", 43, white, 850, 3.0f);
        text(81, 119, "Press 1-5 or click a scene to begin.", 18, muted, 900, 1.5f);

        // Top-right miniature perspective road: drawn with ordinary GL lines.
        glColor3f(0.26f, 0.48f, 0.51f);
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        glVertex2f(1133,43); glVertex2f(1012,121);
        glVertex2f(1133,43); glVertex2f(1222,121);
        glEnd();
        glColor3f(gold.r, gold.g, gold.b);
        glLineWidth(3.0f);
        glBegin(GL_LINES);
        glVertex2f(1133,52); glVertex2f(1131,65);
        glVertex2f(1129,77); glVertex2f(1126,98);
        glVertex2f(1124,109); glVertex2f(1122,121);
        glEnd();
        glLineWidth(1.0f);

        text(left, 158, "SELECT SCENE", 14, accent, 420, 1.6f);
        text(500, 158, "SCENE CONTROLS", 14, accent, 690, 1.6f);

        for (int i = 0; i < 5; ++i) {
            const int y = firstTop + i * (rowHeight + rowGap);
            const bool over = hovered == i + 1;
            RGB border = over ? accent : RGB{0.19f,0.32f,0.38f};
            RGB fill = over ? RGB{0.11f,0.30f,0.34f} : RGB{0.09f,0.19f,0.24f};
            rect(left, y, right, y+rowHeight, border);
            rect(left+1.5f, y+1.5f, right-1.5f, y+rowHeight-1.5f, fill);
            if (over) rect(left, y, left+5, y+rowHeight, gold);

            rect(77, y+19, 145, y+79, over ? gold : RGB{0.16f,0.35f,0.39f});
            char key[] = {static_cast<char>('1'+i), '\0'};
            text(99, y+63, key, 37,
                 over ? RGB{0.07f,0.16f,0.19f} : white, 45, 2.8f);
            text(170, y+58, entries[i].name, 28, white, 300, 2.3f);
            rect(475, y+15, 476.5f, y+rowHeight-15, RGB{0.25f,0.40f,0.44f});
            if (*entries[i].line3) {
                text(500, y+26, entries[i].line1, 16, white, 699, 1.5f);
                text(500, y+53, entries[i].line2, 16, muted, 699, 1.5f);
                text(500, y+80, entries[i].line3, 16, muted, 699, 1.5f);
            } else {
                text(500, y+38, entries[i].line1, 17, white, 699, 1.5f);
                text(500, y+68, entries[i].line2, 17, muted, 699, 1.5f);
            }
        }

        rect(left, 725, right, 726.5f, RGB{0.25f,0.40f,0.44f});
        text(left, 756, "F1 / Backspace  Return to intro", 16, muted, 575, 1.5f);
        text(650, 756, "1-5  Switch scenes     Esc  Exit", 16, muted, 574, 1.5f);
        glutSwapBuffers();
    }
} // namespace IntroMenu

// Stop audio before another scene begins. Keep each scene's variables intact.
void deactivateScene()
{
    switch (currentScene) {
        case 1: ShahbagScene::deactivate(); break;
        case 3: AirportRoad::deactivate(); break;
        case 4: GulshanScene::deactivate(); break;
        case 5: HatirjheelScene::deactivate(); break;
    }
}

void reshape(int w, int h)
{
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    windowWidth = w;
    windowHeight = h;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    switch (currentScene) {
        case 0: IntroMenu::reshape(w, h); break;
        case 1: ShahbagScene::reshape(w, h); break;
        case 2: AhsanScene::reshape(w, h); break;
        case 3: AirportRoad::reshape(w, h); break;
        case 4: GulshanScene::reshape(w, h); break;
        case 5: HatirjheelScene::reshape(w, h); break;
    }
}

void activateScene()
{
    glutSetWindowTitle(titles[currentScene]);
    if (currentScene == 0) IntroMenu::hovered = 0;
    switch (currentScene) {
        case 1: ShahbagScene::activate(); break;
        case 3: AirportRoad::initialize(); break;
        case 4: GulshanScene::activate(); break;
        case 5: HatirjheelScene::activate(); break;
    }
    reshape(windowWidth, windowHeight);
    glutPostRedisplay();
}

void switchScene(int nextScene)
{
    if (nextScene < 0 || nextScene > 5 || nextScene == currentScene) return;
    deactivateScene();
    currentScene = nextScene;
    activateScene();
}

// Reset the OpenGL state shared by the scenes and preserve their aspect ratios.
void display()
{
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glDisable(GL_FOG);
    glDisable(GL_ALPHA_TEST);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glLineWidth(1);
    glPointSize(1);
    glColor4f(1, 1, 1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // The original display functions clear and swap buffers themselves.
    // Scissor keeps their clear/background inside their own viewport.
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    glScissor(viewport[0], viewport[1], viewport[2], viewport[3]);
    glEnable(GL_SCISSOR_TEST);
    switch (currentScene) {
        case 0: IntroMenu::display(); break;
        case 1: ShahbagScene::display(); break;
        case 2: AhsanScene::display(); break;
        case 3: AirportRoad::display(); break;
        case 4: GulshanScene::display(); break;
        case 5: HatirjheelScene::display(); break;
    }
    glDisable(GL_SCISSOR_TEST);
}

// Exactly ONE recurring timer: the active scene alone advances.
void timer(int)
{
    if (closing) return;
    switch (currentScene) {
        case 1: ShahbagScene::update(0); break;
        case 2: AhsanScene::timer(0); break;
        case 3: AirportRoad::update(0); break;
        case 4: GulshanScene::tick(0); break;
        case 5: HatirjheelScene::tick(0); break;
    }
    // The intro is static; redraw it only on entry, resize or hover.
    if (currentScene != 0) glutPostRedisplay();
    glutTimerFunc(currentScene == 0 || currentScene == 1 ? 40 : 16, timer, 0);
}

void closeScene()
{
    if (closing) return;
    closing = true;
    deactivateScene();
}

void keyboard(unsigned char key, int x, int y)
{
    // Scene numbers are reserved globally; 0 remains Airport's reset key.
    if (key >= '1' && key <= '5') {
        switchScene(key - '0');
        return;
    }
    if (key == 8) { // Backspace returns from any scene, preserving its state.
        switchScene(0);
        return;
    }
    if (key == 27 || (currentScene == 2 && (key == 'q' || key == 'Q'))) {
        closeScene();
        glutLeaveMainLoop();
        return;
    }

    switch (currentScene) {
        case 1: ShahbagScene::handleKeypress(key, x, y); break;
        case 2: AhsanScene::keyboard(key, x, y); break;
        case 3: AirportRoad::handleKeypress(key, x, y); break;
        case 4: GulshanScene::keyboard(key, x, y); break;
        case 5: HatirjheelScene::keyboard(key, x, y); break;
    }
    glutPostRedisplay();
}

void specialKey(int key, int x, int y)
{
    if (key == GLUT_KEY_F1) {
        switchScene(0);
        return;
    }
    switch (currentScene) {
        case 1: ShahbagScene::SpecialInput(key, x, y); break;
        case 3: AirportRoad::SpecialInput(key, x, y); break;
        case 4: GulshanScene::specialKey(key, x, y); break;
        case 5: HatirjheelScene::specialKey(key, x, y); break;
    }
}

void mouse(int button, int state, int x, int y)
{
    if (currentScene == 0) {
        if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
            int selected = IntroMenu::hitTest(x, y, windowWidth, windowHeight);
            if (selected != 0) switchScene(selected);
        }
        return;
    }
    if (currentScene == 2) AhsanScene::mouse(button, state, x, y);
}

void passiveMotion(int x, int y)
{
    if (currentScene != 0) return;
    int selected = IntroMenu::hitTest(x, y, windowWidth, windowHeight);
    if (selected != IntroMenu::hovered) {
        IntroMenu::hovered = selected;
        glutPostRedisplay();
    }
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(windowWidth, windowHeight);
    glutInitWindowPosition(50, 40);
    glutCreateWindow(titles[currentScene]);
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKey);
    glutMouseFunc(mouse);
    glutPassiveMotionFunc(passiveMotion);
    glutCloseFunc(closeScene);

    activateScene();
    glutTimerFunc(40, timer, 0);
    glutMainLoop();
    closeScene();
    return EXIT_SUCCESS;
}

// Dhaka City Road - Scene 01, Shahbag Mor
// Tahsin Ahmed Bhuiyan | 21-45425-3
#include <windows.h>
#include <GL/glut.h>
#include <math.h>
#include <stdlib.h>
#include "Shahbag_Mor.h"
#include "Shahbag_Mor_sound.h"

#define PI 3.14159265358979323846

namespace ShahbagScene {

GLfloat position = 0.0f;
GLfloat speed = 4.0f;
int drop = 0;
bool night = false;
bool rain = false;
bool soundOn = true;

void init() {
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, 1600, 0, 900);
    glMatrixMode(GL_MODELVIEW);
}

void renderBitmapString(float x, float y, const char *str) {
    glRasterPos2f(x, y);
    for (const char *c = str; *c != '\0'; c++) {
        if (glutGet(GLUT_WINDOW_WIDTH) >= 1500)
            glutBitmapCharacter(GLUT_BITMAP_TIMES_ROMAN_24, *c);
        else if (glutGet(GLUT_WINDOW_WIDTH) >= 1150)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
        else
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
    }
}

// Set a darker colour for outdoor objects at night or in the rain.
void colour(int r, int g, int b) {
    if (night) {
        glColor3ub(r*46/100, g*53/100, b*62/100+15);
    }
    else if (rain) {
        glColor3ub(r*89/100, g*92/100, b*92/100+7);
    }
    else {
        glColor3ub(r,g,b);
    }
}

void quad(float a,float b,float c,float d,float e,float f,float g,float h) {
    glBegin(GL_QUADS);
    glVertex2f(a,b); glVertex2f(c,d);
    glVertex2f(e,f); glVertex2f(g,h);
    glEnd();
}

void box(float x,float y,float w,float h) {
    glBegin(GL_QUADS);
    glVertex2f(x,y);
    glVertex2f(x+w,y);
    glVertex2f(x+w,y+h);
    glVertex2f(x,y+h);
    glEnd();
}

void line(float x,float y,float a,float b,float width) {
    glLineWidth(width);
    glBegin(GL_LINES);
    glVertex2f(x,y);
    glVertex2f(a,b);
    glEnd();
}

void circle(float x,float y,float radius) {
    int triangleAmount = 48;
    GLfloat twicePi = 2.0f * PI;
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x,y);
    for (int i=0; i<=triangleAmount; i++) {
        glVertex2f(x+radius*cos(i*twicePi/triangleAmount),
                   y+radius*sin(i*twicePi/triangleAmount));
    }
    glEnd();
}

void oval(float x,float y,float w,float h) {
    glPushMatrix();
    glTranslatef(x,y,0);
    glScalef(w,h,1);
    circle(0,0,1);
    glPopMatrix();
}

void cloud(float x,float y) {
    oval(x,y,110,12);
    oval(x-45,y+10,37,21);
    oval(x,y+21,46,34);
    oval(x+46,y+11,32,22);
}

void drawSky() {
    glBegin(GL_QUADS);
    if (night) { glColor3ub(65,90,126); }
    else if (rain) { glColor3ub(215,228,232); }
    else { glColor3ub(221,245,251); }
    glVertex2f(0,260); glVertex2f(1600,260);
    if (night) { glColor3ub(16,30,61); }
    else if (rain) { glColor3ub(130,155,171); }
    else { glColor3ub(117,199,246); }
    glVertex2f(1600,685); glVertex2f(0,685);
    glEnd();

    if (rain) {
        colour(185,201,211);
        for (int i=0; i<10; i++) { cloud(i*185,603+(i*73)%62); }
        colour(213,224,229);
        cloud(315,557); cloud(740,538); cloud(1160,568);
    }
    else if (night) {
        glColor3ub(237,248,255);
        for (int i=0; i<65; i++) {
            circle((i*137)%1600,502+(i*i*31)%181,1+i%2);
        }
        circle(736,606,39);
        glColor3ub(24,40,72);
        circle(749,616,35);
    }
    else {
        glColor3ub(255,204,54);
        circle(736,606,43);
        for (int i=0; i<12; i++) {
            float angle = i*2.0f*PI/12;
            line(736+51*cos(angle),606+51*sin(angle),
                 736+63*cos(angle),606+63*sin(angle),4);
        }
        glColor3ub(255,255,255);
        cloud(265,586); cloud(1149,600);
        cloud(1430,536);
    }

    colour(191,212,217);
    for (int i=0; i<19; i++) {
        box(i*90,267,79,118+(i*53)%124);
    }
    if (night) {
        glColor3ub(248,209,139);
        for (int i=0; i<19; i++) {
            for (int j=0; j<3; j++) {
                box(i*90+11+j*22,356+(i*53)%124,10,13);
            }
        }
    }
}

void tree(float x,float y,float size) {
    colour(102,79,57);
    box(x-8,293,16,y-293);
    line(x,y-56,x-40,y,5);
    line(x,y-56,x+37,y+8,5);
    glPushMatrix();
    glTranslatef(x,y,0);
    glScalef(size,size,1);
    colour(71,120,102); oval(-40,0,54,53);
    colour(91,140,102); oval(37,8,54,53);
    colour(128,173,104); oval(0,43,54,53);
    glPopMatrix();
}

void drawMuseum() {
    for (int i=0; i<6; i++) {
        int x=50+i*107;
        colour(215,177,133); oval(x,476,54,53);
        colour(104,94,87); oval(x,477,44,38);
    }
    colour(239,214,171); box(0,292,647,184);
    colour(94,117,124);
    if (night) { glColor3ub(238,193,117); }
    box(0,295,635,97);
    colour(237,198,151);
    for (int i=0; i<14; i++) {
        box(i*47,292,13,111);
    }
    colour(249,222,175); box(0,350,640,11);
    colour(64,86,92); line(457,474,457,581,5);
    colour(20,130,103); box(460,529,76,50);
    colour(203,71,64); circle(497,554,14);
}

void drawRoad() {
    colour(117,134,146); box(0,0,1600,278);
    colour(207,186,157); box(0,264,1600,37);
    colour(243,244,238);
    for (int i=0; i<8; i++) {
        int x=960+i*94;
        quad(x,0,x+46,0,x+196,79,x+154,79);
    }
    colour(220,229,231);
    for (int i=0; i<12; i++) { box(18+149*i,110,69,6); }
    if (rain) {
        colour(157,180,193);
        for (int i=0; i<29; i++) {
            oval((i*367)%1610,25+(i*37)%147,18+i%46,2+i%3);
        }
    }
}

// Each pillar has a shaded side and a light side.
void pillar(float x,float top,float w) {
    colour(175,165,156);
    quad(x-w,top-250,x-18,top-14,x+3,top,x+8,321);
    glBegin(GL_TRIANGLES);
    glVertex2f(x-w,top-250);
    glVertex2f(x+8,321);
    glVertex2f(x-w,321);
    glEnd();
    if (night) { glColor3ub(232,214,177); }
    else { colour(255,244,219); }
    quad(x+3,top,x+21,top-12,x+23,401,x+8,321);
    glBegin(GL_TRIANGLES);
    glVertex2f(x+8,321);
    glVertex2f(x+23,401);
    glVertex2f(x+w,321);
    glEnd();
}

void drawMonument() {
    colour(169,88,70); oval(980.5f,247,403.5f,66);
    colour(240,221,190); oval(980.5f,260.5f,403.5f,58.5f);
    colour(118,164,91); oval(980,263,391,52);
    pillar(972,631,60);
    pillar(913,557,46);
    pillar(1038,575,46);
    colour(179,159,143); box(815,291,323,31);
    for (int i=0; i<42; i++) {
        int x=658+i*15;
        float y=247+0.00019f*(x-974)*(x-974);
        if (i%3==0) { colour(226,172,104); }
        else { colour(211,200,126); }
        circle(x,y+3*sin(i),3);
    }
    colour(229,235,228);
    for (int i=0; i<40; i++) {
        int x=601+i*19;
        float y=219+0.00028f*(x-974)*(x-974);
        float nextY=219+0.00028f*(x+19-974)*(x+19-974);
        line(x,y,x,y+29,3);
        line(x,y+29,x+19,nextY+29,4);
    }
}

void drawSignal() {
    colour(48,72,87); box(1310,252,11,280);
    colour(36,59,76); box(1287,310,56,125);
    colour(190,97,84); circle(1315,410,16);
    colour(218,176,74); circle(1315,370,16);
    glColor3ub(55,197,139); circle(1315,330,16);
    colour(38,77,97); box(1317,479,58,7);
    glColor3ub(22,75,121); box(1353,451,221,64);
    glColor3ub(255,255,255);
    renderBitmapString(1376,475,"SHAHBAG MOR");
}

void wheel(int x,int y,int r) {
    colour(26,34,43);
    circle(x,y,r);
    colour(197,210,215);
    circle(x,y,r*0.40f);
}

void headlight(int x,int y) {
    if (night || rain) {
        if (night) { glColor3ub(106,107,99); }
        else { glColor3ub(147,158,150); }
        quad(x,y+3,x+83,y-11,x+83,y-35,x,y-5);
    }
    glColor3ub(255,226,119);
    box(x-8,y-6,16,12);
}

void drawCar() {
    // Body and roof
    colour(252,249,232);
    box(0,177,260,49);
    quad(40,226,213,226,170,269,78,269);

    // Two windows
    colour(68,126,156);
    quad(60,226,119,226,119,260,86,260);
    quad(130,226,193,226,164,260,130,260);

    wheel(50,177,24);
    wheel(207,177,24);
    headlight(252,205);
}

void drawCNG() {
    // Green body, dark roof and front window
    colour(0,166,91);
    box(0,157,185,47);
    quad(0,204,171,204,145,256,0,256);
    colour(35,51,58);
    box(0,251,150,17);
    box(15,204,78,47);
    colour(174,224,234);
    quad(106,204,160,204,138,251,106,251);

    // Side grille
    colour(0,166,91);
    for (int i=0; i<3; i++) {
        line(34+i*20,204,34+i*20,251,2);
    }
    wheel(34,157,21);
    wheel(150,157,21);
    headlight(177,180);
}

void drawTraffic() {
    glPushMatrix();
    glTranslatef(position,18,0);
    glTranslatef(75,0,0);
    glPushMatrix();
    glScalef(0.70f,0.70f,1);
    drawCNG();
    glPopMatrix();
    glTranslatef(354,0,0);
    glPushMatrix();
    glScalef(0.70f,0.70f,1);
    drawCar();
    glPopMatrix();
    glTranslatef(375,0,0);
    glPushMatrix();
    glScalef(0.70f,0.70f,1);
    drawCNG();
    glPopMatrix();
    glTranslatef(275,0,0);
    glPushMatrix();
    glScalef(0.70f,0.70f,1);
    drawCar();
    glPopMatrix();
    glTranslatef(317,0,0);
    glPushMatrix();
    glScalef(0.70f,0.70f,1);
    drawCNG();
    glPopMatrix();
    glPopMatrix();
}

void drawRain() {
    glColor3ub(184,212,230);
    glLineWidth(1);
    glBegin(GL_LINES);
    for (int i=0; i<670; i++) {
        int x = (i*281 + i*i*13) % 1620;
        int y = (i*179 + i*i*7 + 930 - drop) % 930;
        glVertex2f(x,y);
        glVertex2f(x-6,y-19);
    }
    glEnd();
}

void display() {
    glClearColor(1, 1, 1, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    // Match the 1600 x 685 drawing to the 1600 x 900 projection.
    glScalef(1.0f,900.0f/685.0f,1.0f);
    drawSky();
    drawRoad();
    drawMuseum();
    tree(58,403,1);
    tree(682,436,1);
    tree(802,391,1);
    tree(1157,425,1);
    tree(1250,402,1);
    tree(1533,409,1);
    drawMonument();
    drawSignal();
    drawTraffic();
    glPushMatrix();
    glTranslatef(-1760,0,0);
    drawTraffic();
    glPopMatrix();
    glLoadIdentity();
    if (rain) { drawRain(); }
    glScalef(1.0f,900.0f/685.0f,1.0f);
    colour(182,202,208);
    box(0,0,1600,3); box(0,682,1600,3);
    box(0,0,3,685); box(1597,0,3,685);
    glutSwapBuffers();
}

void update(int value) {
    position += speed;
    if (position >= 1760) { position -= 1760; }
    if (rain) { drop = (drop + 15) % 930; }
    glutPostRedisplay();
    // Timer is scheduled only by the shared main.cpp.
}

void handleKeypress(unsigned char key, int x, int y) {
    switch (key) {
        case 'd': case 'D': night = !night; break;
        case 'r': case 'R':
            rain = !rain;
            playSound(rain, soundOn);
            break;
        case 'm': case 'M':
            soundOn = !soundOn;
            playSound(rain, soundOn);
            break;
        case 27: exit(0);
    }
    glutPostRedisplay();
}

void SpecialInput(int key, int x, int y) {
    switch (key) {
        case GLUT_KEY_UP:
            if (speed < 10) speed += 1;
            break;
        case GLUT_KEY_DOWN:
            if (speed > 0) speed -= 1;
            break;
    }
    glutPostRedisplay();
}

// Scene entry/exit: keep the original night, rain, sound and traffic states.
void activate() { playSound(rain, soundOn); }
void deactivate() { playSound(rain, false); }

void reshape(int w, int h) {
    int vw = w, vh = w * 685 / 1600;
    if (vh > h) { vh = h; vw = h * 1600 / 685; }
    if (vw < 1) vw = 1;
    if (vh < 1) vh = 1;
    glViewport((w-vw)/2, (h-vh)/2, vw, vh);
    init();
    glLoadIdentity();
}
} // namespace ShahbagScene

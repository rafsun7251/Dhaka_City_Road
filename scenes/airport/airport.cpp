
#include <windows.h>
#include "airport.h"
#include "airport_sound.h"
#include <GL/glut.h>
#include <math.h>
#include <cstdlib>
#include <cstdio>

#define PI 3.14159265358979323846

namespace AirportRoad
{

bool showHelp = true;
bool showSign = true;
bool showVehicles = true;


bool nightMode = false;

bool rainMode = false;
const int rainCount = 460;
GLfloat rainX[rainCount], rainY[rainCount];
GLfloat rainLength[rainCount], rainSpeed[rainCount];
GLfloat ripplePhase = 0.0f;
bool showAirplane = true;
GLfloat planePosition = 1360.0f;

bool animationRunning = true;
GLfloat animationSpeed = 1.0f;
GLfloat farPosition[3] = {220.0f, 595.0f, 1015.0f};
GLfloat nearPosition[3] = {470.0f, 930.0f, 260.0f};
GLfloat nearSlope[3] = {0.40f, 0.25f, 0.78f};
GLfloat nearSpeed[3] = {3.6f, 4.5f, 2.8f};
GLfloat farWheel[3] = {0,0,0};
GLfloat nearWheel[3] = {0,0,0};
GLfloat wheelAngle = 0.0f;

// separate sound module mixes the two WAV clips.
bool soundEnabled = true;

void updateSound()
{
    AirportSound::update(soundEnabled && animationRunning && showVehicles,
                         soundEnabled && animationRunning && showAirplane,
                         soundEnabled && rainMode, planePosition);
}

// Keep the original colours in daylight; use cool, dim colours at night.
void sceneColor(unsigned char r,unsigned char g,unsigned char b)
{
    if(nightMode)
        glColor3ub((unsigned char)(r*0.44f),
                   (unsigned char)(g*0.49f),
                   (unsigned char)(b*0.63f));
    else if(rainMode)
        glColor3ub((unsigned char)(r*0.76f),
                   (unsigned char)(g*0.81f),
                   (unsigned char)(b*0.86f));
    else
        glColor3ub(r,g,b);
}

// Coordinates: x goes right, y goes down, like a reference image.
// Canvas: 1200 x 800.
void quad(float x1, float y1, float x2, float y2,
          float x3, float y3, float x4, float y4)
{
    glBegin(GL_QUADS);
    glVertex2f(x1,y1); glVertex2f(x2,y2);
    glVertex2f(x3,y3); glVertex2f(x4,y4);
    glEnd();
}

void rectangle(float x, float y, float w, float h)
{
    quad(x,y,x+w,y,x+w,y+h,x,y+h);
}

void triangle(float x1,float y1,float x2,float y2,float x3,float y3)
{
    glBegin(GL_TRIANGLES);
    glVertex2f(x1,y1); glVertex2f(x2,y2); glVertex2f(x3,y3);
    glEnd();
}

void circle(float x, float y, float rx, float ry)
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x,y);
    for(int i=0; i<=100; i++)
    {
        float angle = 2.0f * PI * i / 100;
        glVertex2f(x+rx*cos(angle), y+ry*sin(angle));
    }
    glEnd();
}

void line(float x1,float y1,float x2,float y2,float width)
{
    glLineWidth(width);
    glBegin(GL_LINES);
    glVertex2f(x1,y1); glVertex2f(x2,y2);
    glEnd();
    glLineWidth(1.0f);
}

void renderBitmapString(float x,float y,void *font,const char *text)
{
    glRasterPos2f(x,y);
    for(const char *c=text; *c!='\0'; c++)
        glutBitmapCharacter(font,*c);
}

void drawGlow(float x,float y,float rx,float ry,
              unsigned char r,unsigned char g,unsigned char b,unsigned char alpha)
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glBegin(GL_TRIANGLE_FAN);
    glColor4ub(r,g,b,alpha);
    glVertex2f(x,y);
    glColor4ub(r,g,b,0);
    for(int i=0;i<=60;i++)
    {
        float a=2.0f*PI*i/60;
        glVertex2f(x+rx*cos(a),y+ry*sin(a));
    }
    glEnd();
    glDisable(GL_BLEND);
}

void drawCloud(float x,float y,float s)
{
    glPushMatrix();
    glTranslatef(x,y,0);
    glScalef(s,s,1);
    if(rainMode && nightMode) glColor3ub(35,46,68);
    else if(rainMode) glColor3ub(104,119,139);
    else if(nightMode) glColor3ub(58,76,107);
    else glColor3ub(242,250,255);
    circle(-40,5,32,15);
    circle(-12,-9,29,24);
    circle(18,-16,32,30);
    circle(48,0,29,18);
    circle(4,12,70,14);
    glPopMatrix();
}

void drawSky()
{
    glBegin(GL_QUADS);
    if(rainMode && nightMode) glColor3ub(12,22,38);
    else if(rainMode) glColor3ub(87,105,127);
    else if(nightMode) glColor3ub(8,17,39);
    else glColor3ub(65,174,235);
    glVertex2f(0,0); glVertex2f(1200,0);
    if(rainMode && nightMode) glColor3ub(40,54,75);
    else if(rainMode) glColor3ub(171,188,202);
    else if(nightMode) glColor3ub(44,69,112);
    else glColor3ub(171,224,250);
    glVertex2f(1200,540); glVertex2f(0,540);
    glEnd();

    if(rainMode)
    {

        drawCloud(295,36,1.65f);
        drawCloud(550,60,2.0f);
        drawCloud(805,30,2.1f);
        drawCloud(1100,47,1.7f);
        drawCloud(650,151,1.35f);
    }
    else if(nightMode)
    {

        for(int i=0;i<65;i++)
        {
            float x=270+(i*137+29)%910;
            float y=12+(i*71+19)%270;
            float r=(i%7==0)?1.7f:0.9f;
            glColor3ub(194+i%60,211+i%40,246);
            circle(x,y,r,r);
        }
        drawGlow(760,66,70,70,165,191,255,45);
        glColor3ub(239,242,216); circle(760,66,29,29);
        glColor3ub(13,25,49); circle(773,55,27,27);
    }
    else
    {
        drawGlow(760,66,68,68,255,220,105,55);
        glColor3ub(255,224,111); circle(760,66,31,31);
    }
    drawCloud(420,85,1.2f);
    drawCloud(1090,65,1.05f);
    drawCloud(990,190,0.9f);
}

void drawControlTower()
{
    // Tower shaft and its side face
    sceneColor(218,224,231); rectangle(427,345,53,155);
    sceneColor(170,185,199); rectangle(462,345,18,155);
    // Observation deck
    sceneColor(194,202,212);
    quad(411,330,496,330,478,352,429,352);
    if(nightMode) glColor3ub(239,191,111);
    else glColor3ub(18,75,114);
    quad(401,290,505,290,490,330,416,330);
    if(nightMode) glColor3ub(122,105,84);
    else glColor3ub(79,144,184);
    for(int i=0;i<5;i++)
        line(411+i*20,291,423+i*15,329,1.5f);
    line(408,310,498,310,1.5f);
    sceneColor(242,245,248); rectangle(399,282,108,10);
    rectangle(410,329,86,9);
    sceneColor(205,219,232); rectangle(418,270,70,12);
    sceneColor(43,83,110); rectangle(422,272,62,6);
    sceneColor(65,79,89);
    line(453,269,453,235,2); line(437,270,437,247,2);
    line(470,270,470,250,2);
}

// Arched glass window:
void drawArchWindow(float x,float y,float w,float h)
{
    if(nightMode) glColor3ub(238,188,104);
    else glColor3ub(24,80,119);
    rectangle(x,y+w*0.32f,w,h-w*0.32f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x+w/2,y+w*0.32f);
    for(int i=0;i<=40;i++)
    {
        float a=PI*i/40;
        glVertex2f(x+w/2+w/2*cos(a),y+w*0.32f-w*0.32f*sin(a));
    }
    glEnd();
    if(nightMode) glColor3ub(125,104,80);
    else glColor3ub(63,130,172);
    for(int i=1;i<4;i++)
        line(x+w*i/4,y+w*0.32f,x+w*i/4,y+h,1.0f);
    for(int i=1;i<4;i++)
        line(x,y+w*0.32f+(h-w*0.32f)*i/4,
             x+w,y+w*0.32f+(h-w*0.32f)*i/4,1.0f);
}

void drawAirportBuilding()
{
    // Smaller terminal blocks
    for(int i=0;i<3;i++)
    {
        float x=210+i*105, y=455-i*19, w=115+i*25;
        sceneColor(225,233,239); rectangle(x,y,w,510-y);
        if(nightMode) glColor3ub(219,173,97);
        else glColor3ub(35,100,142);
        rectangle(x+5,y+8,w-10,16);
        sceneColor(249,250,252); rectangle(x-3,y-5,w+6,6);
    }
    // Main terminal
    sceneColor(231,235,241); rectangle(510,405,690,112);
    sceneColor(190,201,215); rectangle(510,411,690,12);
    for(int i=0;i<7;i++)
        drawArchWindow(526+i*96,421,82,92);
    sceneColor(250,251,252); rectangle(498,397,702,12);
    sceneColor(209,218,228); rectangle(620,358,580,39);
    if(nightMode) glColor3ub(205,216,230);
    else glColor3ub(248,250,253);
    rectangle(620,350,580,39);
    glColor3ub(20,44,85);
    renderBitmapString(638,374,GLUT_BITMAP_HELVETICA_18,
                       "Hazrat Shahjalal International Airport, Dhaka");
    sceneColor(223,230,238); rectangle(510,505,690,12);
}

void drawFence()
{
    sceneColor(200,207,216);
    quad(0,505,1200,511,1200,550,0,518);
    sceneColor(75,85,92);
    for(int x=0;x<1200;x+=12)
    {
        float y=505+0.005f*x;
        line(x,y-20,x,y,2);
        triangle(x-2,y-18,x+2,y-18,x,y-23);
    }
    line(0,491,1200,497,2);
    line(0,501,1200,507,2);
    sceneColor(164,177,187);
    for(int x=0;x<1200;x+=95)
        rectangle(x,480+0.005f*x,7,42+0.021f*x);
}

void drawTree(float x,float y,float s)
{
    glPushMatrix();
    glTranslatef(x,y,0);
    glScalef(s,s,1);
    sceneColor(105,65,35); rectangle(-5,-50,10,50);
    line(0,-30,-22,-55,4); line(0,-30,22,-55,4);
    sceneColor(40,117,29);
    circle(0,-66,31,29); circle(-24,-62,23,24);
    circle(24,-63,23,24);
    sceneColor(81,162,25);
    circle(-18,-79,23,22); circle(10,-87,27,22);
    circle(32,-72,18,19);
    sceneColor(124,190,33); circle(-6,-88,17,14);
    glPopMatrix();
}

void drawAirportGround()
{
    sceneColor(103,181,47);
    quad(0,518,1200,550,1200,571,0,524);
    for(int i=0;i<8;i++)
    {
        float x=65+i*157;
        drawTree(x,520+0.030f*x,0.28f+0.095f*i);
    }
}

// Road edges and divider
float dividerTop(float x) { return 526+0.145f*x; }
float dividerGrassBottom(float x) { return 529+0.174f*x; }
float dividerBottom(float x) { return 532+0.197f*x; }

void drawRoad()
{
    // Asphalt and far-side
    if(rainMode && nightMode) glColor3ub(31,43,59);
    else if(rainMode) glColor3ub(55,66,78);
    else sceneColor(66,74,85);
    quad(0,524,1200,571,1200,800,0,800);
    sceneColor(230,232,234);
    quad(0,524,1200,571,1200,576,0,526);
    // Dashes on the far carriageway
    sceneColor(255,255,247);
    for(int i=0;i<13;i++)
    {
        float a=1200.0f*i*i/169.0f;
        float b=1200.0f*(i+0.55f)*(i+0.55f)/169.0f;
        float ya=525+0.085f*a, yb=525+0.085f*b;
        float ha=1+a*0.003f, hb=1+b*0.003f;
        quad(a,ya,b,yb,b,yb+hb,a,ya+ha);
    }
    // Dashes on the near carriageway:
    for(int lane=0;lane<2;lane++)
    {
        float endX=520+lane*480;
        for(int i=1;i<=7;i++)
        {
            float a=i*i/64.0f, b=(i+0.48f)*(i+0.48f)/64.0f;
            float xa=5+endX*a, xb=5+endX*b;
            float ya=530+270*a, yb=530+270*b;
            float wa=1+8*a, wb=1+8*b;
            quad(xa-wa,ya,xa+wa,ya,xb+wb,yb,xb-wb,yb);
        }
    }
    // Left footpath and edge line
    sceneColor(232,147,126); triangle(0,535,0,800,210,800);
    sceneColor(176,112,96);
    for(int y=570;y<800;y+=27)
        line(0,y,(y-535)*210.0f/265.0f,y,1);
    line(0,620,110,800,1);
    sceneColor(248,248,240);
    quad(0,535,5,535,222,800,210,800);
}

void drawBush(float x,float y,float s)
{
    glPushMatrix();
    glTranslatef(x,y,0); glScalef(s,s,1);
    sceneColor(42,126,23); circle(0,-7,26,12);
    sceneColor(76,155,20);
    circle(-15,-12,12,12); circle(0,-19,15,14);
    circle(15,-12,12,12);
    glPopMatrix();
}

void drawDivider()
{
    // Green median and black/yellow curb
    sceneColor(122,193,38);
    quad(0,dividerTop(0),1200,dividerTop(1200),
         1200,dividerGrassBottom(1200),0,dividerGrassBottom(0));
    for(int i=0;i<36;i++)
    {
        float a=1200.0f*i*i/1296.0f;
        float b=1200.0f*(i+1)*(i+1)/1296.0f;
        if(i%2==0) sceneColor(245,194,25);
        else sceneColor(36,41,45);
        quad(a,dividerGrassBottom(a),b,dividerGrassBottom(b),
             b,dividerBottom(b),a,dividerBottom(a));
    }
    sceneColor(240,240,232);
    quad(0,dividerBottom(0),1200,dividerBottom(1200),
         1200,dividerBottom(1200)+4,0,dividerBottom(0)+1);
    for(int i=0;i<11;i++)
    {
        float x=18+10.5f*i*i;
        drawBush(x,(dividerTop(x)+dividerGrassBottom(x))/2,
                 0.10f+0.085f*i);
    }
}

void drawStreetLight(float x,float y,float s)
{
    glPushMatrix();
    glTranslatef(x,y,0); glScalef(s,s,1);
    sceneColor(64,72,79); rectangle(-4,-270,8,270);
    line(0,-270,-18,-290,5); line(-18,-290,-65,-307,5);
    line(0,-270,18,-290,5); line(18,-290,65,-307,5);
    sceneColor(40,47,54); circle(-66,-308,16,6); circle(66,-308,16,6);
    if(nightMode || rainMode)
    {
        drawGlow(-66,-305,42,36,255,215,112,105);
        drawGlow(66,-305,42,36,255,215,112,105);
        glColor3ub(255,246,178);
    }
    else glColor3ub(255,241,144);
    circle(-66,-305,13,4); circle(66,-305,13,4);
    glPopMatrix();
}

void drawStreetLights()
{
    for(int i=0;i<7;i++)
    {
        float x=30+14.0f*i*i;
        drawStreetLight(x,dividerGrassBottom(x),0.08f+0.022f*i*i);
    }
}

void drawAirportSign()
{
    sceneColor(65,76,82); rectangle(42,245,12,415);
    rectangle(54,260,42,7); rectangle(54,320,42,7);
    sceneColor(250,253,250); rectangle(92,232,260,108);
    sceneColor(8,100,56); rectangle(98,238,248,96);
    glColor3ub(255,255,255);
    renderBitmapString(115,269,GLUT_BITMAP_TIMES_ROMAN_24,"Dhaka International");
    renderBitmapString(115,307,GLUT_BITMAP_TIMES_ROMAN_24," Airport");
    line(264,298,324,298,5);
    triangle(324,298,307,285,307,311);
}

void drawForegroundTree()
{
    sceneColor(103,62,30);
    quad(0,0,22,0,10,600,0,600);
    quad(0,200,9,229,110,66,88,60);
    quad(0,140,5,172,68,40,48,32);
    sceneColor(35,115,22);
    circle(30,22,84,83); circle(105,12,92,71);
    circle(191,-6,83,68); circle(5,345,50,52);
    sceneColor(90,165,20);
    circle(18,-8,65,49); circle(110,-15,72,54);
    circle(189,-15,59,43); circle(5,314,43,37);
}


void vehicleTransform(float x,float y,float s,float angle,int direction)
{
    glTranslatef(x,y,0);
    glRotatef(angle,0,0,1);
    glScalef(direction*s,s,1);
}


void drawHeadlight(float x,float y)
{
    if(!nightMode && !rainMode) return;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glBegin(GL_QUADS);
    glColor4ub(255,240,170,95); glVertex2f(x-2,y-3);
    glColor4ub(255,240,170,0); glVertex2f(x+105,y-2);
    glColor4ub(255,240,170,0); glVertex2f(x+105,y+34);
    glColor4ub(255,240,170,65); glVertex2f(x-2,y+4);
    glEnd();
    glDisable(GL_BLEND);
    drawGlow(x,y,16,11,255,239,153,105);
}

void drawWheel(float x,float y,float r)
{
    sceneColor(24,28,32); circle(x,y,r,r);
    sceneColor(82,88,96); circle(x,y,r*0.78f,r*0.78f);
    sceneColor(198,204,210); circle(x,y,r*0.54f,r*0.54f);
    sceneColor(104,112,121); circle(x,y,r*0.22f,r*0.22f);
    sceneColor(150,156,163);
    for(int i=0;i<6;i++)
    {
        float a=2*PI*i/6.0f+wheelAngle*PI/180.0f;
        line(x,y,x+cos(a)*r*0.44f,y+sin(a)*r*0.44f,1.4f);
    }
}

// Private car: body, roof, glass, lights, bumper and wheels
void drawCar(float x,float y,float s,float angle,int direction,
             unsigned char r,unsigned char g,unsigned char b)
{
    glPushMatrix();
    vehicleTransform(x,y,s,angle,direction);
    drawHeadlight(75,-30);

    // soft shadow
    sceneColor(42,48,55); circle(0,-2,82,8);

    // main body
    sceneColor(r,g,b);
    glBegin(GL_POLYGON);
    glVertex2f(-78,-14); glVertex2f(-76,-31);
    glVertex2f(-66,-41); glVertex2f(-45,-46);
    glVertex2f(-18,-69); glVertex2f(21,-69);
    glVertex2f(44,-47); glVertex2f(67,-40);
    glVertex2f(78,-28); glVertex2f(79,-16);
    glEnd();

    // lower darker skirt
    sceneColor((unsigned char)(r*0.68f),(unsigned char)(g*0.68f),(unsigned char)(b*0.68f));
    quad(-76,-30,73,-30,79,-16,-78,-14);

    // roof
    sceneColor((unsigned char)(r*0.85f),(unsigned char)(g*0.85f),(unsigned char)(b*0.85f));
    glBegin(GL_POLYGON);
    glVertex2f(-39,-46); glVertex2f(-18,-65); glVertex2f(22,-65);
    glVertex2f(41,-46);
    glEnd();

    // windows
    sceneColor(43,71,97);
    glBegin(GL_POLYGON);
    glVertex2f(-33,-46); glVertex2f(-17,-61); glVertex2f(0,-61); glVertex2f(0,-46);
    glEnd();
    glBegin(GL_POLYGON);
    glVertex2f(5,-61); glVertex2f(20,-61); glVertex2f(36,-46); glVertex2f(5,-46);
    glEnd();
    sceneColor(128,178,214);
    line(-28,-48,-16,-59,1.8f); line(10,-59,31,-48,1.8f);

    // door and panel lines
    sceneColor(88,95,103);
    line(2,-46,2,-20,1.2f);
    line(-38,-44,-38,-24,1.1f);
    line(-70,-30,66,-30,1.0f);

    // handles and trim
    sceneColor(214,220,224);
    rectangle(-27,-35,11,3); rectangle(20,-35,11,3);
    sceneColor(230,232,235);
    line(-47,-45,41,-45,1.0f);

    // bumpers and lights
    sceneColor(51,57,65); rectangle(-78,-18,156,5);
    glColor3ub(250,216,110); quad(64,-36,75,-34,78,-27,64,-27);
    glColor3ub(193,40,35); rectangle(-77,-36,10,9);
    sceneColor(244,245,238); rectangle(70,-23,8,5);

    drawWheel(-44,-12,12.5f); drawWheel(44,-12,12.5f);
    glPopMatrix();
}

// White Toyota Hiace-inspired passenger microbus.
void drawHiace(float x,float y,float s,float angle,int direction)
{
    glPushMatrix();
    vehicleTransform(x,y,s,angle,direction);
    drawHeadlight(87,-29);
    sceneColor(44,49,56); circle(0,-2,97,8);

    // body
    sceneColor(238,241,244);
    glBegin(GL_POLYGON);
    glVertex2f(-92,-13); glVertex2f(-92,-63); glVertex2f(-84,-77);
    glVertex2f(50,-77); glVertex2f(67,-63); glVertex2f(88,-39);
    glVertex2f(91,-18); glVertex2f(81,-13);
    glEnd();

    // blue side stripe
    sceneColor(59,124,196);
    glBegin(GL_POLYGON);
    glVertex2f(-89,-30); glVertex2f(-25,-30); glVertex2f(10,-22); glVertex2f(55,-22);
    glVertex2f(75,-27); glVertex2f(75,-35); glVertex2f(48,-37); glVertex2f(8,-38);
    glVertex2f(-33,-39); glVertex2f(-89,-38);
    glEnd();

    // windows
    sceneColor(34,66,96);
    rectangle(-81,-68,31,28); rectangle(-44,-68,31,28); rectangle(-7,-68,35,28);
    glBegin(GL_POLYGON);
    glVertex2f(34,-68); glVertex2f(51,-68); glVertex2f(73,-41); glVertex2f(34,-41);
    glEnd();
    sceneColor(126,171,202);
    line(-78,-65,-53,-65,1.8f); line(-40,-65,-16,-65,1.8f); line(-2,-65,24,-65,1.8f);

    // pillars and trim
    sceneColor(160,170,180);
    line(-48,-68,-48,-19,1.1f); line(-11,-68,-11,-19,1.1f); line(31,-68,31,-19,1.1f);
    sceneColor(95,105,114); rectangle(-91,-18,181,5);

    // handles, lights and details
    sceneColor(216,221,225); rectangle(21,-35,8,3); rectangle(42,-35,8,3);
    glColor3ub(198,36,34); rectangle(-92,-38,8,11);
    glColor3ub(251,224,152); quad(76,-37,88,-33,89,-25,76,-25);
    sceneColor(231,232,233); rectangle(69,-22,7,4);

    drawWheel(-54,-13,13.2f); drawWheel(56,-13,13.2f);
    glPopMatrix();
}

// Cargo truck: separate container, cab, windshield and three wheels.
void drawTruck(float x,float y,float s,float angle,int direction)
{
    glPushMatrix();
    vehicleTransform(x,y,s,angle,direction);
    drawHeadlight(105,-39);
    sceneColor(44,49,56); circle(0,-2,114,9);

    // chassis
    sceneColor(54,61,68); rectangle(-110,-24,216,12);

    // cargo box
    sceneColor(183,119,60); rectangle(-110,-98,145,74);
    sceneColor(230,165,89); rectangle(-110,-98,145,8);
    sceneColor(149,89,46);
    for(int i=0;i<8;i++) rectangle(-104+i*18,-87,3,57);
    sceneColor(232,183,112); rectangle(-109,-29,143,5);

    // cab
    sceneColor(45,124,156);
    glBegin(GL_POLYGON);
    glVertex2f(42,-76); glVertex2f(80,-76); glVertex2f(103,-48); glVertex2f(103,-16);
    glVertex2f(42,-16);
    glEnd();
    sceneColor(32,59,79);
    glBegin(GL_POLYGON);
    glVertex2f(49,-68); glVertex2f(76,-68); glVertex2f(96,-48); glVertex2f(49,-48);
    glEnd();
    sceneColor(114,172,204); line(52,-64,75,-64,1.8f);
    sceneColor(27,89,111); line(48,-46,48,-20,1.3f);

    // details
    sceneColor(222,228,231); rectangle(54,-41,11,3);
    sceneColor(53,59,65); rectangle(98,-31,12,14);
    glColor3ub(241,224,158); rectangle(98,-43,8,8);
    glColor3ub(191,43,36); rectangle(-110,-28,7,8);

    drawWheel(-78,-15,15); drawWheel(-42,-15,15); drawWheel(77,-15,15);
    glPopMatrix();
}

// Motorbike with rider, helmet, frame, engine and two wheels.
void drawBike(float x,float y,float s,float angle,int direction)
{
    glPushMatrix();
    vehicleTransform(x,y,s,angle,direction);
    drawHeadlight(30,-43);
    sceneColor(44,49,56); circle(0,-2,58,6);
    drawWheel(-40,-13,13); drawWheel(40,-13,13);

    // frame
    sceneColor(168,174,182);
    line(-40,-13,-10,-39,4); line(-40,-13,6,-18,4);
    line(-10,-39,6,-18,4); line(40,-13,24,-44,4); line(24,-44,31,-53,3);
    sceneColor(45,50,56); rectangle(-20,-25,28,17);
    sceneColor(192,198,203); rectangle(-16,-22,20,10);

    // body and seat
    sceneColor(199,45,40); quad(-15,-38,6,-46,25,-38,7,-28);
    sceneColor(39,44,50); rectangle(-39,-40,30,7);
    sceneColor(199,45,40); triangle(-48,-34,-15,-34,-37,-25);
    glColor3ub(250,232,153); circle(29,-43,7,6);
    glColor3ub(202,41,38); rectangle(-47,-38,7,5);

    // rider
    sceneColor(43,53,73); line(-13,-40,8,-33,8.5f); line(8,-33,0,-12,6.5f);
    sceneColor(35,39,45); line(-4,-12,10,-12,4.5f);
    sceneColor(47,121,190); quad(-23,-43,-5,-43,10,-70,-7,-75);
    line(1,-64,15,-52,6.5f); line(15,-52,31,-53,5.5f);
    sceneColor(226,170,120); circle(31,-53,4,4);
    sceneColor(35,40,48); circle(1,-82,12,13);
    sceneColor(225,232,236); quad(3,-87,12,-87,13,-78,4,-78);
    glPopMatrix();
}

void drawAirplane(float x,float y,float s,float angle,int direction)
{
    glPushMatrix();
    glTranslatef(x,y,0);
    glRotatef(angle,0,0,1);
    glScalef(direction*s,s,1);

    // Far wing and horizontal tail stabilizer.
    sceneColor(170,183,199);
    quad(4,-8,47,-8,-12,-53,-43,-53);
    sceneColor(216,224,233);
    quad(-91,0,-58,0,-100,-23,-121,-23);

    // Red vertical tail,
    sceneColor(185,32,43);
    quad(-104,0,-67,-4,-104,-55,-127,-55);
    sceneColor(231,55,60);
    triangle(-127,-55,-104,-55,-101,-31);
    sceneColor(20,120,74);
    quad(-113,-19,-88,-19,-81,-10,-108,-10);

    // Main fuselage:
    sceneColor(248,250,252);
    glBegin(GL_POLYGON);
    glVertex2f(-135,1); glVertex2f(-109,-10);
    glVertex2f(-75,-15); glVertex2f(87,-15);
    glVertex2f(111,-11); glVertex2f(127,-4);
    glVertex2f(136,4); glVertex2f(136,10);
    glVertex2f(127,16); glVertex2f(105,20);
    glVertex2f(-73,20); glVertex2f(-112,12);
    glEnd();

    // Lower fuselage shadow and red/green stripes.
    sceneColor(194,207,219);
    quad(-112,10,135,10,105,20,-73,20);
    sceneColor(24,125,74);
    quad(-109,5,133,5,133,8,-103,8);
    sceneColor(208,41,48);
    quad(-103,9,132,9,130,12,-98,12);

    // Cockpit glass and passenger windows.
    sceneColor(29,53,76);
    quad(104,-10,115,-8,125,-3,108,-3);
    quad(98,-11,102,-10,106,-3,98,-3);
    for(int i=0;i<18;i++)
        circle(-69+i*8.3f,-5,2.3f,3.0f);
    sceneColor(146,171,187);
    line(82,-12,82,4,1); line(90,-12,90,4,1);
    line(-83,-11,-83,4,1); line(-76,-11,-76,4,1);

    // Near wing: swept backwards, drawn in front of fuselage.
    sceneColor(154,170,189);
    quad(28,9,57,15,-33,58,-58,58);
    sceneColor(217,226,235);
    quad(28,9,54,14,-33,51,-55,54);
    sceneColor(180,37,47);
    quad(-58,58,-33,58,-23,52,-45,52);

    // Jet engine and pylon.
    sceneColor(132,150,168);
    quad(30,13,44,13,37,28,23,28);
    sceneColor(175,190,203); rectangle(5,23,34,19);
    sceneColor(227,234,240); circle(5,32.5f,8,9.5f);
    rectangle(5,23,28,15);
    sceneColor(121,137,150); circle(39,32.5f,8,9.5f);
    sceneColor(42,54,66); circle(40,32.5f,5,6.7f);
    sceneColor(89,107,125); circle(40,32.5f,2.4f,3.2f);

    // Small navigation light on the wing tip.
    if(nightMode) drawGlow(-55,56,15,15,255,60,45,120);
    glColor3ub(238,60,52); circle(-55,56,2.5f,2.5f);
    glPopMatrix();
}

void drawFlyingAirplane()
{
    // Enters from the right side, a little lower, then flies left while rising upward.
    float y = 300.0f - 0.082f * (1360.0f - planePosition);
    drawAirplane(planePosition,y,0.94f,5.8f,-1);
}

void resetAirplane()
{
    planePosition=1360.0f;
}

void updateAirplane()
{
    if(animationRunning)
    {
        planePosition -= 3.1f*animationSpeed;
        // Start from the right side and re-enter from the right after leaving the left side.
        if(planePosition < -170.0f) planePosition = 1360.0f;
    }
}

float farScale(float x)
{
    if(x<=0) return 0.0f;
    float scale=x*0.00075f;
    return scale>0.90f ? 0.90f : scale;
}

float nearScale(float x,int i)
{
    if(x<=0) return 0.0f;
    float scale=x*nearSlope[i]*0.0045f;
    return scale>1.20f ? 1.20f : scale;
}

float nearLimit(int i)
{
    // Enter from beyond the bottom or right edge, whichever is first.
    float limit=(970.0f-530.0f)/nearSlope[i];
    return limit<1450.0f ? limit : 1450.0f;
}

void resetTraffic()
{
    farPosition[0]=220; farPosition[1]=595; farPosition[2]=1015;
    nearPosition[0]=470; nearPosition[1]=930; nearPosition[2]=260;
    for(int i=0;i<3;i++) { farWheel[i]=0; nearWheel[i]=0; }
    animationSpeed=1.0f;
    animationRunning=true;
}

void initRain()
{
    for(int i=0;i<rainCount;i++)
    {
        rainX[i]=(float)(rand()%1260);
        rainY[i]=(float)(rand()%800);
        rainLength[i]=12.0f+(rand()%18);
        rainSpeed[i]=11.0f+(rand()%12);
    }
}

void updateRain()
{
    if(!rainMode) return;
    for(int i=0;i<rainCount;i++)
    {
        rainY[i]+=rainSpeed[i];
        rainX[i]-=rainSpeed[i]*0.28f;
        if(rainY[i]-rainLength[i]>800.0f)
        {
            rainY[i]=-10.0f-(rand()%45);
            rainX[i]=(float)(rand()%1260);
        }
        if(rainX[i]<-35.0f) rainX[i]+=1295.0f;
    }
    ripplePhase+=0.025f;
    if(ripplePhase>=1.0f) ripplePhase-=1.0f;
}

// Small expanding ripples in wet patches, drawn behind the vehicles.
void drawWetRoad()
{
    if(!rainMode) return;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<24;i++)
    {
        float x=100.0f+(i*173)%1080;
        float y;
        if(i%2==0) y=526.0f+0.115f*x;
        else
        {
            // Select a point between the divider and the near road edge.
            float top=dividerBottom(x)+7.0f;
            if(top>790.0f) continue;
            y=top+(790.0f-top)*(0.25f+0.10f*(i%5));
            if(x<(y-535.0f)*222.0f/265.0f+20.0f) continue;
        }
        float scale=0.2f+x/1200.0f;
        float phase=fmod(ripplePhase+i*0.173f,1.0f);
        glColor4ub(150,184,205,20);
        circle(x,y,15.0f*scale,2.5f*scale);
        glColor4ub(186,214,232,(unsigned char)(100*(1-phase)));
        glBegin(GL_LINES);
        for(int j=0;j<24;j++)
        {
            float a=2*PI*j/24, b=2*PI*(j+1)/24;
            float r=(3+12*phase)*scale;
            glVertex2f(x+r*cos(a),y+r*0.22f*sin(a));
            glVertex2f(x+r*cos(b),y+r*0.22f*sin(b));
        }
        glEnd();
    }
    glDisable(GL_BLEND);
}

void drawRainfall()
{
    if(!rainMode) return;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for(int i=0;i<rainCount;i++)
    {
        // Slanted raindrops, lighter at the upper end.
        glColor4ub(187,215,237,25);
        glVertex2f(rainX[i]+rainLength[i]*0.28f,rainY[i]-rainLength[i]);
        glColor4ub(210,232,247,nightMode ? 155 : 140);
        glVertex2f(rainX[i],rainY[i]);
    }
    glEnd();
    glDisable(GL_BLEND);
}

// Same timer / position update idea as moving_animations.cpp.
void update(int value)
{
    if(animationRunning)
    {
        for(int i=0;i<3;i++)
        {
            // Far lane:
            float dx=3.2f*animationSpeed;
            float s=farScale(farPosition[i]);
            if(s>0.04f)
                farWheel[i]=fmod(farWheel[i]+dx/(13.0f*s)*180.0f/PI,360.0f);
            farPosition[i]+=dx;
            if(farPosition[i]>1400.0f) farPosition[i]-=1480.0f;

            // Near lanes:
            dx=nearSpeed[i]*animationSpeed;
            s=nearScale(nearPosition[i],i);
            if(s>0.04f)
                nearWheel[i]=fmod(nearWheel[i]+dx/(13.0f*s)*180.0f/PI,360.0f);
            nearPosition[i]-=dx;
            if(nearPosition[i]<-30.0f)
                nearPosition[i]+=nearLimit(i)+30.0f;
        }
    }
    updateAirplane();
    updateRain();
    updateSound();
    glutPostRedisplay();

}

void drawFarVehicles()
{

    int order[3]={0,1,2};
    for(int i=0;i<2;i++)
        for(int j=i+1;j<3;j++)
            if(farPosition[order[i]]>farPosition[order[j]])
            { int k=order[i]; order[i]=order[j]; order[j]=k; }
    for(int j=0;j<3;j++)
    {
        int i=order[j];
        float x=farPosition[i], y=526.0f+0.124f*x;
        if(x<=0) continue;
        float s=farScale(x);
        wheelAngle=farWheel[i];
        if(i==0) drawCar(x,y,s,7.07f,1,244,196,46);
        else if(i==1) drawHiace(x,y,s,7.07f,1);
        else drawTruck(x,y,s,7.07f,1);
    }
}

void drawVehicles()
{
    int order[3]={0,1,2};
    for(int i=0;i<2;i++)
        for(int j=i+1;j<3;j++)
            if(nearPosition[order[i]]*nearSlope[order[i]] >
               nearPosition[order[j]]*nearSlope[order[j]])
            { int k=order[i]; order[i]=order[j]; order[j]=k; }
    for(int j=0;j<3;j++)
    {
        int i=order[j];
        float x=nearPosition[i], y=530.0f+nearSlope[i]*x;
        if(x<=0) continue;
        float s=nearScale(x,i);
        float angle=atan(nearSlope[i])*180.0f/PI;
        wheelAngle=nearWheel[i];
        if(i==0) drawCar(x,y,s,angle,-1,220,50,44);
        else if(i==1) drawBike(x,y,s,angle,-1);
        else drawCar(x,y,s,angle,-1,241,243,245);
    }
}

void drawHelp()
{
    glColor3ub(23,37,54); rectangle(14,706,610,83);
    glColor3ub(255,255,255);
    renderBitmapString(24,723,GLUT_BITMAP_HELVETICA_12,
                       "D: Day   N: Night   R: Rain ON/OFF   H: Help   ESC: Exit");
    renderBitmapString(24,742,GLUT_BITMAP_HELVETICA_12,
                       "SPACE/P: Pause/Run all   UP/DOWN or +/-: Speed all   0: Reset motion");
    renderBitmapString(24,760,GLUT_BITMAP_HELVETICA_12,
                       "S: Sign   V: Vehicles   A: Plane   F: Pause/Run all   M: Sound");
    char status[140];
    sprintf(status,"%s | Rain: %s | Cars & Plane: %s | Speed: %.2fx | Sound: %s",
            nightMode ? "NIGHT" : "DAY",rainMode ? "ON" : "OFF",
            animationRunning ? "RUNNING" : "PAUSED",animationSpeed,
            AirportSound::ready() ? (soundEnabled ? "ON" : "OFF") : "UNAVAILABLE");
    glColor3ub(255,224,135);
    renderBitmapString(24,778,GLUT_BITMAP_HELVETICA_12,status);
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    drawSky();
    if(showAirplane) drawFlyingAirplane();
    drawControlTower();
    drawAirportBuilding();
    drawFence();
    drawAirportGround();
    drawRoad();
    drawWetRoad();
    if(showVehicles) drawFarVehicles();
    drawDivider();
    drawStreetLights();
    if(showVehicles) drawVehicles();
    drawForegroundTree();
    if(showSign) drawAirportSign();
    drawRainfall();
    if(showHelp) drawHelp();

    glutSwapBuffers();
}

void handleKeypress(unsigned char key,int x,int y)
{
    switch(key)
    {
        case 'h': case 'H': showHelp=!showHelp; break;
        case 's': case 'S': showSign=!showSign; break;
        case 'v': case 'V': showVehicles=!showVehicles; break;
        case ' ': case 'p': case 'P': animationRunning=!animationRunning; break;
        case '+': case '=': animationSpeed+=0.25f; break;
        case '-': case '_': animationSpeed-=0.25f; break;
        case 'a': case 'A': showAirplane=!showAirplane; break;
        case 'f': case 'F': animationRunning=!animationRunning; break;
        case 'd': case 'D': nightMode=false; break;
        case 'n': case 'N': nightMode=true; break;
        case 'r': case 'R': rainMode=!rainMode; break;
        case 'm': case 'M': soundEnabled=!soundEnabled; break;
        case '0': resetTraffic(); resetAirplane(); break;
        case 27: exit(0);
    }
    if(animationSpeed<0.25f) animationSpeed=0.25f;
    if(animationSpeed>3.0f) animationSpeed=3.0f;
    glutPostRedisplay();
}

// Same special-key callback style as the faculty animation_key.cpp.
void SpecialInput(int key,int x,int y)
{
    switch(key)
    {
        case GLUT_KEY_UP: animationSpeed+=0.25f; break;
        case GLUT_KEY_DOWN: animationSpeed-=0.25f; break;
        case GLUT_KEY_LEFT: animationSpeed-=0.25f; break;
        case GLUT_KEY_RIGHT: animationSpeed+=0.25f; break;
    }
    if(animationSpeed<0.25f) animationSpeed=0.25f;
    if(animationSpeed>3.0f) animationSpeed=3.0f;
    glutPostRedisplay();
}

void reshape(int w,int h)
{
    // Preserve 1200:800 aspect ratio when the window is resized.
    if(w<1) w=1;
    if(h<1) h=1;
    int vw=w, vh=w*800/1200;
    if(vh>h) { vh=h; vw=h*1200/800; }
    if(vw<1) vw=1;
    if(vh<1) vh=1;
    glViewport((w-vw)/2,(h-vh)/2,vw,vh);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0,1200,800,0,-1,1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void initGL()
{
    glClearColor(0.0f,0.0f,0.0f,1.0f);
    glDisable(GL_DEPTH_TEST);
}

// Initialize all airport scene resources.
void initialize()
{
    initGL();
    static bool rainInitialized = false;
    if (!rainInitialized) { initRain(); rainInitialized = true; }
    AirportSound::initialize();
    updateSound();
}

void deactivate()
{
    AirportSound::shutdown();
}

}

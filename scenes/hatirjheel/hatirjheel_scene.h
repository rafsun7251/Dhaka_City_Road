#pragma once
namespace HatirjheelScene {
    void activate();
    void deactivate();
    void display();
    void reshape(int width, int height);
    void keyboard(unsigned char key, int x, int y);
    void specialKey(int key, int x, int y);
    void tick(int value);
}

#ifndef SHAHBAG_MOR_H
#define SHAHBAG_MOR_H
namespace ShahbagScene {
    void activate();
    void deactivate();
    void reshape(int w, int h);
    void display();
    void update(int value);
    void handleKeypress(unsigned char key, int x, int y);
    void SpecialInput(int key, int x, int y);
}
#endif

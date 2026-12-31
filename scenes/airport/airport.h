#ifndef AIRPORT_H
#define AIRPORT_H

namespace AirportRoad
{
    const int timerInterval = 16;
    void initialize();
    void deactivate();
    void display();
    void reshape(int w, int h);
    void handleKeypress(unsigned char key, int x, int y);
    void SpecialInput(int key, int x, int y);
    void update(int value);
}
#endif

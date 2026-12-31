#ifndef AIRPORT_SOUND_H
#define AIRPORT_SOUND_H

namespace AirportSound
{
    void initialize();
    bool ready();
    void update(bool trafficMoving, bool planeFlying, bool raining, float planeX);
    void shutdown();
}
#endif

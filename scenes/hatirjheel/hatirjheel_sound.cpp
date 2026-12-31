#include "hatirjheel_sound.h"
#include "hatirjheel_sound_resources.h"

#include <windows.h>
#include <mmsystem.h>

namespace hatirjheel {

bool playAmbientSound(bool rain) {
    const int resource = rain ? HATIRJHEEL_RAIN_TRACK : HATIRJHEEL_TRAFFIC_TRACK;
    return PlaySoundW(MAKEINTRESOURCEW(resource), GetModuleHandleW(nullptr),
                      SND_ASYNC | SND_LOOP | SND_RESOURCE | SND_NODEFAULT) != FALSE;
}

void stopAmbientSound() {
    PlaySoundW(nullptr, nullptr, 0);
}

}  // namespace hatirjheel

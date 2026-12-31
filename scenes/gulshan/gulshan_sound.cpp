#include "gulshan_sound.h"
#include "gulshan_sound_resources.h"

#include <windows.h>
#include <mmsystem.h>

namespace gulshan {

bool playAmbientSound(bool rain) {
    const int resource = rain ? GULSHAN_RAIN_TRACK : GULSHAN_TRAFFIC_TRACK;
    return PlaySoundW(MAKEINTRESOURCEW(resource), GetModuleHandleW(nullptr),
                      SND_ASYNC | SND_LOOP | SND_RESOURCE | SND_NODEFAULT) != FALSE;
}

void stopAmbientSound() {
    PlaySoundW(nullptr, nullptr, 0);
}

}  // namespace gulshan

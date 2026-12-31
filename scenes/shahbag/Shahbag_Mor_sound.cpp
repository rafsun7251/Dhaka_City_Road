// Original Shahbag WAV loops, embedded just like Gulshan and Hatirjheel.
#include <windows.h>
#include <mmsystem.h>
#include "Shahbag_Mor_sound.h"
#include "shahbag_sound_resources.h"

namespace ShahbagScene {
void playSound(bool rain, bool soundOn) {
    if (!soundOn) { PlaySoundW(nullptr, nullptr, 0); return; }
    const int resource = rain ? SHAHBAG_RAIN_TRACK : SHAHBAG_TRAFFIC_TRACK;
    PlaySoundW(MAKEINTRESOURCEW(resource), GetModuleHandleW(nullptr),
               SND_ASYNC | SND_LOOP | SND_RESOURCE | SND_NODEFAULT);
}
}

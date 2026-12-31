
#include <windows.h>
#include <mmsystem.h>
#include <vector>
#include <fstream>
#include <iterator>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <string>

#include "airport_sound.h"

namespace AirportSound
{

    const float TRAFFIC_VOLUME = 0.30f;
    const float PLANE_VOLUME   = 0.55f;
    const float RAIN_VOLUME    = 0.18f;

    const int sampleRate = 44100;
    const int blockSize = 1024;
    const int blockCount = 3;
    static HWAVEOUT device = NULL;
    static WAVEHDR headers[blockCount] = {};
    static short buffers[blockCount][blockSize];
    static int prepared = 0;
    static bool available = false;

    struct Clip
    {
        std::vector<float> samples;
        unsigned int rate;
        double cursor;
        float gain;
        Clip() : rate(44100), cursor(0.0), gain(0.0f) {}
    };
    static Clip traffic, plane, rain;

    static unsigned int read16(const unsigned char* p)
    {
        return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
    }

    static unsigned int read32(const unsigned char* p)
    {
        return read16(p) | (read16(p + 2) << 16);
    }

    static int signed16(const unsigned char* p)
    {
        unsigned int v = read16(p);
        return v >= 32768u ? (int)v - 65536 : (int)v;
    }

    static bool decodeWav(const unsigned char* bytes, size_t size, Clip& clip)
    {
        if(size < 12 || memcmp(bytes, "RIFF", 4) ||
           memcmp(bytes + 8, "WAVE", 4)) return false;

        unsigned int channels = 0, rate = 0;
        bool validFormat = false;
        const unsigned char* pcm = NULL;
        size_t pcmSize = 0;

        for(size_t offset = 12; offset + 8 <= size;)
        {
            unsigned int length = read32(bytes + offset + 4);
            size_t payload = offset + 8;
            if(length > size - payload) return false;
            const unsigned char* data = bytes + payload;
            if(!memcmp(bytes + offset, "fmt ", 4) && length >= 16)
            {
                channels = read16(data + 2);
                rate = read32(data + 4);
                validFormat = read16(data) == 1 &&
                              (channels == 1 || channels == 2) &&
                              rate >= 8000 && rate <= 192000 &&
                              read16(data + 12) == channels * 2 &&
                              read16(data + 14) == 16;
            }
            else if(!memcmp(bytes + offset, "data", 4))
            {
                pcm = data;
                pcmSize = length;
            }
            offset = payload + length;
            if(length & 1) ++offset;
        }
        if(!validFormat || !pcm || pcmSize < channels * 4 ||
           pcmSize % (channels * 2)) return false;

        clip.samples.resize(pcmSize / (channels * 2));
        clip.rate = rate;
        clip.cursor = 0.0;
        clip.gain = 0.0f;
        for(size_t i = 0; i < clip.samples.size(); ++i)
        {
            int sample = signed16(pcm + i * channels * 2);
            if(channels == 2)
                sample = (sample + signed16(pcm + i * 4 + 2)) / 2;
            clip.samples[i] = sample / 32768.0f;
        }
        return true;
    }

    static bool loadFromPath(const std::string& path, Clip& clip)
    {
        std::ifstream file(path.c_str(), std::ios::binary);
        if(!file) return false;
        std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)),
                                         std::istreambuf_iterator<char>());
        if(bytes.empty() || !decodeWav(&bytes[0], bytes.size(), clip)) return false;
        printf("Loaded %s\n", path.c_str());
        return true;
    }

    static void loadClip(const char* fileName, Clip& clip)
    {
        clip = Clip();

        const char* prefixes[] = {"audio/airport/", "../audio/airport/", "../../audio/airport/"};
        for(int i = 0; i < 3; ++i)
            if(loadFromPath(std::string(prefixes[i]) + fileName, clip)) return;


        char path[4096];
        DWORD count = GetModuleFileNameA(NULL, path, sizeof(path));
        if(count > 0 && count < sizeof(path))
        {
            std::string exe(path, count);
            size_t slash = exe.find_last_of("/\\");
            if(slash != std::string::npos)
            {
                std::string base = exe.substr(0, slash + 1);
                for(int i = 0; i < 3; ++i)
                    if(loadFromPath(base + prefixes[i] + fileName, clip)) return;
            }
        }
        printf("Missing or unsupported WAV: audio/airport/%s (this track will be silent)\n",
               fileName);
    }

    static float clamp01(float v)
    {
        if(v < 0.0f) return 0.0f;
        if(v > 1.0f) return 1.0f;
        return v;
    }

    static float at(const Clip& clip, double pos)
    {
        size_t a = (size_t)pos;
        size_t b = (a + 1) % clip.samples.size();
        float fraction = (float)(pos - a);
        return clip.samples[a] * (1.0f - fraction) + clip.samples[b] * fraction;
    }

    static float readLoop(Clip& clip)
    {
        if(clip.samples.empty()) return 0.0f;
        double length = (double)clip.samples.size();
        double fade = clip.rate * 0.04;
        if(fade > length / 4.0) fade = length / 4.0;

        float value = at(clip, clip.cursor);
        if(clip.cursor >= length - fade)
        {
            double offset = clip.cursor - (length - fade);
            float t = (float)(offset / fade);
            value = value * (1.0f - t) + at(clip, offset) * t;
        }
        clip.cursor += (double)clip.rate / sampleRate;
        while(clip.cursor >= length) clip.cursor -= length - fade;
        return value;
    }

    static float playTrack(Clip& clip, float target)
    {

        clip.gain += (target - clip.gain) * 0.003f;
        if(clip.gain < 0.0001f && target == 0.0f)
        {
            clip.gain = 0.0f;
            return 0.0f;
        }
        return clip.gain * readLoop(clip);
    }

    static void fillBlock(short* output, bool trafficMoving, bool planeFlying,
                          bool raining, float planeX)
    {

        if(planeX >= 1330.0f) plane.cursor = 0.0;

        float planeStrength = 0.0f;
        if(planeFlying && !plane.samples.empty())
        {
            float fadeIn = clamp01((1330.0f - planeX) / 240.0f);
            float fadeOut = clamp01((planeX + 130.0f) / 240.0f);
            planeStrength = fadeIn * fadeOut;
        }


        const float trafficTarget = trafficMoving
            ? TRAFFIC_VOLUME * (1.0f - 0.60f * planeStrength) : 0.0f;
        const float planeTarget = PLANE_VOLUME * planeStrength;
        const float rainTarget = raining
            ? RAIN_VOLUME * (1.0f - 0.35f * planeStrength) : 0.0f;

        for(int i = 0; i < blockSize; ++i)
        {
            float mixed = playTrack(traffic, trafficTarget)
                        + playTrack(plane, planeTarget)
                        + playTrack(rain, rainTarget);
            if(mixed > 0.98f) mixed = 0.98f;
            if(mixed < -0.98f) mixed = -0.98f;
            output[i] = (short)(mixed * 32767.0f);
        }
    }

    void shutdown()
    {
        available = false;
        if(!device) return;
        waveOutReset(device);
        for(int i = 0; i < prepared; ++i)
            waveOutUnprepareHeader(device, &headers[i], sizeof(WAVEHDR));
        waveOutClose(device);
        device = NULL;
        prepared = 0;
        memset(headers, 0, sizeof(headers));
    }

    void initialize()
    {
        if(available) return;
        loadClip("traffic.wav", traffic);
        loadClip("airplane.wav", plane);
        loadClip("rain.wav", rain);
        if(traffic.samples.empty() && plane.samples.empty() && rain.samples.empty())
            return;

        WAVEFORMATEX format = {};
        format.wFormatTag = WAVE_FORMAT_PCM;
        format.nChannels = 1;
        format.nSamplesPerSec = sampleRate;
        format.wBitsPerSample = 16;
        format.nBlockAlign = 2;
        format.nAvgBytesPerSec = sampleRate * 2;

        if(waveOutOpen(&device, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL)
           != MMSYSERR_NOERROR)
        {
            device = NULL;
            printf("Sound unavailable: cannot open audio device.\n");
            return;
        }

        for(int i = 0; i < blockCount; ++i)
        {
            headers[i].lpData = (LPSTR)buffers[i];
            headers[i].dwBufferLength = sizeof(buffers[i]);
            if(waveOutPrepareHeader(device, &headers[i], sizeof(WAVEHDR))
               != MMSYSERR_NOERROR)
            {
                printf("Sound unavailable: cannot prepare audio buffer.\n");
                shutdown();
                return;
            }
            ++prepared;
        }
        available = true;
        static bool registered = false;
        if (!registered) { atexit(shutdown); registered = true; }
    }

    bool ready()
    {
        return available;
    }

    void update(bool trafficMoving, bool planeFlying, bool raining, float planeX)
    {
        if(!available) return;
        for(int i = 0; i < blockCount; ++i)
        {
            if(!(headers[i].dwFlags & WHDR_INQUEUE))
            {
                fillBlock(buffers[i], trafficMoving, planeFlying, raining, planeX);
                if(waveOutWrite(device, &headers[i], sizeof(WAVEHDR))
                   != MMSYSERR_NOERROR)
                {
                    printf("Sound unavailable: playback error.\n");
                    shutdown();
                    return;
                }
            }
        }
    }
}

// PLING4 - Stereo-Echo (Ping-Pong). Nur std, kein JUCE.
#pragma once
#include <vector>
#include <algorithm>
#include <cmath>

namespace pling
{
class StereoEcho
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        size = (int) (sr * 2.0) + 8;
        bl.assign ((size_t) size, 0.0f);
        br.assign ((size_t) size, 0.0f);
        w = 0;
        cur = target = 0.3 * sr;
    }

    void set (float timeSec, float fb, float mix)
    {
        target = (double) std::clamp (timeSec, 0.01f, 1.9f) * sampleRate;
        feedback = std::clamp (fb, 0.0f, 0.92f);
        wet = mix;
    }

    void process (float& l, float& r) noexcept
    {
        cur += (target - cur) * 0.0005;
        double rp = (double) w - cur;
        while (rp < 0.0) rp += (double) size;
        const int i0 = (int) rp;
        const float fr = (float) (rp - (double) i0);
        const int i1 = (i0 + 1) % size;
        const float dl = bl[(size_t) i0] * (1.0f - fr) + bl[(size_t) i1] * fr;
        const float dr = br[(size_t) i0] * (1.0f - fr) + br[(size_t) i1] * fr;
        bl[(size_t) w] = l + feedback * dr;
        br[(size_t) w] = r + feedback * dl;
        if (++w >= size) w = 0;
        l += wet * dl;
        r += wet * dr;
    }

private:
    double sampleRate = 44100.0, cur = 0.0, target = 0.0;
    std::vector<float> bl, br;
    int size = 0, w = 0;
    float feedback = 0.3f, wet = 0.0f;
};
} // namespace pling

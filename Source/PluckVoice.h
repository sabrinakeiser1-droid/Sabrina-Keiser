// PLING4 - Waveguide-Pluck-Stimme (Karplus-Strong-Familie)
// Reines C++ (nur std), damit der DSP-Kern unabhaengig von JUCE testbar ist.
#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace pling
{
struct PluckParams
{
    float blend = 0.5f;     // 0 = warm, 1 = metallisch
    float decay = 2.5f;     // T60 in Sekunden
    float damping = 0.4f;   // Daempfung in der Schleife (Hoehen)
    float position = 0.2f;  // Anschlagsposition 0.05 .. 0.5
    float bright = 0.6f;    // Helligkeit der Anregung
    float stiff = 0.3f;     // Steifigkeit (Inharmonizitaet)
    float release = 0.4f;   // T60 nach Note-Off
};

class PluckVoice
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        buf.assign (kSize, 0.0f);
        excit.assign (kSize, 0.0f);
        active = false;
    }

    bool isActive() const noexcept { return active; }
    bool isReleased() const noexcept { return released; }
    int getNote() const noexcept { return note; }
    int64_t getAge() const noexcept { return age; }
    float getGainL() const noexcept { return gL; }
    float getGainR() const noexcept { return gR; }

    void noteOn (int midiNote, float velocity, const PluckParams& p, float bendSemis, float pan, float glideStart = 0.0f)
    {
        note = midiNote;
        glideOffset = glideStart;
        released = false;
        const float a = (std::clamp (pan, -1.0f, 1.0f) + 1.0f) * 0.78539816f; // 0..pi/2
        gL = std::cos (a);
        gR = std::sin (a);

        setup (p, bendSemis);

        std::fill (buf.begin(), buf.end(), 0.0f);
        const int n = N;

        // Anregung: gefiltertes Rauschen
        const float ea = std::clamp (0.95f * (1.0f - p.bright) * (1.0f + 0.3f * (1.0f - p.blend)), 0.0f, 0.97f);
        float s = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            s = (1.0f - ea) * nextNoise() + ea * s;
            excit[(size_t) i] = s;
        }

        // Anschlagsposition: Kammfilter
        const int pp = std::clamp ((int) std::lround (p.position * (float) n), 1, n - 1);
        for (int i = n - 1; i >= pp; --i)
            excit[(size_t) i] -= excit[(size_t) (i - pp)];

        // DC entfernen, auf konstante Lautheit normieren, Velocity anwenden
        double mean = 0.0;
        for (int i = 0; i < n; ++i) mean += excit[(size_t) i];
        mean /= (double) n;
        double e2 = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double v = excit[(size_t) i] - mean;
            e2 += v * v;
        }
        const double rms = std::sqrt (e2 / (double) n);
        const float vel = 0.12f + 0.88f * std::pow (std::clamp (velocity, 0.0f, 1.0f), 1.3f);
        const float scale = rms > 1.0e-9 ? (0.35f * vel) / (float) rms : 0.0f;
        for (int i = 0; i < n; ++i)
            buf[(size_t) i] = (excit[(size_t) i] - (float) mean) * scale;

        w = n & kMask;
        fx1 = fy1 = lpY = 0.0f;
        for (int k = 0; k < kStages; ++k) dx[k] = dy[k] = 0.0f;
        env = 0.0f;
        fade = 0.0f;
        age = 0;
        active = true;
    }

    void noteOff (const PluckParams& p, float bendSemis)
    {
        if (! active || released) return;
        released = true;
        setup (p, bendSemis);
    }

    // Koeffizienten bei Parameter-/Pitchbend-Aenderung nachfuehren
    void update (const PluckParams& p, float bendSemis)
    {
        if (active) setup (p, bendSemis);
    }

    // Legato / Glide: Tonhoehe aendern ohne neue Anregung
    void retune (int newNote, float startOffset) { note = newNote; glideOffset = startOffset; }
    float getSoundingPitch() const noexcept { return (float) note + glideOffset; }
    void stepGlide (float coeff) noexcept
    {
        glideOffset *= coeff;
        if (std::fabs (glideOffset) < 0.002f) glideOffset = 0.0f;
    }

    float tick() noexcept
    {
        const float x = buf[(size_t) ((w - N) & kMask)];

        // Bruchteil-Verzoegerung (Allpass)
        float y = eta * x + fx1 - eta * fy1;
        fx1 = x;
        fy1 = y;

        // Dispersion (Steifigkeit / metallischer Charakter)
        for (int k = 0; k < kStages; ++k)
        {
            const float yy = dispG * y + dx[k] - dispG * dy[k];
            dx[k] = y;
            dy[k] = yy;
            y = yy;
        }

        // Daempfungsfilter (Einpol-Tiefpass) und Schleifenverstaerkung
        lpY = (1.0f - lpA) * y + lpA * lpY;
        const float s = lpY * loopGain;
        buf[(size_t) w] = s;
        w = (w + 1) & kMask;

        env = std::max (std::fabs (s), env * 0.9997f);
        ++age;
        if (age > 256 && env < 1.0e-5f) active = false;

        fade = std::min (1.0f, fade + (1.0f / 64.0f));
        return s * fade;
    }

private:
    static constexpr int kSize = 1 << 16;
    static constexpr int kMask = kSize - 1;
    static constexpr int kStages = 3;

    void setup (const PluckParams& p, float bendSemis)
    {
        const double pi = 3.14159265358979323846;
        double freq = 440.0 * std::pow (2.0, ((double) note + (double) glideOffset - 69.0 + (double) bendSemis) / 12.0);
        freq = std::clamp (freq, 8.0, 0.45 * sampleRate);
        const double w0 = 2.0 * pi * freq / sampleRate;
        const double total = sampleRate / freq;

        // Tiefpass-Koeffizient
        double a = 0.04 + (0.85 - 0.04) * (double) p.damping;
        a *= 1.0 + 0.5 * (1.0 - (double) p.blend);
        a *= std::clamp (440.0 / freq, 0.15, 1.5);
        lpA = (float) std::clamp (a, 0.0, 0.97);

        // Dispersion: negatives g streckt die Obertoene (steife Saite / Glocke)
        dispG = (float) (-(0.02 + 0.55 * (double) p.stiff) * (double) p.blend);

        // Phasenlaufzeit der Schleifenfilter bei der Grundfrequenz -> Tonhoehenkorrektur
        const double lpPD = std::atan2 ((double) lpA * std::sin (w0), 1.0 - (double) lpA * std::cos (w0)) / w0;
        const double g = (double) dispG;
        const double dispPD = 1.0 - 2.0 * std::atan2 (g * std::sin (w0), 1.0 + g * std::cos (w0)) / w0;

        double target = total - lpPD - (double) kStages * dispPD;
        target = std::max (target, 2.5);
        target = std::min (target, (double) (kSize - 4));
        N = std::max (2, (int) std::floor (target - 0.5));
        const double frac = target - (double) N; // 0.5 .. 1.5
        eta = (float) ((1.0 - frac) / (1.0 + frac));

        // Schleifenverstaerkung aus T60
        double t60 = (double) p.decay;
        if (released) t60 = std::min (t60, (double) p.release);
        t60 = std::max (t60, 0.02);
        loopGain = (float) std::min (0.99999, std::pow (0.001, total / (sampleRate * t60)));
    }

    float nextNoise() noexcept
    {
        rng = rng * 1664525u + 1013904223u;
        return (float) (rng >> 8) * (1.0f / 8388608.0f) - 1.0f;
    }

    double sampleRate = 44100.0;
    std::vector<float> buf, excit;
    int w = 0, N = 100;
    float eta = 0.0f, lpA = 0.0f, dispG = 0.0f, loopGain = 0.99f;
    float fx1 = 0.0f, fy1 = 0.0f, lpY = 0.0f;
    float dx[kStages] {}, dy[kStages] {};
    float env = 0.0f, fade = 1.0f, gL = 0.7071f, gR = 0.7071f;
    int note = 60;
    float glideOffset = 0.0f;
    bool active = false, released = false;
    int64_t age = 0;
    uint32_t rng = 22222u;
};
} // namespace pling

// PLING4 - Arpeggiator (nur std, kein JUCE)
#pragma once
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace pling
{
class Arp
{
public:
    void prepare (double sr) { sampleRate = sr; reset(); }

    void reset()
    {
        held.clear();
        seq.clear();
        playing = false;
        stepPhase = 0.0;
        idx = 0;
        dirUp = true;
        first = true;
    }

    // dir: 0 Up, 1 Down, 2 UpDown, 3 Random
    void setParams (int dir_, int octaves_, double beats_, float gate_)
    {
        const int newOct = std::clamp (octaves_, 1, 4);
        if (newOct != octaves) { octaves = newOct; rebuild(); }
        dir = dir_;
        beats = beats_;
        gate = std::clamp (gate_, 0.05f, 1.0f);
    }

    void noteOn (int note, float vel)
    {
        const bool wasEmpty = held.empty();
        held.erase (std::remove_if (held.begin(), held.end(), [=] (const Held& h) { return h.note == note; }), held.end());
        held.push_back ({ note, vel });
        rebuild();
        if (wasEmpty) { stepPhase = 1.0e12; first = true; } // sofort triggern
    }

    void noteOff (int note)
    {
        held.erase (std::remove_if (held.begin(), held.end(), [=] (const Held& h) { return h.note == note; }), held.end());
        rebuild();
    }

    bool hasNotes() const { return ! held.empty(); }

    // emit (samplePos, isOn, note, velocity)
    template <class Emit>
    void run (int numSamples, double bpm, Emit&& emit)
    {
        const double stepLen = std::max (16.0, sampleRate * 60.0 / std::max (20.0, bpm) * beats);
        for (int i = 0; i < numSamples; ++i)
        {
            if (playing && --gateLeft <= 0)
            {
                emit (i, false, curNote, 0.0f);
                playing = false;
            }

            if (seq.empty())
            {
                if (playing) { emit (i, false, curNote, 0.0f); playing = false; }
                continue;
            }

            stepPhase += 1.0;
            if (stepPhase >= stepLen)
            {
                stepPhase = (stepPhase > 1.0e11) ? 0.0 : stepPhase - stepLen;
                if (stepPhase >= stepLen) stepPhase = 0.0;

                if (playing) { emit (i, false, curNote, 0.0f); playing = false; }
                const auto& s = seq[(size_t) pick()];
                curNote = s.note;
                emit (i, true, s.note, s.vel);
                playing = true;
                gateLeft = std::max (1, (int) std::lround (stepLen * (double) gate));
            }
        }
    }

private:
    struct Held { int note; float vel; };

    void rebuild()
    {
        auto sorted = held;
        std::sort (sorted.begin(), sorted.end(), [] (const Held& a, const Held& b) { return a.note < b.note; });
        seq.clear();
        for (int o = 0; o < octaves; ++o)
            for (auto h : sorted)
                if (h.note + 12 * o <= 127) seq.push_back ({ h.note + 12 * o, h.vel });
        if (idx >= (int) seq.size()) idx = 0;
    }

    int pick()
    {
        const int n = (int) seq.size();
        if (first)
        {
            first = false;
            dirUp = true;
            idx = (dir == 1) ? n - 1 : 0;
            if (dir == 3) idx = rnd() % n;
            return idx;
        }
        switch (dir)
        {
            case 0: idx = (idx + 1) % n; break;
            case 1: idx = idx - 1 < 0 ? n - 1 : idx - 1; break;
            case 2:
                if (n == 1) idx = 0;
                else if (dirUp) { idx++; if (idx >= n - 1) { idx = n - 1; dirUp = false; } }
                else            { idx--; if (idx <= 0)     { idx = 0;     dirUp = true;  } }
                break;
            default: idx = rnd() % n; break;
        }
        idx = std::clamp (idx, 0, n - 1);
        return idx;
    }

    int rnd() { rng = rng * 1664525u + 1013904223u; return (int) (rng >> 8); }

    double sampleRate = 44100.0, stepPhase = 0.0, beats = 0.5;
    std::vector<Held> held, seq;
    int idx = 0, dir = 0, octaves = 1, curNote = 0, gateLeft = 0;
    float gate = 0.6f;
    bool playing = false, dirUp = true, first = true;
    uint32_t rng = 12345u;
};
} // namespace pling

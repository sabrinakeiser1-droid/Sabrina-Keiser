#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    const char* const kIds[] = { "blend", "decay", "damping", "position", "bright", "stiff", "release",
                                 "reverbMix", "reverbSize", "echoMix", "echoTime", "echoFb", "gain" };
    constexpr int kNumParams = 13;

    struct Preset { const char* name; float v[kNumParams]; int arp; };
    const Preset kPresets[] = {
        { "Init",         { 0.50f, 2.5f, 0.40f, 0.20f, 0.60f, 0.30f, 0.40f, 0.20f, 0.50f, 0.00f, 0.300f, 0.35f, -6.0f }, 0 },
        { "Warm Nylon",   { 0.08f, 2.2f, 0.65f, 0.25f, 0.35f, 0.05f, 0.35f, 0.25f, 0.50f, 0.00f, 0.300f, 0.30f, -5.0f }, 0 },
        { "Glass Bell",   { 1.00f, 6.0f, 0.12f, 0.12f, 0.90f, 0.85f, 1.20f, 0.35f, 0.70f, 0.20f, 0.375f, 0.40f, -7.0f }, 0 },
        { "Sitar-ish",    { 0.70f, 3.0f, 0.25f, 0.07f, 0.85f, 0.60f, 0.50f, 0.15f, 0.40f, 0.10f, 0.250f, 0.30f, -6.0f }, 0 },
        { "Soft Harp",    { 0.30f, 4.5f, 0.35f, 0.30f, 0.50f, 0.15f, 0.80f, 0.40f, 0.65f, 0.15f, 0.400f, 0.40f, -6.0f }, 0 },
        { "Dark Kalimba", { 0.55f, 1.2f, 0.80f, 0.18f, 0.45f, 0.50f, 0.30f, 0.20f, 0.40f, 0.25f, 0.330f, 0.45f, -4.0f }, 0 },
        { "Metal Pling",  { 0.90f, 2.0f, 0.20f, 0.10f, 1.00f, 0.70f, 0.25f, 0.10f, 0.30f, 0.30f, 0.200f, 0.35f, -7.0f }, 0 },
        { "Arp Pling",    { 0.75f, 1.4f, 0.30f, 0.12f, 0.80f, 0.55f, 0.20f, 0.25f, 0.55f, 0.30f, 0.375f, 0.40f, -7.0f }, 1 },
    };
    constexpr int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));
    const double kArpBeats[] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
}

juce::AudioProcessorValueTreeState::ParameterLayout Pling4AudioProcessor::createLayout()
{
    using P = juce::AudioParameterFloat;
    using R = juce::NormalisableRange<float>;
    juce::AudioProcessorValueTreeState::ParameterLayout l;

    auto add = [&] (const char* id, const char* name, R range, float def)
    {
        l.add (std::make_unique<P> (juce::ParameterID { id, 1 }, name, range, def));
    };
    auto addChoice = [&] (const char* id, const char* name, juce::StringArray items, int def)
    {
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def));
    };

    add ("blend",      "Blend (Warm-Metallic)", R (0.0f, 1.0f, 0.001f), 0.5f);
    add ("decay",      "Decay",                 R (0.1f, 12.0f, 0.01f, 0.4f), 2.5f);
    add ("damping",    "Damping",               R (0.0f, 1.0f, 0.001f), 0.4f);
    add ("position",   "Position",              R (0.05f, 0.5f, 0.001f), 0.2f);
    add ("bright",     "Brightness",            R (0.0f, 1.0f, 0.001f), 0.6f);
    add ("stiff",      "Stiffness",             R (0.0f, 1.0f, 0.001f), 0.3f);
    add ("release",    "Release",               R (0.05f, 3.0f, 0.01f, 0.5f), 0.4f);
    add ("reverbMix",  "Reverb Mix",            R (0.0f, 1.0f, 0.001f), 0.2f);
    add ("reverbSize", "Reverb Size",           R (0.0f, 1.0f, 0.001f), 0.5f);
    add ("echoMix",    "Echo Mix",              R (0.0f, 1.0f, 0.001f), 0.0f);
    add ("echoTime",   "Echo Time",             R (0.05f, 1.0f, 0.001f), 0.3f);
    add ("echoFb",     "Echo Feedback",         R (0.0f, 0.9f, 0.001f), 0.35f);
    add ("gain",       "Output",                R (-24.0f, 12.0f, 0.1f), -6.0f);

    add ("lfoRate",    "LFO Rate",              R (0.05f, 20.0f, 0.001f, 0.4f), 5.0f);
    add ("lfoDepth",   "LFO Depth",             R (0.0f, 1.0f, 0.001f), 0.0f);
    add ("arpGate",    "Arp Gate",              R (0.05f, 1.0f, 0.001f), 0.6f);
    add ("glide",      "Glide",                 R (0.0f, 2.0f, 0.001f, 0.5f), 0.12f);

    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "maxVoices", 1 }, "Voices", 1, 8, 8));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "arpOn", 1 }, "Arp On", false));

    addChoice ("voiceMode", "Voice Mode", { "Poly", "Mono", "Legato" }, 0);
    addChoice ("lfoShape",  "LFO Shape",  { "Sine", "Tri", "Square", "S&H" }, 0);
    addChoice ("lfoDest",   "LFO Dest",   { "Pitch", "Blend", "Damping", "Stiffness" }, 0);
    addChoice ("arpDir",    "Arp Direction", { "Up", "Down", "UpDown", "Random" }, 0);
    addChoice ("arpRate",   "Arp Rate",   { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 1);
    addChoice ("arpOct",    "Arp Octaves", { "1", "2", "3" }, 1);
    return l;
}

Pling4AudioProcessor::Pling4AudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PLING4", createLayout())
{
    events.reserve (2048);
    noteStack.reserve (64);
}

void Pling4AudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    for (auto& v : voices) v.prepare (sampleRate);
    echo.prepare (sampleRate);
    arp.prepare (sampleRate);
    reverb.setSampleRate (sampleRate);
    reverb.reset();
    pitchBend = 0.0f;
    noteStack.clear();
    arpWasOn = false;
    lfoPhase = 0.0;
}

bool Pling4AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

pling::PluckVoice* Pling4AudioProcessor::findVoiceForNewNote()
{
    const int n = juce::jlimit (1, kNumVoices, curMaxV);
    for (int i = 0; i < n; ++i)
        if (! voices[(size_t) i].isActive()) return &voices[(size_t) i];

    pling::PluckVoice* best = &voices[0];
    auto score = [] (const pling::PluckVoice& v) { return (double) v.getAge() + (v.isReleased() ? 1.0e9 : 0.0); };
    for (int i = 0; i < n; ++i)
        if (score (voices[(size_t) i]) > score (*best)) best = &voices[(size_t) i];
    return best;
}

void Pling4AudioProcessor::handleNoteOn (int note, float vel)
{
    const float pan = 0.3f * std::sin ((float) (noteCounter++) * 2.399f);

    if (curMode == 0) // Poly
    {
        findVoiceForNewNote()->noteOn (note, vel, cur, pitchBend, pan);
        return;
    }

    // Mono / Legato: eine Stimme, Notenstapel fuer Rueckkehr zur vorherigen Note
    noteStack.erase (std::remove_if (noteStack.begin(), noteStack.end(),
                                     [=] (const std::pair<int, float>& e) { return e.first == note; }),
                     noteStack.end());
    noteStack.emplace_back (note, vel);

    auto& v = voices[0];
    const bool glide = curGlide >= 0.002f;
    const float start = (v.isActive() && glide) ? v.getSoundingPitch() - (float) note : 0.0f;

    if (curMode == 2 && v.isActive() && ! v.isReleased())
        v.retune (note, start);                       // Legato: keine neue Anregung
    else
        v.noteOn (note, vel, cur, pitchBend, pan, start);
}

void Pling4AudioProcessor::handleNoteOff (int note)
{
    if (curMode == 0)
    {
        for (auto& v : voices)
            if (v.isActive() && ! v.isReleased() && v.getNote() == note)
                v.noteOff (cur, pitchBend);
        return;
    }

    const bool wasCurrent = ! noteStack.empty() && noteStack.back().first == note;
    noteStack.erase (std::remove_if (noteStack.begin(), noteStack.end(),
                                     [=] (const std::pair<int, float>& e) { return e.first == note; }),
                     noteStack.end());
    if (! wasCurrent) return;

    auto& v = voices[0];
    if (noteStack.empty())
    {
        v.noteOff (cur, pitchBend);
        return;
    }

    const auto top = noteStack.back();
    const bool glide = curGlide >= 0.002f;
    const float start = (v.isActive() && glide) ? v.getSoundingPitch() - (float) top.first : 0.0f;
    if (curMode == 2 && v.isActive() && ! v.isReleased())
        v.retune (top.first, start);
    else
        v.noteOn (top.first, top.second, cur, pitchBend, 0.0f, start);
}

void Pling4AudioProcessor::handleAllOff()
{
    noteStack.clear();
    for (auto& v : voices)
        if (v.isActive()) v.noteOff (cur, pitchBend);
}

float Pling4AudioProcessor::nextLfo (int len, double rate, int shape)
{
    float v = 0.0f;
    const float ph = (float) lfoPhase;
    switch (shape)
    {
        case 0:  v = std::sin (juce::MathConstants<float>::twoPi * ph); break;
        case 1:  v = 4.0f * std::fabs (ph - 0.5f) - 1.0f; break;
        case 2:  v = ph < 0.5f ? 1.0f : -1.0f; break;
        default: v = lfoSH; break;
    }
    lfoPhase += rate * (double) len / sr;
    if (lfoPhase >= 1.0)
    {
        lfoPhase -= std::floor (lfoPhase);
        lfoRng = lfoRng * 1664525u + 1013904223u;
        lfoSH = (float) (lfoRng >> 8) * (1.0f / 8388608.0f) - 1.0f;
    }
    return v;
}

void Pling4AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    cur.blend    = get ("blend");
    cur.decay    = get ("decay");
    cur.damping  = get ("damping");
    cur.position = get ("position");
    cur.bright   = get ("bright");
    cur.stiff    = get ("stiff");
    cur.release  = get ("release");
    curMode  = (int) std::lround (get ("voiceMode"));
    curMaxV  = (int) std::lround (get ("maxVoices"));
    curGlide = get ("glide");

    const bool arpOn = get ("arpOn") > 0.5f;
    const int lfoShape = (int) std::lround (get ("lfoShape"));
    const int lfoDest  = (int) std::lround (get ("lfoDest"));
    const double lfoRate = (double) get ("lfoRate");
    const float lfoDepth = get ("lfoDepth");

    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) bpm = *b;

    // ---- Ereignisliste aufbauen (MIDI direkt oder ueber den Arpeggiator) ----
    events.clear();
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int t = juce::jlimit (0, juce::jmax (0, numSamples - 1), meta.samplePosition);

        if (msg.isNoteOn())
        {
            if (arpOn) arp.noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
            else events.push_back ({ t, EvType::NoteOn, msg.getNoteNumber(), msg.getFloatVelocity() });
        }
        else if (msg.isNoteOff())
        {
            if (arpOn) arp.noteOff (msg.getNoteNumber());
            else events.push_back ({ t, EvType::NoteOff, msg.getNoteNumber(), 0.0f });
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            arp.reset();
            events.push_back ({ t, EvType::AllOff, 0, 0.0f });
        }
        else if (msg.isPitchWheel())
        {
            events.push_back ({ t, EvType::Bend, 0, ((float) msg.getPitchWheelValue() - 8192.0f) / 8192.0f * 2.0f });
        }
    }

    if (arpOn)
    {
        const double beats = kArpBeats[juce::jlimit (0, 5, (int) std::lround (get ("arpRate")))];
        arp.setParams ((int) std::lround (get ("arpDir")), 1 + (int) std::lround (get ("arpOct")), beats, get ("arpGate"));
        arp.run (numSamples, bpm, [this] (int pos, bool on, int note, float vel)
        {
            events.push_back ({ pos, on ? EvType::NoteOn : EvType::NoteOff, note, vel });
        });
    }
    else if (arpWasOn)
    {
        arp.reset();
        events.push_back ({ 0, EvType::AllOff, 0, 0.0f });
    }
    arpWasOn = arpOn;

    std::stable_sort (events.begin(), events.end(), [] (const Ev& a, const Ev& b) { return a.pos < b.pos; });

    // ---- Rendern in kleinen Bloecken (LFO, Glide, Pitchbend nachfuehren) ----
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    auto renderRange = [&] (int s, int e)
    {
        while (s < e)
        {
            const int len = juce::jmin (kChunk, e - s);

            pling::PluckParams pm = cur;
            float bend = pitchBend;
            if (lfoDepth > 0.0001f)
            {
                const float lv = nextLfo (len, lfoRate, lfoShape) * lfoDepth;
                switch (lfoDest)
                {
                    case 0: bend += 2.0f * lv; break;
                    case 1: pm.blend   = juce::jlimit (0.0f, 1.0f, pm.blend   + 0.5f * lv); break;
                    case 2: pm.damping = juce::jlimit (0.0f, 1.0f, pm.damping + 0.5f * lv); break;
                    default: pm.stiff  = juce::jlimit (0.0f, 1.0f, pm.stiff   + 0.5f * lv); break;
                }
            }

            const float coeff = curGlide < 0.002f ? 0.0f
                              : (float) std::exp (-(double) len / (sr * (double) curGlide / 3.0));
            for (auto& v : voices)
                if (v.isActive()) { v.stepGlide (coeff); v.update (pm, bend); }

            for (int i = s; i < s + len; ++i)
            {
                float l = 0.0f, r = 0.0f;
                for (auto& v : voices)
                {
                    if (! v.isActive()) continue;
                    const float x = v.tick();
                    l += x * v.getGainL();
                    r += x * v.getGainR();
                }
                L[i] += l;
                if (R != nullptr) R[i] += r;
            }
            s += len;
        }
    };

    int pos = 0;
    for (const auto& ev : events)
    {
        renderRange (pos, ev.pos);
        pos = ev.pos;
        switch (ev.type)
        {
            case EvType::NoteOn:  handleNoteOn (ev.note, ev.value); break;
            case EvType::NoteOff: handleNoteOff (ev.note); break;
            case EvType::AllOff:  handleAllOff(); break;
            case EvType::Bend:    pitchBend = ev.value; break;
        }
    }
    renderRange (pos, numSamples);

    // ---- Effekte ----
    echo.set (get ("echoTime"), get ("echoFb"), get ("echoMix"));
    for (int i = 0; i < numSamples; ++i)
    {
        float l = L[i];
        float r = R != nullptr ? R[i] : l;
        echo.process (l, r);
        L[i] = l;
        if (R != nullptr) R[i] = r;
    }

    juce::Reverb::Parameters rp;
    rp.roomSize = get ("reverbSize");
    rp.damping = 0.5f;
    rp.wetLevel = get ("reverbMix") * 0.5f;
    rp.dryLevel = 1.0f;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    if (R != nullptr) reverb.processStereo (L, R, numSamples);
    else              reverb.processMono (L, numSamples);

    const float g = juce::Decibels::decibelsToGain (get ("gain"));
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        float* d = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
            d[i] = std::tanh (d[i] * g);
    }

    // Scope fuettern
    int w = scopeWrite.load (std::memory_order_relaxed);
    for (int i = 0; i < numSamples; ++i)
    {
        const float m = R != nullptr ? 0.5f * (L[i] + R[i]) : L[i];
        scope[(size_t) (w & (kScopeSize - 1))].store (m, std::memory_order_relaxed);
        ++w;
    }
    scopeWrite.store (w & (kScopeSize - 1), std::memory_order_release);
}

int Pling4AudioProcessor::getNumPrograms() { return kNumPresets; }
const juce::String Pling4AudioProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, kNumPresets) ? juce::String (kPresets[index].name) : juce::String();
}

void Pling4AudioProcessor::setParam (const juce::String& id, float plainValue)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
}

void Pling4AudioProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, kNumPresets)) return;
    currentProgram = index;
    for (int i = 0; i < kNumParams; ++i)
        setParam (kIds[i], kPresets[index].v[i]);

    // Spielhilfen mit sinnvollen Standardwerten
    setParam ("voiceMode", 0.0f);
    setParam ("glide", 0.12f);
    setParam ("lfoDepth", 0.0f);
    setParam ("arpOn", kPresets[index].arp != 0 ? 1.0f : 0.0f);
    setParam ("arpDir", 0.0f);
    setParam ("arpRate", kPresets[index].arp != 0 ? 3.0f : 1.0f);
    setParam ("arpOct", 1.0f);
}

void Pling4AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
    {
        xml->setAttribute ("program", currentProgram);
        copyXmlToBinary (*xml, destData);
    }
}

void Pling4AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            currentProgram = juce::jlimit (0, kNumPresets - 1, xml->getIntAttribute ("program", 0));
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
        }
}

juce::AudioProcessorEditor* Pling4AudioProcessor::createEditor()
{
    return new Pling4AudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Pling4AudioProcessor();
}

#pragma once
#include <JuceHeader.h>
#include "PluckVoice.h"
#include "Effects.h"
#include "Arp.h"

class Pling4AudioProcessor : public juce::AudioProcessor
{
public:
    Pling4AudioProcessor();
    ~Pling4AudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "PLING4"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Scope-Daten fuer die Oberflaeche (Audio-Thread schreibt, GUI liest)
    static constexpr int kScopeSize = 1024;
    std::array<std::atomic<float>, kScopeSize> scope {};
    std::atomic<int> scopeWrite { 0 };

private:
    enum class EvType { NoteOn, NoteOff, AllOff, Bend };
    struct Ev { int pos; EvType type; int note; float value; };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void setParam (const juce::String& id, float plainValue);
    float get (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    pling::PluckVoice* findVoiceForNewNote();
    void handleNoteOn (int note, float vel);
    void handleNoteOff (int note);
    void handleAllOff();
    float nextLfo (int len, double rate, int shape);

    static constexpr int kNumVoices = 8;
    static constexpr int kChunk = 32;
    std::array<pling::PluckVoice, kNumVoices> voices;
    pling::StereoEcho echo;
    pling::Arp arp;
    juce::Reverb reverb;
    std::vector<Ev> events;
    std::vector<std::pair<int, float>> noteStack; // fuer Mono/Legato

    // aktuelle Block-Einstellungen
    pling::PluckParams cur;
    int curMode = 0, curMaxV = 8;
    float curGlide = 0.0f;

    double sr = 44100.0;
    float pitchBend = 0.0f;
    int noteCounter = 0;
    int currentProgram = 0;
    bool arpWasOn = false;
    double lfoPhase = 0.0;
    float lfoSH = 0.0f;
    uint32_t lfoRng = 777u;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Pling4AudioProcessor)
};

#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// ---------------------------------------------------------------- Look & Feel
class PlingLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PlingLookAndFeel();
    juce::Colour accent { 0xffffa040 };

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float pos, float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
};

// ---------------------------------------------------------------- Scope
class ScopeView : public juce::Component, private juce::Timer
{
public:
    explicit ScopeView (Pling4AudioProcessor& p) : proc (p) { startTimerHz (30); }
    void setColour (juce::Colour c) { colour = c; }
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override { repaint(); }
    Pling4AudioProcessor& proc;
    juce::Colour colour { 0xffffa040 };
};

// ---------------------------------------------------------------- Editor
class Pling4AudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit Pling4AudioProcessorEditor (Pling4AudioProcessor&);
    ~Pling4AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<SliderAtt> att;
    };
    struct Combo
    {
        juce::ComboBox box;
        std::unique_ptr<ComboAtt> att;
    };
    struct Panel   { juce::Rectangle<int> r; juce::String title; };
    struct Caption { juce::Rectangle<int> r; juce::String text; };

    static constexpr int kNumKnobs = 18;
    static constexpr int kNumCombos = 5;

    void updateAccent();
    void rebuildBackground();
    void placeKnob (int index, juce::Rectangle<int> cell);
    void placeCombo (int index, juce::Rectangle<int> area, const juce::String& caption);

    Pling4AudioProcessor& proc;
    PlingLookAndFeel lnf;
    std::array<Knob, kNumKnobs> knobs;
    std::array<Combo, kNumCombos> combos;
    juce::ToggleButton arpButton { "ARP ON" };
    std::unique_ptr<ButtonAtt> arpAtt;
    std::array<juce::TextButton, 3> modeButtons;
    std::unique_ptr<juce::ParameterAttachment> modeAtt;
    juce::ComboBox presetBox;
    ScopeView scope;

    std::vector<Panel> panels;
    std::vector<Caption> captions;
    juce::Rectangle<int> logoArea;
    juce::Image background;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Pling4AudioProcessorEditor)
};

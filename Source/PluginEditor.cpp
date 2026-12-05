#include "PluginEditor.h"

namespace
{
    const juce::Colour kWarm  { 0xffffa040 };
    const juce::Colour kMetal { 0xff5fd3ff };

    enum KnobId { K_BLEND, K_DECAY, K_DAMP, K_POS, K_BRIGHT, K_STIFF, K_RELEASE,
                  K_REVMIX, K_REVSIZE, K_ECHOMIX, K_ECHOTIME, K_ECHOFB, K_GAIN,
                  K_LFORATE, K_LFODEPTH, K_ARPGATE, K_GLIDE, K_VOICES };

    struct KnobDef { const char* id; const char* name; const char* suffix; int decimals; };
    const KnobDef kDefs[18] = {
        { "blend",      "BLEND",     "",    2 },
        { "decay",      "DECAY",     " s",  2 },
        { "damping",    "DAMPING",   "",    2 },
        { "position",   "POSITION",  "",    2 },
        { "bright",     "BRIGHT",    "",    2 },
        { "stiff",      "STIFFNESS", "",    2 },
        { "release",    "RELEASE",   " s",  2 },
        { "reverbMix",  "REVERB",    "",    2 },
        { "reverbSize", "SIZE",      "",    2 },
        { "echoMix",    "ECHO",      "",    2 },
        { "echoTime",   "TIME",      " s",  2 },
        { "echoFb",     "FEEDBACK",  "",    2 },
        { "gain",       "OUTPUT",    " dB", 1 },
        { "lfoRate",    "RATE",      " Hz", 2 },
        { "lfoDepth",   "DEPTH",     "",    2 },
        { "arpGate",    "GATE",      "",    2 },
        { "glide",      "GLIDE",     " s",  2 },
        { "maxVoices",  "VOICES",    "",    0 },
    };

    const char* const kComboIds[5] = { "lfoShape", "lfoDest", "arpDir", "arpRate", "arpOct" };
}

// ================================================================ Look & Feel
PlingLookAndFeel::PlingLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff15171c));
    setColour (juce::ComboBox::textColourId, juce::Colour (0xffd8dce6));
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0x40ffffff));
    setColour (juce::ComboBox::arrowColourId, juce::Colour (0xff9aa0b0));
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff15171c));
    setColour (juce::PopupMenu::textColourId, juce::Colour (0xffd8dce6));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff2a2e38));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void PlingLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float pos, float startAngle, float endAngle, juce::Slider&)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float thick = juce::jmax (3.0f, r * 0.10f);

    juce::Path track;
    track.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0x28ffffff));
    g.strokePath (track, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, angle, true);
    g.setColour (accent);
    g.strokePath (val, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Metallkappe
    const float kr = r * 0.74f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4f5c), c.x - kr * 0.5f, c.y - kr,
                                             juce::Colour (0xff16181d), c.x + kr * 0.5f, c.y + kr, false));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
    g.setColour (juce::Colour (0x38ffffff));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f, 1.0f);
    for (int i = 1; i <= 3; ++i) // feine Rillen
    {
        const float rr = kr * (0.25f * (float) i + 0.1f);
        g.setColour (juce::Colour (0x10ffffff));
        g.drawEllipse (c.x - rr, c.y - rr, rr * 2.0f, rr * 2.0f, 0.8f);
    }

    juce::Path ptr;
    ptr.addRoundedRectangle (-1.8f, -kr * 0.92f, 3.6f, kr * 0.42f, 1.5f);
    g.setColour (accent.brighter (0.3f));
    g.fillPath (ptr, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

void PlingLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    const auto r = b.getLocalBounds().toFloat();
    const float d = 14.0f;
    const auto led = juce::Rectangle<float> (r.getX() + 4.0f, r.getCentreY() - d * 0.5f, d, d);
    const bool on = b.getToggleState();

    if (on)
    {
        g.setColour (juce::Colour (0xffff3b30).withAlpha (0.25f));
        g.fillEllipse (led.expanded (4.0f));
    }
    g.setColour (on ? juce::Colour (0xffff3b30) : juce::Colour (0xff3a1210));
    g.fillEllipse (led);
    g.setColour (juce::Colour (highlighted ? 0x80ffffff : 0x40ffffff));
    g.drawEllipse (led, 1.0f);

    g.setColour (juce::Colour (0xffd8dce6));
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (d + 12.0f).toNearestInt(), juce::Justification::centredLeft);
}

void PlingLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? accent.withAlpha (0.22f) : juce::Colour (highlighted ? 0xff22252d : 0xff1a1c22));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (on ? accent : juce::Colour (0x40ffffff));
    g.drawRoundedRectangle (r, 4.0f, 1.2f);
}

void PlingLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setColour (b.getToggleState() ? accent.brighter (0.2f) : juce::Colour (0xff9aa0b0));
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

// ================================================================ Scope
void ScopeView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff07090c));
    g.fillRoundedRectangle (r, 5.0f);

    // Raster
    g.setColour (juce::Colour (0x14ffffff));
    for (int i = 1; i < 8; ++i)
        g.drawVerticalLine ((int) (r.getX() + r.getWidth() * (float) i / 8.0f), r.getY(), r.getBottom());
    for (int i = 1; i < 4; ++i)
        g.drawHorizontalLine ((int) (r.getY() + r.getHeight() * (float) i / 4.0f), r.getX(), r.getRight());

    constexpr int N = Pling4AudioProcessor::kScopeSize;
    std::array<float, N> x {};
    const int w = proc.scopeWrite.load (std::memory_order_acquire);
    for (int i = 0; i < N; ++i)
        x[(size_t) i] = proc.scope[(size_t) ((w + i) & (N - 1))].load (std::memory_order_relaxed);

    // Trigger: steigender Nulldurchgang
    int start = 0;
    for (int i = 1; i < N / 2; ++i)
        if (x[(size_t) (i - 1)] < 0.0f && x[(size_t) i] >= 0.0f) { start = i; break; }

    const int len = N / 2;
    float pk = 0.05f;
    for (int i = 0; i < len; ++i) pk = juce::jmax (pk, std::fabs (x[(size_t) (start + i)]));
    const float scale = 0.42f / pk;

    juce::Path path;
    for (int i = 0; i < len; ++i)
    {
        const float px = r.getX() + r.getWidth() * (float) i / (float) (len - 1);
        const float py = r.getCentreY() - x[(size_t) (start + i)] * scale * r.getHeight();
        if (i == 0) path.startNewSubPath (px, py); else path.lineTo (px, py);
    }
    g.setColour (colour.withAlpha (0.25f));
    g.strokePath (path, juce::PathStrokeType (4.0f));
    g.setColour (colour);
    g.strokePath (path, juce::PathStrokeType (1.5f));

    g.setColour (juce::Colour (0x30ffffff));
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
}

// ================================================================ Editor
Pling4AudioProcessorEditor::Pling4AudioProcessorEditor (Pling4AudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), scope (p)
{
    setLookAndFeel (&lnf);
    setSize (1180, 610);

    for (int i = 0; i < kNumKnobs; ++i)
    {
        auto& k = knobs[(size_t) i];
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
        k.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffd8dce6));
        k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        k.slider.setTextValueSuffix (kDefs[i].suffix);
        k.slider.setNumDecimalPlacesToDisplay (kDefs[i].decimals);
        k.att = std::make_unique<SliderAtt> (proc.apvts, kDefs[i].id, k.slider);

        k.label.setText (kDefs[i].name, juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);
        k.label.setFont (juce::Font (juce::FontOptions (i == K_BLEND ? 16.0f : 11.5f, juce::Font::bold)));
        k.label.setColour (juce::Label::textColourId, juce::Colour (0xffaab0c0));
        addAndMakeVisible (k.slider);
        addAndMakeVisible (k.label);
    }

    for (int i = 0; i < kNumCombos; ++i)
    {
        auto& c = combos[(size_t) i];
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (kComboIds[i])))
            c.box.addItemList (choice->choices, 1);
        c.att = std::make_unique<ComboAtt> (proc.apvts, kComboIds[i], c.box);
        addAndMakeVisible (c.box);
    }

    arpAtt = std::make_unique<ButtonAtt> (proc.apvts, "arpOn", arpButton);
    addAndMakeVisible (arpButton);

    static const char* const modeNames[3] = { "MONO", "LEGATO", "POLY" };
    static const int modeIndex[3] = { 1, 2, 0 }; // Parameter-Index: 0 Poly, 1 Mono, 2 Legato
    for (int i = 0; i < 3; ++i)
    {
        modeButtons[(size_t) i].setButtonText (modeNames[i]);
        modeButtons[(size_t) i].onClick = [this, i]
        {
            if (modeAtt != nullptr) modeAtt->setValueAsCompleteGesture ((float) modeIndex[i]);
        };
        addAndMakeVisible (modeButtons[(size_t) i]);
    }
    if (auto* mp = proc.apvts.getParameter ("voiceMode"))
    {
        modeAtt = std::make_unique<juce::ParameterAttachment> (*mp, [this] (float v)
        {
            const int idx = (int) std::lround (v);
            for (int i = 0; i < 3; ++i)
            {
                static const int mi[3] = { 1, 2, 0 };
                modeButtons[(size_t) i].setToggleState (mi[i] == idx, juce::dontSendNotification);
            }
            repaint();
        });
        modeAtt->sendInitialUpdate();
    }

    knobs[K_BLEND].slider.onValueChange = [this] { updateAccent(); };

    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedItemIndex (proc.getCurrentProgram(), juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedItemIndex()); };
    addAndMakeVisible (presetBox);

    addAndMakeVisible (scope);
    updateAccent();
}

Pling4AudioProcessorEditor::~Pling4AudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void Pling4AudioProcessorEditor::updateAccent()
{
    lnf.accent = kWarm.interpolatedWith (kMetal, (float) knobs[K_BLEND].slider.getValue());
    scope.setColour (lnf.accent);
    repaint();
}

void Pling4AudioProcessorEditor::rebuildBackground()
{
    const int w = getWidth(), h = getHeight();
    if (w <= 0 || h <= 0) return;
    background = juce::Image (juce::Image::ARGB, w, h, true);
    juce::Graphics g (background);

    // gebuerstetes Metall
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff23262e), 0.0f, 0.0f,
                                             juce::Colour (0xff0e1013), 0.0f, (float) h, false));
    g.fillAll();
    juce::Random rnd (42);
    for (int y = 0; y < h; ++y)
    {
        g.setColour (juce::Colour::fromFloatRGBA (1.0f, 1.0f, 1.0f, rnd.nextFloat() * 0.03f));
        g.drawHorizontalLine (y, 0.0f, (float) w);
        g.setColour (juce::Colour::fromFloatRGBA (0.0f, 0.0f, 0.0f, rnd.nextFloat() * 0.10f));
        g.drawHorizontalLine (y, 0.0f, (float) w);
    }

    // Holzseiten
    const int wood = 26;
    juce::Random wr (7);
    for (int side = 0; side < 2; ++side)
    {
        const int x0 = side == 0 ? 0 : w - wood;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6a3d1c), (float) x0, 0.0f,
                                                 juce::Colour (0xff3b2111), (float) (x0 + wood), 0.0f, false));
        g.fillRect (x0, 0, wood, h);
        for (int k = 0; k < 46; ++k)
        {
            juce::Path grain;
            const float gx = (float) x0 + wr.nextFloat() * (float) wood;
            const float amp = 1.0f + wr.nextFloat() * 3.0f;
            const float ph = wr.nextFloat() * 6.28f;
            for (int y = 0; y <= h; y += 6)
            {
                const float px = juce::jlimit ((float) x0, (float) (x0 + wood), gx + amp * std::sin ((float) y * 0.02f + ph));
                if (y == 0) grain.startNewSubPath (px, 0.0f); else grain.lineTo (px, (float) y);
            }
            g.setColour (juce::Colour::fromFloatRGBA (0.0f, 0.0f, 0.0f, 0.10f + wr.nextFloat() * 0.25f));
            g.strokePath (grain, juce::PathStrokeType (0.6f + wr.nextFloat()));
        }
        g.setColour (juce::Colour (0x66000000));
        g.drawVerticalLine (side == 0 ? wood - 1 : x0, 0.0f, (float) h);
    }
}

void Pling4AudioProcessorEditor::placeKnob (int index, juce::Rectangle<int> cell)
{
    auto& k = knobs[(size_t) index];
    k.label.setBounds (cell.removeFromTop (index == K_BLEND ? 24 : 18));
    k.slider.setBounds (cell);
}

void Pling4AudioProcessorEditor::placeCombo (int index, juce::Rectangle<int> area, const juce::String& caption)
{
    captions.push_back ({ area.removeFromTop (15), caption });
    combos[(size_t) index].box.setBounds (area.removeFromTop (26));
}

void Pling4AudioProcessorEditor::resized()
{
    rebuildBackground();
    panels.clear();
    captions.clear();

    auto inner = getLocalBounds().reduced (26, 0);
    auto header = inner.removeFromTop (78);
    logoArea = header.withSizeKeepingCentre (360, 64);
    presetBox.setBounds (header.removeFromRight (210).reduced (6, 24));

    inner = inner.reduced (8, 0);
    auto mainRow = inner.removeFromTop (312);
    inner.removeFromTop (6);
    auto bottomRow = inner.removeFromTop (190);

    // ---- obere Reihe: LFO | BLEND+SCOPE | STRING | SPACE/OUTPUT ----
    auto colLfo    = mainRow.removeFromLeft (170).reduced (3);
    auto colCenter = mainRow.removeFromLeft (330).reduced (3);
    auto colString = mainRow.removeFromLeft (300).reduced (3);
    auto colSpace  = mainRow.reduced (3);

    panels.push_back ({ colLfo, "LFO" });
    {
        auto a = colLfo.reduced (10, 0);
        a.removeFromTop (28);
        placeCombo (0, a.removeFromTop (44), "WAVE");
        a.removeFromTop (4);
        placeCombo (1, a.removeFromTop (44), "DEST");
        a.removeFromTop (6);
        auto kr = a.removeFromTop (130);
        placeKnob (K_LFORATE, kr.removeFromLeft (kr.getWidth() / 2));
        placeKnob (K_LFODEPTH, kr);
    }

    panels.push_back ({ colCenter, "TONE" });
    {
        auto a = colCenter.reduced (10, 0);
        a.removeFromTop (22);
        auto scopeArea = a.removeFromBottom (92).reduced (0, 2);
        scope.setBounds (scopeArea);
        placeKnob (K_BLEND, a.withSizeKeepingCentre (200, a.getHeight()));
    }

    panels.push_back ({ colString, "STRING" });
    {
        auto a = colString.reduced (6, 0);
        a.removeFromTop (26);
        const int rowH = a.getHeight() / 2;
        const int ids[6] = { K_DECAY, K_DAMP, K_POS, K_BRIGHT, K_STIFF, K_RELEASE };
        for (int row = 0; row < 2; ++row)
        {
            auto r = a.removeFromTop (rowH);
            const int cw = r.getWidth() / 3;
            for (int c = 0; c < 3; ++c)
                placeKnob (ids[row * 3 + c], r.removeFromLeft (cw));
        }
    }

    panels.push_back ({ colSpace, "SPACE / OUTPUT" });
    {
        auto a = colSpace.reduced (6, 0);
        a.removeFromTop (26);
        const int rowH = a.getHeight() / 2;
        const int ids[6] = { K_REVMIX, K_REVSIZE, K_GAIN, K_ECHOMIX, K_ECHOTIME, K_ECHOFB };
        for (int row = 0; row < 2; ++row)
        {
            auto r = a.removeFromTop (rowH);
            const int cw = r.getWidth() / 3;
            for (int c = 0; c < 3; ++c)
                placeKnob (ids[row * 3 + c], r.removeFromLeft (cw));
        }
    }

    // ---- untere Reihe: ARPEGGIATOR | PERFORMANCE ----
    auto colArp  = bottomRow.removeFromLeft (560).reduced (3);
    auto colPerf = bottomRow.reduced (3);

    panels.push_back ({ colArp, "ARPEGGIATOR" });
    {
        auto a = colArp.reduced (14, 0);
        a.removeFromTop (34);
        arpButton.setBounds (a.removeFromLeft (110).withHeight (30).translated (0, 6));
        a.removeFromLeft (10);
        auto gate = a.removeFromRight (110);
        placeKnob (K_ARPGATE, gate);
        const int cw = a.getWidth() / 3;
        placeCombo (2, a.removeFromLeft (cw).reduced (6, 0).withTrimmedTop (6), "DIRECTION");
        placeCombo (3, a.removeFromLeft (cw).reduced (6, 0).withTrimmedTop (6), "RATE");
        placeCombo (4, a.reduced (6, 0).withTrimmedTop (6), "OCTAVES");
    }

    panels.push_back ({ colPerf, "PERFORMANCE" });
    {
        auto a = colPerf.reduced (14, 0);
        a.removeFromTop (34);
        auto buttons = a.removeFromTop (30);
        const int bw = buttons.getWidth() / 3;
        for (int i = 0; i < 3; ++i)
            modeButtons[(size_t) i].setBounds (buttons.removeFromLeft (bw).reduced (3, 0));
        a.removeFromTop (6);
        auto kr = a.withSizeKeepingCentre (260, a.getHeight());
        placeKnob (K_GLIDE, kr.removeFromLeft (130));
        placeKnob (K_VOICES, kr);
    }
}

void Pling4AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.drawImageAt (background, 0, 0);

    // Panels
    for (const auto& p : panels)
    {
        const auto r = p.r.toFloat();
        g.setColour (juce::Colour (0xff0f1115).withAlpha (0.72f));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (juce::Colour (0x26ffffff));
        g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);

        g.setColour (juce::Colour (0xff9aa0b0));
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        g.drawText (p.title, p.r.getX() + 12, p.r.getY() + 6, p.r.getWidth() - 24, 18, juce::Justification::centredLeft);
        g.setColour (juce::Colour (0x22ffffff));
        g.drawHorizontalLine (p.r.getY() + 26, (float) p.r.getX() + 10.0f, (float) p.r.getRight() - 10.0f);
    }

    g.setColour (juce::Colour (0xff8a90a0));
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    for (const auto& c : captions)
        g.drawText (c.text, c.r, juce::Justification::centredLeft);

    // Logo: Metall-Schriftzug mit Akzentlinie
    juce::GlyphArrangement ga;
    ga.addLineOfText (juce::Font (juce::FontOptions (46.0f, juce::Font::bold)), "P L I N G 4", 0.0f, 0.0f);
    juce::Path logo;
    ga.createPath (logo);
    const auto lb = logo.getBounds();
    logo.applyTransform (juce::AffineTransform::translation ((float) logoArea.getCentreX() - lb.getCentreX(),
                                                             (float) logoArea.getCentreY() - lb.getCentreY() - 2.0f));
    const auto nb = logo.getBounds();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff0f2f6), 0.0f, nb.getY(),
                                             juce::Colour (0xff5d6372), 0.0f, nb.getBottom(), false));
    g.fillPath (logo);
    g.setColour (lnf.accent);
    g.fillRect (nb.getX(), nb.getBottom() + 6.0f, nb.getWidth(), 2.0f);

    g.setColour (juce::Colour (0xff8a90a0));
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("WAVEGUIDE PLUCK SYNTHESIZER", 40, 26, 300, 20, juce::Justification::centredLeft);
}

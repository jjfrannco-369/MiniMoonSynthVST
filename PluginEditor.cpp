#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

void MiniMoonLookAndFeel::setSwitchAccent (juce::ToggleButton* btn, SwitchAccent accent)
{
    if (btn != nullptr)
        accents[btn] = accent;
}

void MiniMoonLookAndFeel::setKnobScale (juce::Slider* slider, KnobScaleStyle scale)
{
    if (slider != nullptr)
        knobScales[slider] = scale;
}

void MiniMoonLookAndFeel::setRotarySelector (juce::Slider* slider, RotarySelectorType type)
{
    if (slider != nullptr)
        selectorTypes[slider] = type;
}

void MiniMoonLookAndFeel::drawWaveformIcon (juce::Graphics& g, float cx, float cy, float size, int waveIdx, bool isSelected)
{
    const float hw = size * 0.55f;
    const float hh = size * 0.40f;
    juce::Path p;

    switch (waveIdx)
    {
        case 0: // Tri
            p.startNewSubPath (cx - hw, cy + hh * 0.3f);
            p.lineTo (cx - hw * 0.35f, cy - hh);
            p.lineTo (cx + hw * 0.35f, cy + hh);
            p.lineTo (cx + hw, cy - hh * 0.3f);
            break;

        case 1: // Tri/Saw
            p.startNewSubPath (cx - hw, cy + hh);
            p.lineTo (cx - hw * 0.25f, cy - hh);
            p.lineTo (cx + hw * 0.25f, cy + hh * 0.25f);
            p.lineTo (cx + hw, cy - hh);
            p.lineTo (cx + hw, cy + hh);
            break;

        case 2: // Saw
            p.startNewSubPath (cx - hw, cy + hh);
            p.lineTo (cx + hw * 0.85f, cy - hh);
            p.lineTo (cx + hw * 0.85f, cy + hh);
            break;

        case 3: // Square
            p.startNewSubPath (cx - hw, cy + hh);
            p.lineTo (cx - hw, cy - hh);
            p.lineTo (cx, cy - hh);
            p.lineTo (cx, cy + hh);
            p.lineTo (cx + hw, cy + hh);
            p.lineTo (cx + hw, cy - hh);
            break;

        case 4: // Wide Pulse
            p.startNewSubPath (cx - hw, cy + hh);
            p.lineTo (cx - hw, cy - hh);
            p.lineTo (cx + hw * 0.30f, cy - hh);
            p.lineTo (cx + hw * 0.30f, cy + hh);
            p.lineTo (cx + hw, cy + hh);
            break;

        case 5: // Narrow Pulse
            p.startNewSubPath (cx - hw, cy + hh);
            p.lineTo (cx - hw, cy - hh);
            p.lineTo (cx - hw * 0.35f, cy - hh);
            p.lineTo (cx - hw * 0.35f, cy + hh);
            p.lineTo (cx + hw, cy + hh);
            break;

        case 6: // Sine
        default:
            for (int i = 0; i <= 16; ++i)
            {
                const float t = static_cast<float> (i) / 16.0f;
                const float px = cx - hw + t * (hw * 2.0f);
                const float py = cy - std::sin (t * juce::MathConstants<float>::twoPi) * hh;
                if (i == 0) p.startNewSubPath (px, py);
                else        p.lineTo (px, py);
            }
            break;
    }

    if (isSelected)
    {
        g.setColour (juce::Colour (0x66ffae24));
        g.strokePath (p, juce::PathStrokeType (2.6f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xffffd666));
    }
    else
    {
        g.setColour (juce::Colour (0xffd5d0c5));
    }

    g.strokePath (p, juce::PathStrokeType (1.25f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
}

void MiniMoonLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPosProportional, float rotaryStartAngle,
                                              float rotaryEndAngle, juce::Slider& slider)
{
    const float w = static_cast<float> (width);
    const float h = static_cast<float> (height);
    const float cx = static_cast<float> (x) + w * 0.5f;
    const float cy = static_cast<float> (y) + h * 0.5f + 2.0f;

    RotarySelectorType selType = RotarySelectorType::none;
    if (const auto itSel = selectorTypes.find (&slider); itSel != selectorTypes.end())
        selType = itSel->second;

    const bool isSelector = (selType != RotarySelectorType::none);
    const float minDim = std::min (w, h);
    const float baseR = isSelector ? std::max (11.0f, minDim * 0.27f)
                                   : std::max (11.0f, minDim * 0.31f);

    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle)
                        - juce::MathConstants<float>::halfPi;

    // 1. SERIGRAFIA RADIAL EM VOLTA DO KNOB (Numeros, tracos ou desenhos de onda)
    if (selType == RotarySelectorType::oscRange)
    {
        const juce::StringArray ranges { "LO", "32'", "16'", "8'", "4'", "2'" };
        const int numItems = ranges.size();
        const int currentIdx = juce::roundToInt (sliderPosProportional * static_cast<float> (numItems - 1));
        const float labelR = baseR + 11.5f;
        const float tickR0 = baseR + 2.2f;
        const float tickR1 = baseR + 5.2f;

        g.setFont (juce::Font (8.5f, juce::Font::bold));
        for (int i = 0; i < numItems; ++i)
        {
            const float frac = static_cast<float> (i) / static_cast<float> (numItems - 1);
            const float a = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            const bool active = (i == currentIdx);

            g.setColour (active ? juce::Colour (0xffffcf56) : juce::Colour (0xffc8c3b8));
            g.drawLine (cx + std::cos (a) * tickR0, cy + std::sin (a) * tickR0,
                        cx + std::cos (a) * tickR1, cy + std::sin (a) * tickR1, active ? 1.5f : 1.0f);

            const float lx = cx + std::cos (a) * labelR;
            const float ly = cy + std::sin (a) * labelR;
            g.drawFittedText (ranges[i], juce::Rectangle<int> (static_cast<int> (lx - 13.0f), static_cast<int> (ly - 6.0f), 26, 12),
                              juce::Justification::centred, 1);
        }
    }
    else if (selType == RotarySelectorType::oscWaveform)
    {
        const int numWaves = 7;
        const int currentIdx = juce::roundToInt (sliderPosProportional * static_cast<float> (numWaves - 1));
        const float iconR = baseR + 12.0f;
        const float tickR0 = baseR + 2.0f;
        const float tickR1 = baseR + 4.8f;

        for (int i = 0; i < numWaves; ++i)
        {
            const float frac = static_cast<float> (i) / static_cast<float> (numWaves - 1);
            const float a = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            const bool active = (i == currentIdx);

            g.setColour (active ? juce::Colour (0xffffcf56) : juce::Colour (0xffb5b0a5));
            g.drawLine (cx + std::cos (a) * tickR0, cy + std::sin (a) * tickR0,
                        cx + std::cos (a) * tickR1, cy + std::sin (a) * tickR1, active ? 1.5f : 0.9f);

            const float ix = cx + std::cos (a) * iconR;
            const float iy = cy + std::sin (a) * iconR;
            drawWaveformIcon (g, ix, iy, 9.2f, i, active);
        }
    }
    else
    {
        KnobScaleStyle scale = KnobScaleStyle::zeroToTen;
        if (const auto itSc = knobScales.find (&slider); itSc != knobScales.end())
            scale = itSc->second;

        const int numTicks = 11;
        const float tickInner = baseR + 2.0f;
        const float tickOuterMaj = baseR + 5.6f;
        const float tickOuterMin = baseR + 3.8f;
        const float numRadius = baseR + 10.5f;

        g.setFont (juce::Font (7.8f, juce::Font::bold));

        for (int i = 0; i < numTicks; ++i)
        {
            const float frac = static_cast<float> (i) / static_cast<float> (numTicks - 1);
            const float a = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            const bool isMajor = (i % 2 == 0);
            const float rOut = isMajor ? tickOuterMaj : tickOuterMin;

            g.setColour (isMajor ? juce::Colour (0xffe5e0d5) : juce::Colour (0xff8a867e));
            g.drawLine (cx + std::cos (a) * tickInner, cy + std::sin (a) * tickInner,
                        cx + std::cos (a) * rOut, cy + std::sin (a) * rOut, isMajor ? 1.15f : 0.75f);

            if (isMajor)
            {
                juce::String numStr;
                if (scale == KnobScaleStyle::bipolarFive)
                {
                    const int val = i - 5;
                    numStr = (val > 0) ? ("+" + juce::String (val)) : juce::String (val);
                }
                else
                {
                    numStr = juce::String (i);
                }

                const float nx = cx + std::cos (a) * numRadius;
                const float ny = cy + std::sin (a) * numRadius;
                g.setColour (juce::Colour (0xffccc7bc));
                g.drawFittedText (numStr, juce::Rectangle<int> (static_cast<int> (nx - 10.0f), static_cast<int> (ny - 5.0f), 20, 10),
                                  juce::Justification::centred, 1);
            }
        }
    }

    // 2. SOMBRA PROJETADA EM MULTIPLAS CAMADAS (Profundidade 3D realista)
    for (int s = 3; s >= 1; --s)
    {
        const float off = static_cast<float> (s) * 1.15f;
        const float spread = static_cast<float> (s) * 0.7f;
        g.setColour (juce::Colour (0x38000000));
        g.fillEllipse (cx - baseR - spread + off * 0.7f,
                       cy - baseR - spread + off * 1.1f,
                       (baseR + spread) * 2.0f,
                       (baseR + spread) * 2.0f);
    }

    // 3. SAIA CIRCULAR PRETA COM CHANFRO ILUMINADO
    juce::ColourGradient skirtGrad (juce::Colour (0xff32363e), cx - baseR * 0.4f, cy - baseR * 0.65f,
                                    juce::Colour (0xff090a0c), cx + baseR * 0.4f, cy + baseR * 0.75f, false);
    g.setGradientFill (skirtGrad);
    g.fillEllipse (cx - baseR, cy - baseR, baseR * 2.0f, baseR * 2.0f);

    g.setColour (juce::Colour (0xff5c626d));
    g.drawEllipse (cx - baseR + 0.5f, cy - baseR + 0.5f, (baseR - 0.5f) * 2.0f, (baseR - 0.5f) * 2.0f, 0.9f);


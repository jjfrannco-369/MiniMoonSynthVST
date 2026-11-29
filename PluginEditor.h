#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include <map>
#include <array>

class MiniMoonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    enum class SwitchAccent
    {
        yellow,
        red,
        blue,
        orange
    };

    enum class KnobScaleStyle
    {
        zeroToTen,     // 0 a 10
        bipolarFive,   // -5 a +5
        frequencyHz,   // 30Hz a 14kHz
        timeMs         // 1ms a 4s
    };

    enum class RotarySelectorType
    {
        none,
        oscRange,      // LO, 32', 16', 8', 4', 2'
        oscWaveform    // Icones vetoriais das 7 formas de onda (incluindo Sine)
    };

    void setSwitchAccent (juce::ToggleButton* btn, SwitchAccent accent);
    void setKnobScale (juce::Slider* slider, KnobScaleStyle scale);
    void setRotarySelector (juce::Slider* slider, RotarySelectorType type);

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;

    juce::Font getComboBoxFont (juce::ComboBox& box) override;

private:
    static void drawWaveformIcon (juce::Graphics& g, float cx, float cy, float size, int waveIdx, bool isSelected);

    std::map<const juce::ToggleButton*, SwitchAccent> accents;
    std::map<const juce::Slider*, KnobScaleStyle> knobScales;
    std::map<const juce::Slider*, RotarySelectorType> selectorTypes;
};

// Componente de Osciloscopio em tempo real para cada oscilador
class OscScopeDisplay : public juce::Component
{
public:
    OscScopeDisplay (MiniJJMoogAudioProcessor& p, int oscIdx, const juce::String& titleText, juce::Colour traceCol);
    void paint (juce::Graphics& g) override;

private:
    MiniJJMoogAudioProcessor& processor;
    int oscillatorIndex = 0;
    juce::String title;
    juce::Colour traceColour;
};

class MiniJJMoogAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit MiniJJMoogAudioProcessorEditor (MiniJJMoogAudioProcessor&);
    ~MiniJJMoogAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void buildCachedTextures();
    void updateDrawerState();

    void setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& text,
                    MiniMoonLookAndFeel::KnobScaleStyle scale = MiniMoonLookAndFeel::KnobScaleStyle::zeroToTen);
    void setupSelectorKnob (juce::Slider& slider, juce::Label& label, const juce::String& text,
                            MiniMoonLookAndFeel::RotarySelectorType type, int numSteps);
    void setupCombo (juce::ComboBox& box, juce::Label& label, const juce::String& text, const juce::StringArray& items);
    void setupToggle (juce::ToggleButton& btn, const juce::String& text, MiniMoonLookAndFeel::SwitchAccent accent);

    MiniJJMoogAudioProcessor& audioProcessor;
    MiniMoonLookAndFeel miniMoonLookAndFeel;

    juce::Image cachedWoodTexture;
    juce::Image cachedMetalTexture;
    juce::Image cachedDivaDrawerTexture;

    bool isDrawerOpen = false;
    static constexpr int baseWidth = 1040;
    static constexpr int closedHeight = 452;
    static constexpr int openHeight = 656;

    // BARRA SUPERIOR DE PRESETS & GAVETA DIVA
    juce::TextButton prevPresetBtn { "<" };
    juce::TextButton nextPresetBtn { ">" };
    juce::ComboBox presetBox;
    juce::TextButton scopeFxDrawerBtn { "SCOPE / FX" };
    juce::Label brandTitleLabel;

    // CONTROLLERS
    juce::Slider tuneSlider, glideSlider, pbRangeSlider, modMixSlider, lfoRateSlider;
    juce::Label tuneLabel, glideLabel, pbRangeLabel, modMixLabel, lfoRateLabel;
    juce::ComboBox voiceModeBox;
    juce::Label voiceModeLabel;
    juce::ToggleButton oscModBtn, osc3CtrlBtn, legatoBtn, retriggerBtn;

    // OSCILLATOR BANK (Chaves rotativas com icones de onda e oitavas gravadas)
    juce::Slider osc1RangeKnob, osc1WaveKnob, osc2RangeKnob, osc2WaveKnob, osc3RangeKnob, osc3WaveKnob;
    juce::Label osc1RangeLabel, osc1WaveLabel, osc2RangeLabel, osc2WaveLabel, osc3RangeLabel, osc3WaveLabel;
    juce::Slider osc1FreqSlider, osc2FreqSlider, osc3FreqSlider;
    juce::Label osc1FreqLabel, osc2FreqLabel, osc3FreqLabel;

    // MIXER
    juce::Slider osc1VolSlider, osc2VolSlider, osc3VolSlider, noiseVolSlider, extVolSlider, overloadSlider;
    juce::Label osc1VolLabel, osc2VolLabel, osc3VolLabel, noiseVolLabel, extVolLabel, overloadLabel;
    juce::ComboBox noiseColorBox;
    juce::Label noiseColorLabel;

    // MODIFIERS
    juce::ToggleButton filterModBtn, kbTrk1Btn, kbTrk2Btn, kbTrk3Btn;
    juce::Label kbTrackLabel;
    juce::Slider cutoffSlider, emphasisSlider, contourSlider;
    juce::Label cutoffLabel, emphasisLabel, contourLabel;
    juce::Slider fAtkSlider, fDecSlider, fSusSlider;
    juce::Label fAtkLabel, fDecLabel, fSusLabel;
    juce::Slider lAtkSlider, lDecSlider, lSusSlider;
    juce::Label lAtkLabel, lDecLabel, lSusLabel;

    // OUTPUT
    juce::Slider masterVolSlider;
    juce::Label masterVolLabel;
    juce::ToggleButton mainOutBtn;

    // GAVETA INFERIOR: 3 OSCILOSCOPIOS + RACK MULTI-EFEITOS
    OscScopeDisplay osc1Scope, osc2Scope, osc3Scope;

    // 1. MXR Phase 90
    juce::ToggleButton phaserOnBtn, phaserScriptBtn;
    juce::Slider phaserSpeedSlider, phaserMixSlider;
    juce::Label phaserSpeedLabel, phaserMixLabel;

    // 2. Roland Juno Chorus
    juce::ComboBox chorusModeBox;
    juce::Label chorusModeLabel;

    // 3. 70s Analog Flanger
    juce::ToggleButton flangerOnBtn;
    juce::Slider flangerRateSlider, flangerDepthSlider, flangerManualSlider, flangerFbSlider, flangerMixSlider;
    juce::Label flangerRateLabel, flangerDepthLabel, flangerManualLabel, flangerFbLabel, flangerMixLabel;

    // 4. Studio / Plate / Church / Tape Reverb
    juce::ToggleButton reverbOnBtn;
    juce::ComboBox reverbTypeBox;
    juce::Label reverbTypeLabel;
    juce::Slider revPreDelaySlider, revTailSlider, revEqLowSlider, revEqHighSlider, revMixSlider;
    juce::Label revPreDelayLabel, revTailLabel, revEqLowLabel, revEqHighLabel, revMixLabel;

    // Attachments
    std::unique_ptr<SliderAttachment> tuneAtt, glideAtt, pbRangeAtt, modMixAtt, lfoRateAtt;
    std::unique_ptr<ComboAttachment> voiceModeAtt;
    std::unique_ptr<ButtonAttachment> oscModAtt, osc3CtrlAtt, legatoAtt, retriggerAtt;

    std::unique_ptr<SliderAttachment> osc1RangeAtt, osc1WaveAtt, osc2RangeAtt, osc2WaveAtt, osc3RangeAtt, osc3WaveAtt;
    std::unique_ptr<SliderAttachment> osc1FreqAtt, osc2FreqAtt, osc3FreqAtt;

    std::unique_ptr<SliderAttachment> osc1VolAtt, osc2VolAtt, osc3VolAtt, noiseVolAtt, extVolAtt, overloadAtt;
    std::unique_ptr<ComboAttachment> noiseColorAtt;

    std::unique_ptr<ButtonAttachment> filterModAtt, kbTrk1Att, kbTrk2Att, kbTrk3Att;
    std::unique_ptr<SliderAttachment> cutoffAtt, emphasisAtt, contourAtt;
    std::unique_ptr<SliderAttachment> fAtkAtt, fDecAtt, fSusAtt;
    std::unique_ptr<SliderAttachment> lAtkAtt, lDecAtt, lSusAtt;

    std::unique_ptr<SliderAttachment> masterVolAtt;
    std::unique_ptr<ButtonAttachment> mainOutAtt;

    // FX Attachments
    std::unique_ptr<ButtonAttachment> phaserOnAtt, phaserScriptAtt;
    std::unique_ptr<SliderAttachment> phaserSpeedAtt, phaserMixAtt;
    std::unique_ptr<ComboAttachment> chorusModeAtt;
    std::unique_ptr<ButtonAttachment> flangerOnAtt;
    std::unique_ptr<SliderAttachment> flangerRateAtt, flangerDepthAtt, flangerManualAtt, flangerFbAtt, flangerMixAtt;
    std::unique_ptr<ButtonAttachment> reverbOnAtt;
    std::unique_ptr<ComboAttachment> reverbTypeAtt;
    std::unique_ptr<SliderAttachment> revPreDelayAtt, revTailAtt, revEqLowAtt, revEqHighAtt, revMixAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MiniJJMoogAudioProcessorEditor)
};

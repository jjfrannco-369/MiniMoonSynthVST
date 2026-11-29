#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

MiniJJMoogAudioProcessor::MiniJJMoogAudioProcessor()
    : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    heldNotes.reserve (16);
    for (int ch = 0; ch < 2; ++ch)
    {
        chorusBuffer[static_cast<size_t> (ch)].assign (chorusBufferSize, 0.0f);
        flangerBuffer[static_cast<size_t> (ch)].assign (flangerBufferSize, 0.0f);
        preDelayBuffer[static_cast<size_t> (ch)].assign (preDelayMaxSamples, 0.0f);
    }
    initFactoryPresets();
}

juce::AudioProcessorValueTreeState::ParameterLayout MiniJJMoogAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    const juce::StringArray rangeChoices { "LO", "32'", "16'", "8'", "4'", "2'" };
    const juce::StringArray waveChoices  { "Tri", "Tri/Saw", "Saw", "Square", "Wide Pulse", "Narrow Pulse", "Sine" };
    const juce::StringArray noiseChoices { "White", "Pink" };
    const juce::StringArray polyChoices  { "Mono", "Poly 4", "Poly 8", "Poly 16" };
    const juce::StringArray junoChoices  { "Off", "Mode I", "Mode II", "Mode I+II" };
    const juce::StringArray revTypeChoices { "Plate", "Church", "Tape", "Studio" };

    // CONTROLLERS
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "tune", "Tune", juce::NormalisableRange<float> (-12.0f, 12.0f, 0.05f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "glide", "Glide", juce::NormalisableRange<float> (0.0f, 2.5f, 0.005f, 0.45f), 0.08f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "pitch_bend_range", "PB Range", juce::NormalisableRange<float> (1.0f, 24.0f, 1.0f), 12.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "mod_mix", "Mod Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.25f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "lfo_rate", "LFO Rate", juce::NormalisableRange<float> (0.2f, 15.0f, 0.05f, 0.5f), 4.5f));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        "voice_mode", "Poly Mode", polyChoices, 0));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        "osc_mod_on", "Osc Mod", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        "osc3_ctrl_on", "Osc 3 Ctrl", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        "legato_on", "Legato", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        "retrigger_on", "Retrigger", true));

    // OSCILLATOR BANK
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        "osc1_range", "Osc 1 Range", rangeChoices, 3));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "osc1_freq", "Osc 1 Freq", juce::NormalisableRange<float> (-7.0f, 7.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        "osc1_wave", "Osc 1 Wave", waveChoices, 2));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        "osc2_range", "Osc 2 Range", rangeChoices, 3));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "osc2_freq", "Osc 2 Freq", juce::NormalisableRange<float> (-7.0f, 7.0f, 0.01f), -0.08f));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        "osc2_wave", "Osc 2 Wave", waveChoices, 2));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        "osc3_range", "Osc 3 Range", rangeChoices, 2));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "osc3_freq", "Osc 3 Freq", juce::NormalisableRange<float> (-7.0f, 7.0f, 0.01f), 0.07f));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        "osc3_wave", "Osc 3 Wave", waveChoices, 3));

    // MIXER
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "osc1_vol", "Osc 1 Vol", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.80f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "osc2_vol", "Osc 2 Vol", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.55f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "osc3_vol", "Osc 3 Vol", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.35f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "noise_vol", "Noise Vol", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        "noise_color", "Noise Type", noiseChoices, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "ext_vol", "Ext Input Vol", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "overload", "Overload", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.18f));

    // MODIFIERS
    layout.add (std::make_unique<juce::AudioParameterBool> (
        "filter_mod_on", "Filter Mod", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        "kb_trk_1", "KB Track 1/3", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        "kb_trk_2", "KB Track 2/3", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        "kb_trk_3", "KB Track Full", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "cutoff", "Cutoff", juce::NormalisableRange<float> (30.0f, 14000.0f, 1.0f, 0.32f), 3200.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "emphasis", "Emphasis", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.25f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "filter_contour", "Filter Contour", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.45f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "filter_attack", "Filter Attack", juce::NormalisableRange<float> (0.001f, 2.0f, 0.001f, 0.4f), 0.015f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "filter_decay", "Filter Decay", juce::NormalisableRange<float> (0.005f, 4.0f, 0.001f, 0.4f), 0.45f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "filter_sustain", "Filter Sustain", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.35f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "loud_attack", "Loud Attack", juce::NormalisableRange<float> (0.001f, 2.0f, 0.001f, 0.4f), 0.010f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "loud_decay", "Loud Decay", juce::NormalisableRange<float> (0.005f, 4.0f, 0.001f, 0.4f), 0.35f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "loud_sustain", "Loud Sustain", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.80f));

    // OUTPUT
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "master_vol", "Volume", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.70f));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        "main_out_on", "Main Output", true));

    // RACK FX: 1. MXR PHASE 90
    layout.add (std::make_unique<juce::AudioParameterBool> ("phaser_on", "Phaser On", false));
    layout.add (std::make_unique<juce::AudioParameterBool> ("phaser_script", "Phase Script/Block", true));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "phaser_speed", "Phase Speed", juce::NormalisableRange<float> (0.08f, 8.0f, 0.01f, 0.45f), 0.65f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "phaser_mix", "Phase Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.55f));

    // RACK FX: 2. ROLAND JUNO CHORUS
    layout.add (std::make_unique<juce::AudioParameterChoice> ("chorus_mode", "Juno Chorus", junoChoices, 0));

    // RACK FX: 3. 70s ANALOG FLANGER
    layout.add (std::make_unique<juce::AudioParameterBool> ("flanger_on", "Flanger On", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "flanger_rate", "Flanger Rate", juce::NormalisableRange<float> (0.05f, 5.0f, 0.01f, 0.45f), 0.35f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "flanger_depth", "Flanger Depth", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.65f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "flanger_manual", "Flanger Manual", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.35f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "flanger_fb", "Flanger Regen", juce::NormalisableRange<float> (-0.90f, 0.90f, 0.01f), 0.60f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "flanger_mix", "Flanger Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.50f));

    // RACK FX: 4. STUDIO / PLATE / CHURCH / TAPE REVERB
    layout.add (std::make_unique<juce::AudioParameterBool> ("reverb_on", "Reverb On", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> ("reverb_type", "Reverb Type", revTypeChoices, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "reverb_predelay", "Pre-Delay", juce::NormalisableRange<float> (0.0f, 250.0f, 1.0f), 22.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "reverb_tail", "Reverb Tail", juce::NormalisableRange<float> (0.1f, 0.98f, 0.01f), 0.62f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "reverb_eq_low", "Rev Low Cut", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.25f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
void MiniJJMoogAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool MiniJJMoogAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

const juce::String MiniJJMoogAudioProcessor::getName() const { return JucePlugin_Name; }
bool MiniJJMoogAudioProcessor::acceptsMidi() const { return true; }
bool MiniJJMoogAudioProcessor::producesMidi() const { return false; }
bool MiniJJMoogAudioProcessor::isMidiEffect() const { return false; }
double MiniJJMoogAudioProcessor::getTailLengthSeconds() const { return 2.5; }
int MiniJJMoogAudioProcessor::getNumPrograms() { return static_cast<int> (factoryPresets.size()); }
int MiniJJMoogAudioProcessor::getCurrentProgram() { return currentPresetIndex; }

void MiniJJMoogAudioProcessor::setCurrentProgram (int index)
{
    applyPreset (index);
}

const juce::String MiniJJMoogAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < static_cast<int> (factoryPresets.size()))
        return factoryPresets[static_cast<size_t> (index)].name;
    return {};
}

void MiniJJMoogAudioProcessor::changeProgramName (int, const juce::String&) {}

void MiniJJMoogAudioProcessor::triggerPolyNoteOn (int noteNumber, float vel, int activeVoiceCount, bool legatoMode, bool retriggerMode)
{
    const int maxV = juce::jlimit (1, maxPolyVoices, activeVoiceCount);

    // 1. Verifica se a nota ja esta tocando ou em release
    SynthVoice* chosen = nullptr;
    for (int i = 0; i < maxV; ++i)
    {
        if (voices[static_cast<size_t> (i)].active && voices[static_cast<size_t> (i)].midiNote == noteNumber)
        {
            chosen = &voices[static_cast<size_t> (i)];
            break;
        }
    }

    // 2. Procura voz livre
    if (chosen == nullptr)
    {
        for (int i = 0; i < maxV; ++i)
        {
            if (! voices[static_cast<size_t> (i)].active || voices[static_cast<size_t> (i)].loudStage == EnvStage::idle)
            {
                chosen = &voices[static_cast<size_t> (i)];
                break;
            }
        }
    }

    // 3. Voice stealing: rouba a voz mais antiga (priorizando as que ja estao em release)
    if (chosen == nullptr)
    {
        uint64_t oldestAge = UINT64_MAX;
        for (int i = 0; i < maxV; ++i)
        {
            auto& v = voices[static_cast<size_t> (i)];
            const uint64_t priorityAge = v.noteKeyHeld ? v.ageCounter : (v.ageCounter / 2);
            if (priorityAge < oldestAge)
            {
                oldestAge = priorityAge;
                chosen = &v;
            }
        }
    }

    if (chosen == nullptr)
        chosen = &voices[0];

    const bool wasActive = chosen->active && chosen->envLevel > 0.001f;
    chosen->active = true;
    chosen->noteKeyHeld = true;
    chosen->midiNote = noteNumber;
    chosen->velocity = vel;
    chosen->targetPitch = static_cast<double> (noteNumber);
    chosen->ageCounter = ++voiceAgeTick;

    if (! wasActive || ! legatoMode)
        chosen->currentPitch = static_cast<double> (noteNumber);

    if (! wasActive || retriggerMode)
    {
        chosen->loudStage = EnvStage::attack;
        chosen->filterStage = EnvStage::attack;
        if (! wasActive)
        {
            chosen->envLevel = 0.0f;
            chosen->filterEnvLevel = 0.0f;
            chosen->phases = { 0.0, 0.0, 0.0 };
            chosen->voiceFilter.reset();
        }
    }
}

void MiniJJMoogAudioProcessor::triggerPolyNoteOff (int noteNumber)
{
    for (auto& v : voices)
    {
        if (v.active && v.midiNote == noteNumber)
        {
            v.noteKeyHeld = false;
            if (! sustainPedalDown)
            {
                v.loudStage = EnvStage::release;
                v.filterStage = EnvStage::release;
            }
        }
    }
}

void MiniJJMoogAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    // Leitura rapida dos parametros APVTS
    const float masterTune   = apvts.getRawParameterValue ("tune")->load();
    const float glideSec     = apvts.getRawParameterValue ("glide")->load();
    const float pbRange      = apvts.getRawParameterValue ("pitch_bend_range")->load();
    const float modMix       = apvts.getRawParameterValue ("mod_mix")->load();
    const float lfoRate      = apvts.getRawParameterValue ("lfo_rate")->load();
    const int voiceModeIdx   = static_cast<int> (apvts.getRawParameterValue ("voice_mode")->load());
    const int activeVoices   = voiceModeToCount (voiceModeIdx);
    const bool isPoly        = (activeVoices > 1);

    const bool oscModOn      = apvts.getRawParameterValue ("osc_mod_on")->load() > 0.5f;
    const bool osc3CtrlOn    = apvts.getRawParameterValue ("osc3_ctrl_on")->load() > 0.5f;
    const bool legatoOn      = apvts.getRawParameterValue ("legato_on")->load() > 0.5f;
    const bool retriggerOn   = apvts.getRawParameterValue ("retrigger_on")->load() > 0.5f;

    const int r1 = static_cast<int> (apvts.getRawParameterValue ("osc1_range")->load());
    const int r2 = static_cast<int> (apvts.getRawParameterValue ("osc2_range")->load());
    const int r3 = static_cast<int> (apvts.getRawParameterValue ("osc3_range")->load());
    const float f1Semi = apvts.getRawParameterValue ("osc1_freq")->load();
    const float f2Semi = apvts.getRawParameterValue ("osc2_freq")->load();
    const float f3Semi = apvts.getRawParameterValue ("osc3_freq")->load();
    const int w1 = static_cast<int> (apvts.getRawParameterValue ("osc1_wave")->load());
    const int w2 = static_cast<int> (apvts.getRawParameterValue ("osc2_wave")->load());
    const int w3 = static_cast<int> (apvts.getRawParameterValue ("osc3_wave")->load());

    const float v1 = apvts.getRawParameterValue ("osc1_vol")->load();
    const float v2 = apvts.getRawParameterValue ("osc2_vol")->load();
    const float v3 = apvts.getRawParameterValue ("osc3_vol")->load();
    const float noiseVol = apvts.getRawParameterValue ("noise_vol")->load();
    const int noiseColor = static_cast<int> (apvts.getRawParameterValue ("noise_color")->load());
    const float overload = apvts.getRawParameterValue ("overload")->load();

    const bool filterModOn   = apvts.getRawParameterValue ("filter_mod_on")->load() > 0.5f;
    const bool kb1           = apvts.getRawParameterValue ("kb_trk_1")->load() > 0.5f;
    const bool kb2           = apvts.getRawParameterValue ("kb_trk_2")->load() > 0.5f;
    const bool kb3           = apvts.getRawParameterValue ("kb_trk_3")->load() > 0.5f;
    const float baseCutoff   = apvts.getRawParameterValue ("cutoff")->load();
    const float emphasis     = apvts.getRawParameterValue ("emphasis")->load();
    const float filterContour = apvts.getRawParameterValue ("filter_contour")->load();

    const float fAtk = apvts.getRawParameterValue ("filter_attack")->load();
    const float fDec = apvts.getRawParameterValue ("filter_decay")->load();
    const float fSus = apvts.getRawParameterValue ("filter_sustain")->load();

    const float lAtk = apvts.getRawParameterValue ("loud_attack")->load();
    const float lDec = apvts.getRawParameterValue ("loud_decay")->load();
    const float lSus = apvts.getRawParameterValue ("loud_sustain")->load();

    const float masterVol = apvts.getRawParameterValue ("master_vol")->load();
    const bool mainOutOn  = apvts.getRawParameterValue ("main_out_on")->load() > 0.5f;

    // Efeitos
    const bool phaserOn      = apvts.getRawParameterValue ("phaser_on")->load() > 0.5f;
    const bool phaserScript  = apvts.getRawParameterValue ("phaser_script")->load() > 0.5f;
    const float phaserSpeed  = apvts.getRawParameterValue ("phaser_speed")->load();
    const float phaserMix    = apvts.getRawParameterValue ("phaser_mix")->load();

    const int chorusMode     = static_cast<int> (apvts.getRawParameterValue ("chorus_mode")->load());

    const bool flangerOn     = apvts.getRawParameterValue ("flanger_on")->load() > 0.5f;
    const float flangerRate  = apvts.getRawParameterValue ("flanger_rate")->load();
    const float flangerDepth = apvts.getRawParameterValue ("flanger_depth")->load();
    const float flangerManual = apvts.getRawParameterValue ("flanger_manual")->load();
    const float flangerFb    = apvts.getRawParameterValue ("flanger_fb")->load();
    const float flangerMix   = apvts.getRawParameterValue ("flanger_mix")->load();

    const bool reverbOn      = apvts.getRawParameterValue ("reverb_on")->load() > 0.5f;
    const int reverbType     = static_cast<int> (apvts.getRawParameterValue ("reverb_type")->load());
    const float revPreDelayMs = apvts.getRawParameterValue ("reverb_predelay")->load();
    const float revTail      = apvts.getRawParameterValue ("reverb_tail")->load();
    const float revEqLow     = apvts.getRawParameterValue ("reverb_eq_low")->load();
    const float revEqHigh    = apvts.getRawParameterValue ("reverb_eq_high")->load();
    const float revMix       = apvts.getRawParameterValue ("reverb_mix")->load();

    // Processa eventos MIDI do bloco
    for (const auto metadata : midiMessages)
    {

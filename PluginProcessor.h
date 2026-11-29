#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>
#include <atomic>

class MiniJJMoogAudioProcessor : public juce::AudioProcessor
{
public:
    MiniJJMoogAudioProcessor();
    ~MiniJJMoogAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Buffers circulares para os 3 osciloscopios da gaveta inferior
    static constexpr int scopeBufferSize = 512;
    std::array<std::array<float, scopeBufferSize>, 3> oscScopeBuffers {};
    std::atomic<int> scopeWritePos { 0 };

    struct FactoryPreset
    {
        juce::String name;
        std::vector<std::pair<juce::String, float>> values;
    };

    const std::vector<FactoryPreset>& getFactoryPresets() const { return factoryPresets; }
    void applyPreset (int index);

private:
    static constexpr int maxPolyVoices = 16;

    enum class EnvStage
    {
        idle,
        attack,
        decay,
        sustain,
        release
    };

    struct SynthVoice
    {
        bool active = false;
        bool noteKeyHeld = false;
        int midiNote = 60;
        float velocity = 0.0f;
        double targetPitch = 60.0;
        double currentPitch = 60.0;

        EnvStage loudStage = EnvStage::idle;
        float envLevel = 0.0f;

        EnvStage filterStage = EnvStage::idle;
        float filterEnvLevel = 0.0f;

        uint64_t ageCounter = 0;
        std::array<double, 3> phases { 0.0, 0.0, 0.0 };

        // Filtro dedicado por voz (corrige o comportamento erratico no modo Poly)
        juce::dsp::StateVariableTPTFilter<float> voiceFilter;
    };

    // Estruturas DSP para os efeitos vintage
    struct AllPassStage
    {
        float a1 = 0.0f;
        float zm1 = 0.0f;
        float process (float input)
        {
            float y = input * -a1 + zm1;
            zm1 = y * a1 + input;
            return y;
        }
        void reset() { zm1 = 0.0f; }
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static int voiceModeToCount (int modeIndex);
    static float rangeToOctaveMultiplier (int rangeIndex);
    static float semitonesToRatio (float semitones);
    static float renderWaveform (double normPhase, int waveIndex, float pulseWidth);
    static float secondsToCoeff (float seconds, double sampleRate);

    void initFactoryPresets();
    void triggerPolyNoteOn (int noteNumber, float vel, int activeVoiceCount, bool legatoMode, bool retriggerMode);
    void triggerPolyNoteOff (int noteNumber);

    double currentSampleRate = 44100.0;
    uint64_t voiceAgeTick = 0;
    std::array<SynthVoice, maxPolyVoices> voices;

    // Estado exclusivo do modo Mono (preserva exatamente o comportamento original)
    std::array<double, 3> oscPhases { 0.0, 0.0, 0.0 };
    double lfoPhase = 0.0;
    double targetMidiPitch = 60.0;
    double currentMidiPitch = 60.0;
    float pitchBendNorm = 0.0f;
    float smoothedBendNorm = 0.0f;
    float modWheelAmount = 0.0f;
    bool sustainPedalDown = false;
    std::vector<int> heldNotes;
    float noteVelocity = 0.0f;
    int currentMidiNote = 60;
    bool gateHeld = false;

    EnvStage filterEnvStage = EnvStage::idle;
    EnvStage loudEnvStage = EnvStage::idle;
    float filterEnvValue = 0.0f;
    float loudnessEnvValue = 0.0f;
    float feedbackSample = 0.0f;

    float pinkB0 = 0.0f, pinkB1 = 0.0f, pinkB2 = 0.0f, pinkB3 = 0.0f, pinkB4 = 0.0f, pinkB5 = 0.0f, pinkB6 = 0.0f;
    juce::Random rng;
    juce::dsp::StateVariableTPTFilter<float> moogFilter;

    // 1. MXR Phase 90 (4 estagios all-pass estereo)
    std::array<std::array<AllPassStage, 4>, 2> phaserStages;
    std::array<float, 2> phaserFeedbackState { 0.0f, 0.0f };
    double phaserLfoPhase = 0.0;

    // 2. Roland Juno Chorus (Linha de atraso BBD estereo)
    static constexpr int chorusBufferSize = 4096;
    std::array<std::vector<float>, 2> chorusBuffer;
    int chorusWriteIdx = 0;
    double chorusLfoPhase = 0.0;

    // 3. Flanger Anos 70 (Curta latencia + feedback positivo/negativo)
    static constexpr int flangerBufferSize = 2048;
    std::array<std::vector<float>, 2> flangerBuffer;
    int flangerWriteIdx = 0;
    double flangerLfoPhase = 0.0;

    // 4. Reverb Completo (Pre-Delay + EQ + Plate/Church/Tape)
    static constexpr int preDelayMaxSamples = 48000;
    std::array<std::vector<float>, 2> preDelayBuffer;
    int preDelayWriteIdx = 0;
    std::array<float, 2> reverbLowCutState { 0.0f, 0.0f };
    std::array<float, 2> reverbHighCutState { 0.0f, 0.0f };
    std::array<float, 2> tapeSaturationState { 0.0f, 0.0f };
    juce::dsp::Reverb masterReverb;
    juce::dsp::Reverb::Parameters reverbParams;

    std::vector<FactoryPreset> factoryPresets;
    int currentPresetIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MiniJJMoogAudioProcessor)
};

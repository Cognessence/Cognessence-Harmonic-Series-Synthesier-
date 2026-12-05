#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>

class HarmonicSeriesSynthAudioProcessor : public juce::AudioProcessor
{
public:
    HarmonicSeriesSynthAudioProcessor();
    ~HarmonicSeriesSynthAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    std::atomic<float> lastHarmonicIndex { 1.0f };
    std::atomic<float> lastFreqHz { 261.63f };

private:
    enum class EnvStage { Idle, Attack, Decay, Sustain, Release };

    struct AdsrEnvelope
    {
        EnvStage stage = EnvStage::Idle;
        float level = 0.0f;

        void noteOn() { stage = EnvStage::Attack; }
        void noteOff()
        {
            if (stage != EnvStage::Idle)
                stage = EnvStage::Release;
        }
        bool isActive() const { return stage != EnvStage::Idle; }

        float process(float attackSec, float decaySec, float sustainLevel, float releaseSec, double sr)
        {
            const float invSr = (sr > 0.0) ? static_cast<float>(1.0 / sr) : 0.0f;
            switch (stage)
            {
                case EnvStage::Idle:
                    level = 0.0f;
                    break;
                case EnvStage::Attack:
                {
                    const float step = (attackSec > 0.0005f) ? (invSr / attackSec) : 1.0f;
                    level += step;
                    if (level >= 1.0f)
                    {
                        level = 1.0f;
                        stage = EnvStage::Decay;
                    }
                    break;
                }
                case EnvStage::Decay:
                {
                    const float step = (decaySec > 0.0005f) ? ((1.0f - sustainLevel) * invSr / decaySec) : 1.0f;
                    level -= step;
                    if (level <= sustainLevel)
                    {
                        level = sustainLevel;
                        stage = EnvStage::Sustain;
                    }
                    break;
                }
                case EnvStage::Sustain:
                    level = sustainLevel;
                    break;
                case EnvStage::Release:
                {
                    const float step = (releaseSec > 0.001f) ? (level * invSr / releaseSec) : 1.0f;
                    level -= step;
                    if (level <= 0.0001f)
                    {
                        level = 0.0f;
                        stage = EnvStage::Idle;
                    }
                    break;
                }
            }
            return juce::jlimit(0.0f, 1.0f, level);
        }
    };

    struct SynthVoice
    {
        bool active = false;
        int midiNote = -1;
        uint64_t age = 0;

        float currentFreq = 261.63f;
        float targetFreq = 261.63f;
        float harmonicIndex = 1.0f;
        float stepRatio = 1.0f;

        double phase1 = 0.0;
        double phase2 = 0.0;
        double subPhase = 0.0;

        AdsrEnvelope ampEnv;
        AdsrEnvelope filtEnv;
        juce::dsp::StateVariableTPTFilter<float> filter;

        void reset()
        {
            active = false;
            midiNote = -1;
            phase1 = 0.0;
            phase2 = 0.0;
            subPhase = 0.0;
            ampEnv = AdsrEnvelope{};
            filtEnv = AdsrEnvelope{};
            filter.reset();
        }
    };

    static constexpr int numVoices = 16;
    std::array<SynthVoice, numVoices> voices;
    uint64_t voiceCounter = 0;

    double currentSampleRate = 44100.0;
    double lfo1Phase = 0.0;
    double lfo2Phase = 0.0;

    // Ratio-tracked comb resonator buffers
    std::vector<float> combBufferL;
    std::vector<float> combBufferR;
    int combWritePos = 0;
    float combSmoothDelayL = 64.0f;
    float combSmoothDelayR = 64.0f;

    float computeTargetFreq(int midiNote, int rootMidi, int belowRootMode, float& outHarmonic, float& outStepRatio) const;
    static float renderWave(double phase, int waveType, float pwm);
    static float wavefold(float x, float amount);
    void handleMidiEvent(const juce::MidiMessage& msg);
    SynthVoice* allocateVoice(int midiNote);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmonicSeriesSynthAudioProcessor)
};

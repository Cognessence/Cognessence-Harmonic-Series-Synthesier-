#include "PluginProcessor.h"
#include "PluginEditor.h"

HarmonicSeriesSynthAudioProcessor::HarmonicSeriesSynthAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout HarmonicSeriesSynthAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Tuning & Harmonic Series
    params.push_back(std::make_unique<juce::AudioParameterInt>("rootNote", "Root Key", 24, 84, 60));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("belowRootMode", "Below Root Mode",
                                                                  juce::StringArray{ "Mirror Down", "Clamp Root" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("harmonicTilt", "Harmonic Tilt",
                                                                   juce::NormalisableRange<float>(0.0f, 1.5f, 0.01f), 0.55f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("glideMs", "Glide (ms)",
                                                                   juce::NormalisableRange<float>(0.0f, 800.0f, 1.0f, 0.5f), 25.0f));

    // Oscillators
    params.push_back(std::make_unique<juce::AudioParameterChoice>("osc1Wave", "Osc 1 Wave",
                                                                  juce::StringArray{ "Saw", "Pulse", "Triangle", "Sine" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("osc2Wave", "Osc 2 Wave",
                                                                  juce::StringArray{ "Saw", "Pulse", "Triangle", "Sine" }, 2));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("oscMix", "Osc 1/2 Mix",
                                                                   juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.35f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("osc2Detune", "Osc 2 Detune (cents)",
                                                                   juce::NormalisableRange<float>(-50.0f, 50.0f, 0.1f), 7.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("pulseWidth", "Pulse Width",
                                                                   juce::NormalisableRange<float>(0.08f, 0.92f, 0.01f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("subLevel", "Sub Level",
                                                                   juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.25f));

    // Filter
    params.push_back(std::make_unique<juce::AudioParameterChoice>("filterType", "Filter Mode",
                                                                  juce::StringArray{ "Lowpass", "Bandpass", "Highpass" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("cutoffHz", "Cutoff (Hz)",
                                                                   juce::NormalisableRange<float>(30.0f, 16000.0f, 1.0f, 0.35f), 2800.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("resonance", "Resonance",
                                                                   juce::NormalisableRange<float>(0.1f, 0.95f, 0.01f), 0.25f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drive", "Filter Drive",
                                                                   juce::NormalisableRange<float>(1.0f, 6.0f, 0.05f), 1.4f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("envAmt", "Filter Env Amt",
                                                                   juce::NormalisableRange<float>(-1.0f, 1.0f, 0.01f), 0.45f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("harmKeyTrack", "Harmonic Key Track",
                                                                   juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.30f));

    // Envelopes
    params.push_back(std::make_unique<juce::AudioParameterFloat>("ampAtk", "Amp Attack (s)",
                                                                   juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f, 0.4f), 0.01f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("ampDec", "Amp Decay (s)",
                                                                   juce::NormalisableRange<float>(0.005f, 3.0f, 0.001f, 0.4f), 0.25f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("ampSus", "Amp Sustain",
                                                                   juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.75f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("ampRel", "Amp Release (s)",
                                                                   juce::NormalisableRange<float>(0.005f, 4.0f, 0.001f, 0.4f), 0.35f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>("fltAtk", "Filter Attack (s)",
                                                                   juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f, 0.4f), 0.01f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fltDec", "Filter Decay (s)",
                                                                   juce::NormalisableRange<float>(0.005f, 3.0f, 0.001f, 0.4f), 0.30f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fltSus", "Filter Sustain",
                                                                   juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.25f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fltRel", "Filter Release (s)",
                                                                   juce::NormalisableRange<float>(0.005f, 4.0f, 0.001f, 0.4f), 0.40f));

    // LFOs & Spectral FX
    params.push_back(std::make_unique<juce::AudioParameterFloat>("lfo1Rate", "LFO 1 Rate (Hz)",
                                                                   juce::NormalisableRange<float>(0.05f, 20.0f, 0.01f, 0.4f), 2.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("lfo1ToCutoff", "LFO 1 -> Cutoff",
                                                                   juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.15f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("lfo2Rate", "LFO 2 Rate (Hz)",
                                                                   juce::NormalisableRange<float>(0.05f, 20.0f, 0.01f, 0.4f), 0.6f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("lfo2ToWidth", "LFO 2 -> Spread",
                                                                   juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.25f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>("combMix", "Ratio Comb Mix",
                                                                   juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.20f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("combFeedback", "Comb Feedback",
                                                                   juce::NormalisableRange<float>(0.0f, 0.88f, 0.01f), 0.45f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("overtoneFold", "Overtone Fold",
                                                                   juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.15f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("microSpread", "Micro-Step Spread",
                                                                   juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.40f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("masterGain", "Master Gain",
                                                                   juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.75f));

    return { params.begin(), params.end() };
}

void HarmonicSeriesSynthAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    lfo1Phase = 0.0;
    lfo2Phase = 0.0;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = 1;

    for (auto& v : voices)
    {
        v.reset();
        v.filter.prepare(spec);
        v.filter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    }

    const int maxCombSamples = static_cast<int>(sampleRate * 0.05) + 8;
    combBufferL.assign(static_cast<size_t>(maxCombSamples), 0.0f);
    combBufferR.assign(static_cast<size_t>(maxCombSamples), 0.0f);
    combWritePos = 0;
    combSmoothDelayL = 64.0f;
    combSmoothDelayR = 68.0f;
}

bool HarmonicSeriesSynthAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

float HarmonicSeriesSynthAudioProcessor::computeTargetFreq(int midiNote, int rootMidi, int belowRootMode,
                                                           float& outHarmonic, float& outStepRatio) const
{
    const float rootFreq = 440.0f * std::pow(2.0f, (static_cast<float>(rootMidi) - 69.0f) / 12.0f);
    const int delta = midiNote - rootMidi;

    if (delta >= 0)
    {
        // Step 0 -> 1x (1/1), Step 1 -> 2x (2/1), Step 2 -> 3x (3/2 over prev), etc.
        const float h = static_cast<float>(delta + 1);
        outHarmonic = h;
        outStepRatio = (delta == 0) ? 1.0f : (h / (h - 1.0f));
        return juce::jlimit(20.0f, 18000.0f, rootFreq * h);
    }

    if (belowRootMode == 1) // Clamp Root
    {
        outHarmonic = 1.0f;
        outStepRatio = 1.0f;
        return juce::jlimit(20.0f, 18000.0f, rootFreq);
    }

    // Mirror Down: descending harmonic divisions below root
    const float denom = static_cast<float>(1 + (-delta));
    outHarmonic = 1.0f / denom;
    outStepRatio = denom / (denom + 1.0f);
    return juce::jlimit(20.0f, 18000.0f, rootFreq / denom);
}

float HarmonicSeriesSynthAudioProcessor::renderWave(double phase, int waveType, float pwm)
{
    const double p = phase - std::floor(phase);
    switch (waveType)
    {
        case 0: // Saw
            return static_cast<float>(2.0 * p - 1.0);
        case 1: // Pulse
            return (p < static_cast<double>(pwm)) ? 0.85f : -0.85f;
        case 2: // Triangle
            return static_cast<float>(1.0 - 4.0 * std::abs(p - 0.5));
        case 3: // Sine
        default:
            return std::sin(juce::MathConstants<float>::twoPi * static_cast<float>(p));
    }
}

float HarmonicSeriesSynthAudioProcessor::wavefold(float x, float amount)
{
    if (amount <= 0.0001f)
        return x;
    const float drive = 1.0f + amount * 4.5f;
    float y = x * drive;
    // Soft multi-fold sine-tanh hybrid
    return std::tanh(y + 0.55f * amount * std::sin(y * 3.14159265f));
}

HarmonicSeriesSynthAudioProcessor::SynthVoice* HarmonicSeriesSynthAudioProcessor::allocateVoice(int midiNote)
{
    for (auto& v : voices)
        if (!v.active)
            return &v;

    // Voice stealing: oldest voice
    SynthVoice* oldest = &voices[0];
    for (auto& v : voices)
        if (v.age < oldest->age)
            oldest = &v;
    return oldest;
}

void HarmonicSeriesSynthAudioProcessor::handleMidiEvent(const juce::MidiMessage& msg)
{
    const int rootMidi = juce::roundToInt(apvts.getRawParameterValue("rootNote")->load());
    const int belowRootMode = juce::roundToInt(apvts.getRawParameterValue("belowRootMode")->load());

    if (msg.isNoteOn())
    {
        auto* voice = allocateVoice(msg.getNoteNumber());
        float h = 1.0f;
        float ratio = 1.0f;
        const float targetHz = computeTargetFreq(msg.getNoteNumber(), rootMidi, belowRootMode, h, ratio);

        voice->active = true;
        voice->midiNote = msg.getNoteNumber();
        voice->age = ++voiceCounter;
        voice->targetFreq = targetHz;
        if (!voice->ampEnv.isActive())
            voice->currentFreq = targetHz;
        voice->harmonicIndex = h;
        voice->stepRatio = ratio;
        voice->ampEnv.noteOn();
        voice->filtEnv.noteOn();

        lastHarmonicIndex.store(h, std::memory_order_relaxed);
        lastFreqHz.store(targetHz, std::memory_order_relaxed);
    }
    else if (msg.isNoteOff())
    {
        for (auto& v : voices)
        {
            if (v.active && v.midiNote == msg.getNoteNumber())
            {
                v.ampEnv.noteOff();
                v.filtEnv.noteOff();
            }
        }
    }
    else if (msg.isAllNotesOff() || msg.isAllSoundOff())
    {
        for (auto& v : voices)
            v.reset();
    }
}

void HarmonicSeriesSynthAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    for (const auto metadata : midiMessages)
        handleMidiEvent(metadata.getMessage());

    auto* leftOut = buffer.getWritePointer(0);
    auto* rightOut = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    const int numSamples = buffer.getNumSamples();

    const float tilt = apvts.getRawParameterValue("harmonicTilt")->load();
    const float glideMs = apvts.getRawParameterValue("glideMs")->load();

    const int osc1Wave = juce::roundToInt(apvts.getRawParameterValue("osc1Wave")->load());
    const int osc2Wave = juce::roundToInt(apvts.getRawParameterValue("osc2Wave")->load());
    const float oscMix = apvts.getRawParameterValue("oscMix")->load();
    const float osc2Detune = apvts.getRawParameterValue("osc2Detune")->load();
    const float pulseWidth = apvts.getRawParameterValue("pulseWidth")->load();
    const float subLevel = apvts.getRawParameterValue("subLevel")->load();

    const int filterType = juce::roundToInt(apvts.getRawParameterValue("filterType")->load());
    const float baseCutoff = apvts.getRawParameterValue("cutoffHz")->load();
    const float resonance = apvts.getRawParameterValue("resonance")->load();
    const float drive = apvts.getRawParameterValue("drive")->load();
    const float envAmt = apvts.getRawParameterValue("envAmt")->load();
    const float harmKeyTrack = apvts.getRawParameterValue("harmKeyTrack")->load();

    const float ampAtk = apvts.getRawParameterValue("ampAtk")->load();
    const float ampDec = apvts.getRawParameterValue("ampDec")->load();
    const float ampSus = apvts.getRawParameterValue("ampSus")->load();
    const float ampRel = apvts.getRawParameterValue("ampRel")->load();

    const float fltAtk = apvts.getRawParameterValue("fltAtk")->load();
    const float fltDec = apvts.getRawParameterValue("fltDec")->load();
    const float fltSus = apvts.getRawParameterValue("fltSus")->load();
    const float fltRel = apvts.getRawParameterValue("fltRel")->load();

    const float lfo1Rate = apvts.getRawParameterValue("lfo1Rate")->load();
    const float lfo1ToCutoff = apvts.getRawParameterValue("lfo1ToCutoff")->load();
    const float lfo2Rate = apvts.getRawParameterValue("lfo2Rate")->load();
    const float lfo2ToWidth = apvts.getRawParameterValue("lfo2ToWidth")->load();

    const float combMix = apvts.getRawParameterValue("combMix")->load();
    const float combFeedback = apvts.getRawParameterValue("combFeedback")->load();
    const float overtoneFold = apvts.getRawParameterValue("overtoneFold")->load();
    const float microSpread = apvts.getRawParameterValue("microSpread")->load();
    const float masterGain = apvts.getRawParameterValue("masterGain")->load();

    const float glideCoeff = (glideMs > 0.5f)
        ? 1.0f - std::exp(-1.0f / (static_cast<float>(currentSampleRate) * (glideMs * 0.001f)))
        : 1.0f;

    juce::dsp::StateVariableTPTFilterType svfType = juce::dsp::StateVariableTPTFilterType::lowpass;
    if (filterType == 1) svfType = juce::dsp::StateVariableTPTFilterType::bandpass;
    else if (filterType == 2) svfType = juce::dsp::StateVariableTPTFilterType::highpass;

    const int combSize = static_cast<int>(combBufferL.size());

    for (int i = 0; i < numSamples; ++i)
    {
        const float lfo1 = std::sin(juce::MathConstants<float>::twoPi * static_cast<float>(lfo1Phase));
        const float lfo2 = std::sin(juce::MathConstants<float>::twoPi * static_cast<float>(lfo2Phase));
        lfo1Phase += static_cast<double>(lfo1Rate) / currentSampleRate;
        lfo2Phase += static_cast<double>(lfo2Rate) / currentSampleRate;
        if (lfo1Phase >= 1.0) lfo1Phase -= 1.0;
        if (lfo2Phase >= 1.0) lfo2Phase -= 1.0;

        float mixL = 0.0f;
        float mixR = 0.0f;
        float activeHarmonicSum = 0.0f;
        float activeStepNarrowSum = 0.0f;
        int activeCount = 0;

        for (auto& v : voices)
        {
            if (!v.active)
                continue;

            v.currentFreq += (v.targetFreq - v.currentFreq) * glideCoeff;

            const float ampVal = v.ampEnv.process(ampAtk, ampDec, ampSus, ampRel, currentSampleRate);
            const float fltVal = v.filtEnv.process(fltAtk, fltDec, fltSus, fltRel, currentSampleRate);

            if (!v.ampEnv.isActive())
            {
                v.active = false;
                continue;
            }

            // Perceptual volume balance: 1 / h^tilt
            const float safeH = juce::jmax(0.25f, v.harmonicIndex);
            const float tiltGain = std::pow(safeH, -tilt);

            const float f1 = juce::jmin(v.currentFreq, static_cast<float>(currentSampleRate * 0.45));
            const float detuneRatio = std::pow(2.0f, osc2Detune / 1200.0f);
            const float f2 = juce::jmin(v.currentFreq * detuneRatio, static_cast<float>(currentSampleRate * 0.45));
            const float fSub = juce::jmin(v.currentFreq * 0.5f, static_cast<float>(currentSampleRate * 0.45));

            const float s1 = renderWave(v.phase1, osc1Wave, pulseWidth);
            const float s2 = renderWave(v.phase2, osc2Wave, pulseWidth);
            const float sub = std::sin(juce::MathConstants<float>::twoPi * static_cast<float>(v.subPhase));

            v.phase1 += static_cast<double>(f1) / currentSampleRate;
            v.phase2 += static_cast<double>(f2) / currentSampleRate;
            v.subPhase += static_cast<double>(fSub) / currentSampleRate;
            if (v.phase1 >= 1.0) v.phase1 -= 1.0;
            if (v.phase2 >= 1.0) v.phase2 -= 1.0;
            if (v.subPhase >= 1.0) v.subPhase -= 1.0;

            float voiceSig = (1.0f - oscMix) * s1 + oscMix * s2 + subLevel * sub;
            voiceSig *= drive;

            // Harmonic index influences fold amount and filter cutoff
            const float hNorm = juce::jlimit(0.0f, 1.0f, (safeH - 1.0f) / 16.0f);
            voiceSig = wavefold(voiceSig, overtoneFold * (0.35f + 0.65f * hNorm));

            const float harmBoost = std::pow(safeH, harmKeyTrack * 0.5f);
            const float cutoff = juce::jlimit(30.0f, static_cast<float>(currentSampleRate * 0.42),
                                             baseCutoff * harmBoost
                                                 * std::pow(2.0f, fltVal * envAmt * 3.0f)
                                                 * (1.0f + lfo1 * lfo1ToCutoff * 0.5f));

            v.filter.setType(svfType);
            v.filter.setCutoffFrequency(cutoff);
            v.filter.setResonance(resonance);

            const float filtered = v.filter.processSample(0, voiceSig) * ampVal * tiltGain * 0.25f;

            // Narrower step interval (ratio close to 1.0) yields higher microtonal narrowness
            const float narrowness = juce::jlimit(0.0f, 1.0f, 1.0f / juce::jmax(1.02f, v.stepRatio));
            const float pan = juce::jlimit(-0.85f, 0.85f,
                                          std::sin(static_cast<float>(v.midiNote) * 0.7f + lfo2 * lfo2ToWidth * 2.0f)
                                              * (0.15f + 0.85f * microSpread * narrowness));

            const float panAngle = (pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi;
            mixL += filtered * std::cos(panAngle);
            mixR += filtered * std::sin(panAngle);

            activeHarmonicSum += safeH;
            activeStepNarrowSum += narrowness;
            ++activeCount;
        }

        // Ratio-tracked comb delay length derived from active harmonic narrowness
        if (combSize > 4)
        {
            const float avgHarm = (activeCount > 0) ? (activeHarmonicSum / static_cast<float>(activeCount)) : 1.0f;
            const float avgNarrow = (activeCount > 0) ? (activeStepNarrowSum / static_cast<float>(activeCount)) : 0.0f;

            const float baseDelaySamples = juce::jlimit(12.0f, static_cast<float>(combSize - 4),
                                                        static_cast<float>(currentSampleRate) / (45.0f * (1.0f + avgHarm * 0.25f)));
            const float stereoOffset = 2.0f + avgNarrow * 28.0f;

            combSmoothDelayL += (baseDelaySamples - combSmoothDelayL) * 0.01f;
            combSmoothDelayR += ((baseDelaySamples + stereoOffset) - combSmoothDelayR) * 0.01f;

            auto readDelay = [&](const std::vector<float>& buf, float delaySamples) -> float
            {
                float readPos = static_cast<float>(combWritePos) - delaySamples;
                while (readPos < 0.0f) readPos += static_cast<float>(combSize);
                const int idx0 = static_cast<int>(readPos) % combSize;
                const int idx1 = (idx0 + 1) % combSize;
                const float frac = readPos - std::floor(readPos);
                return buf[static_cast<size_t>(idx0)] * (1.0f - frac) + buf[static_cast<size_t>(idx1)] * frac;
            };

            const float combOutL = readDelay(combBufferL, combSmoothDelayL);
            const float combOutR = readDelay(combBufferR, combSmoothDelayR);

            combBufferL[static_cast<size_t>(combWritePos)] = std::tanh(mixL + combOutL * combFeedback);
            combBufferR[static_cast<size_t>(combWritePos)] = std::tanh(mixR + combOutR * combFeedback);
            combWritePos = (combWritePos + 1) % combSize;

            mixL = std::tanh(((1.0f - combMix) * mixL + combMix * combOutL) * masterGain);
            mixR = std::tanh(((1.0f - combMix) * mixR + combMix * combOutR) * masterGain);
        }
        else
        {
            mixL = std::tanh(mixL * masterGain);
            mixR = std::tanh(mixR * masterGain);
        }

        leftOut[i] = mixL;
        if (rightOut != nullptr)
            rightOut[i] = mixR;
    }
}

juce::AudioProcessorEditor* HarmonicSeriesSynthAudioProcessor::createEditor()
{
    return new HarmonicSeriesSynthAudioProcessorEditor(*this);
}

void HarmonicSeriesSynthAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void HarmonicSeriesSynthAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HarmonicSeriesSynthAudioProcessor();
}

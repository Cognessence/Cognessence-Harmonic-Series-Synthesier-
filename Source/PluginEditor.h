#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <vector>
#include <memory>

class HarmonicSeriesSynthAudioProcessorEditor : public juce::AudioProcessorEditor,
                                                private juce::Timer
{
public:
    explicit HarmonicSeriesSynthAudioProcessorEditor(HarmonicSeriesSynthAudioProcessor&);
    ~HarmonicSeriesSynthAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    HarmonicSeriesSynthAudioProcessor& audioProcessor;

    struct KnobSlot
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    std::vector<std::unique_ptr<KnobSlot>> knobs;
    juce::Label readoutLabel;

    void addParamKnob(const juce::String& paramId, const juce::String& text);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmonicSeriesSynthAudioProcessorEditor)
};

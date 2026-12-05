#include "PluginEditor.h"

HarmonicSeriesSynthAudioProcessorEditor::HarmonicSeriesSynthAudioProcessorEditor(HarmonicSeriesSynthAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(820, 480);

    readoutLabel.setText("Harmonic: 1.0x | Freq: 261.6 Hz | 16-Voice", juce::dontSendNotification);
    readoutLabel.setJustificationType(juce::Justification::centredRight);
    readoutLabel.setColour(juce::Label::textColourId, juce::Colours::lightblue);
    addAndMakeVisible(readoutLabel);

    addParamKnob("rootNote", "Root Key");
    addParamKnob("belowRootMode", "Below Root");
    addParamKnob("harmonicTilt", "Harmonic Tilt");
    addParamKnob("glideMs", "Glide ms");

    addParamKnob("osc1Wave", "Osc 1 Wave");
    addParamKnob("osc2Wave", "Osc 2 Wave");
    addParamKnob("oscMix", "Osc Mix");
    addParamKnob("osc2Detune", "Osc 2 Cents");
    addParamKnob("pulseWidth", "Pulse Width");
    addParamKnob("subLevel", "Sub Level");

    addParamKnob("cutoffHz", "Cutoff Hz");
    addParamKnob("resonance", "Resonance");
    addParamKnob("drive", "Drive");
    addParamKnob("envAmt", "Env Amt");
    addParamKnob("harmKeyTrack", "H-Key Track");

    addParamKnob("combMix", "Comb Mix");
    addParamKnob("combFeedback", "Comb FB");
    addParamKnob("overtoneFold", "Overtone Fold");
    addParamKnob("microSpread", "Micro Spread");
    addParamKnob("masterGain", "Master");

    startTimerHz(20);
}

void HarmonicSeriesSynthAudioProcessorEditor::addParamKnob(const juce::String& paramId, const juce::String& text)
{
    auto slot = std::make_unique<KnobSlot>();
    slot->slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slot->slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 18);
    addAndMakeVisible(slot->slider);

    slot->label.setText(text, juce::dontSendNotification);
    slot->label.setJustificationType(juce::Justification::centred);
    slot->label.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(slot->label);

    slot->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, paramId, slot->slider);

    knobs.push_back(std::move(slot));
}

void HarmonicSeriesSynthAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff14171d));

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(18.0f, juce::Font::bold));
    g.drawText("HARMONIC SERIES SYNTH // 16-VOICE VST3", 20, 12, 420, 28, juce::Justification::left);
}

void HarmonicSeriesSynthAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds().reduced(16);
    auto topBar = bounds.removeFromTop(34);
    readoutLabel.setBounds(topBar.removeFromRight(360));

    const int cols = 5;
    const int rows = 4;
    const int cellW = bounds.getWidth() / cols;
    const int cellH = bounds.getHeight() / rows;

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int col = static_cast<int>(i) % cols;
        const int row = static_cast<int>(i) / cols;
        auto cell = juce::Rectangle<int>(bounds.getX() + col * cellW,
                                         bounds.getY() + row * cellH,
                                         cellW,
                                         cellH).reduced(6);

        knobs[i]->label.setBounds(cell.removeFromTop(18));
        knobs[i]->slider.setBounds(cell);
    }
}

void HarmonicSeriesSynthAudioProcessorEditor::timerCallback()
{
    const float h = audioProcessor.lastHarmonicIndex.load(std::memory_order_relaxed);
    const float hz = audioProcessor.lastFreqHz.load(std::memory_order_relaxed);
    readoutLabel.setText("Harmonic: " + juce::String(h, 2) + "x | Freq: " + juce::String(hz, 1) + " Hz | 16-Voice",
                         juce::dontSendNotification);
}

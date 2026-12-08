#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class XQAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit XQAudioProcessorEditor (XQAudioProcessor&);
    ~XQAudioProcessorEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    XQAudioProcessor& proc;
    void setupKnob (juce::Slider&, const juce::String& suffix);
    juce::Slider lowGainS, lowFreqS, midGainS, midFreqS, midQS,
                 highGainS, highFreqS, outGainS, mixS;
    juce::ToggleButton msToggle { "Mid / Side" };
    using APVTS = juce::AudioProcessorValueTreeState;
    APVTS::SliderAttachment lowGainA, lowFreqA, midGainA, midFreqA, midQA,
                            highGainA, highFreqA, outGainA, mixA;
    APVTS::ButtonAttachment msA;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(XQAudioProcessorEditor)
};

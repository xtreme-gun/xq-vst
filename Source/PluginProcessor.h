#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class XQAudioProcessor : public juce::AudioProcessor
{
public:
    XQAudioProcessor();
    ~XQAudioProcessor() override = default;

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "XQ"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateFiltersIfChanged();

    struct Cache {
        float lowGain=-999, lowFreq=-999, midGain=-999, midFreq=-999, midQ=-999,
              highGain=-999, highFreq=-999;
        bool operator!=(const Cache& o) const {
            return lowGain!=o.lowGain || lowFreq!=o.lowFreq || midGain!=o.midGain ||
                   midFreq!=o.midFreq || midQ!=o.midQ || highGain!=o.highGain ||
                   highFreq!=o.highFreq;
        }
    } cache;

    juce::dsp::IIR::Coefficients<float>::Ptr lowCoeffs, midCoeffs, highCoeffs;
    juce::dsp::IIR::Filter<float> lowL, lowR, midL, midR, highL, highR;
    juce::SmoothedValue<float> mixSmoothed { 1.0f };
    juce::SmoothedValue<float> outGainSmoothed { 1.0f };
    juce::AudioBuffer<float> dryBuffer;

    std::atomic<float>* lowGainP = nullptr;
    std::atomic<float>* lowFreqP = nullptr;
    std::atomic<float>* midGainP = nullptr;
    std::atomic<float>* midFreqP = nullptr;
    std::atomic<float>* midQP    = nullptr;
    std::atomic<float>* highGainP= nullptr;
    std::atomic<float>* highFreqP= nullptr;
    std::atomic<float>* outGainP = nullptr;
    std::atomic<float>* mixP     = nullptr;
    std::atomic<float>* msP      = nullptr;
    double sr = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(XQAudioProcessor)
};

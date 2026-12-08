#include "PluginEditor.h"

XQAudioProcessorEditor::XQAudioProcessorEditor (XQAudioProcessor& p)
    : AudioProcessorEditor(&p), proc(p),
      lowGainA (proc.apvts,"lowGain", lowGainS),
      lowFreqA (proc.apvts,"lowFreq", lowFreqS),
      midGainA (proc.apvts,"midGain", midGainS),
      midFreqA (proc.apvts,"midFreq", midFreqS),
      midQA    (proc.apvts,"midQ",    midQS),
      highGainA(proc.apvts,"highGain",highGainS),
      highFreqA(proc.apvts,"highFreq",highFreqS),
      outGainA (proc.apvts,"outGain", outGainS),
      mixA     (proc.apvts,"mix",     mixS),
      msA      (proc.apvts,"ms",      msToggle)
{
    getLookAndFeel().setColour(juce::Slider::rotarySliderFillColourId,
                               juce::Colour::fromRGB(80,170,255));
    getLookAndFeel().setColour(juce::Slider::thumbColourId,
                               juce::Colour::fromRGB(230,230,230));
    getLookAndFeel().setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);

    setupKnob(lowGainS," dB");  setupKnob(lowFreqS," Hz");
    setupKnob(midGainS," dB");  setupKnob(midFreqS," Hz");
    setupKnob(midQS,"");        setupKnob(highGainS," dB");
    setupKnob(highFreqS," Hz"); setupKnob(outGainS," dB");
    setupKnob(mixS," %");

    addAndMakeVisible(msToggle);
    msToggle.setColour(juce::ToggleButton::textColourId, juce::Colours::white);

    setSize(780, 380);
    setResizable(true, true);
    setResizeLimits(600, 300, 1600, 800);
}

void XQAudioProcessorEditor::setupKnob (juce::Slider& s, const juce::String& suffix)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 18);
    s.setTextValueSuffix(suffix);
    addAndMakeVisible(s);
}

void XQAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll(juce::Colour::fromRGB(28,30,36));
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(22.f, juce::Font::bold)));
    g.drawText("XQ", getLocalBounds().removeFromTop(40).reduced(20,0),
               juce::Justification::centredLeft);
    g.setColour(juce::Colours::grey);
    g.setFont(juce::Font(juce::FontOptions(11.f)));
    g.drawText("v1.0", getLocalBounds().removeFromTop(40).reduced(20,0),
               juce::Justification::centredRight);
}

void XQAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(20);
    area.removeFromTop(40);
    const int rowH = area.getHeight() / 2;
    auto top = area.removeFromTop(rowH);
    auto bot = area;

    auto cell = [](juce::Rectangle<int> r, int i, int total) {
        const int w = r.getWidth() / total;
        return r.removeFromLeft(w).reduced(8);
    };

    auto low = cell(top,0,3), mid = cell(top,1,3), high = cell(top,2,3);

    auto lowPair = low.splitHorizontally(low.getHeight()/2);
    lowGainS.setBounds(lowPair.first); lowFreqS.setBounds(lowPair.second);

    auto midTrio = mid.splitHorizontally(mid.getHeight()/3);
    midGainS.setBounds(midTrio.removeFromTop(midTrio.getHeight()/2));
    auto midPair = midTrio.splitHorizontally(midTrio.getHeight()/2);
    midFreqS.setBounds(midPair.first); midQS.setBounds(midPair.second);

    auto highPair = high.splitHorizontally(high.getHeight()/2);
    highGainS.setBounds(highPair.first); highFreqS.setBounds(highPair.second);

    auto out = cell(bot,0,3), mix = cell(bot,1,3), msc = cell(bot,2,3);
    outGainS.setBounds(out);
    mixS.setBounds(mix);
    msToggle.setBounds(msc.withSizeKeepingCentre(msc.getWidth(), 30));
}

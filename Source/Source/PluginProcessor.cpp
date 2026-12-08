#include "PluginProcessor.h"
#include "PluginEditor.h"

XQAudioProcessor::XQAudioProcessor()
    : AudioProcessor (BusesProperties()
          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "XQState", createParameterLayout())
{
    lowGainP  = apvts.getRawParameterValue ("lowGain");
    lowFreqP  = apvts.getRawParameterValue ("lowFreq");
    midGainP  = apvts.getRawParameterValue ("midGain");
    midFreqP  = apvts.getRawParameterValue ("midFreq");
    midQP     = apvts.getRawParameterValue ("midQ");
    highGainP = apvts.getRawParameterValue ("highGain");
    highFreqP = apvts.getRawParameterValue ("highFreq");
    outGainP  = apvts.getRawParameterValue ("outGain");
    mixP      = apvts.getRawParameterValue ("mix");
    msP       = apvts.getRawParameterValue ("ms");
}

juce::AudioProcessorValueTreeState::ParameterLayout
XQAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto db = [](const juce::String& id, const juce::String& name, float def) {
        return std::make_unique<juce::AudioParameterFloat>(id, name,
            juce::NormalisableRange<float>(-24.f, 24.f, 0.1f), def,
            juce::AudioParameterFloatAttributes().withLabel("dB"));
    };
    auto hz = [](const juce::String& id, const juce::String& name,
                 float def, float lo, float hi) {
        return std::make_unique<juce::AudioParameterFloat>(id, name,
            juce::NormalisableRange<float>(lo, hi, 1.f, 0.4f), def,
            juce::AudioParameterFloatAttributes().withLabel("Hz"));
    };
    p.push_back(db("lowGain",  "Low Gain",   0.f));
    p.push_back(hz("lowFreq",  "Low Freq", 100.f,   30.f,   500.f));
    p.push_back(db("midGain",  "Mid Gain",   0.f));
    p.push_back(hz("midFreq",  "Mid Freq", 1000.f,  200.f,  8000.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        "midQ", "Mid Q", juce::NormalisableRange<float>(0.3f,10.f,0.01f,0.5f), 0.707f));
    p.push_back(db("highGain", "High Gain",  0.f));
    p.push_back(hz("highFreq", "High Freq", 8000.f, 2000.f, 16000.f));
    p.push_back(db("outGain",  "Output",     0.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        "mix", "Mix", juce::NormalisableRange<float>(0.f,100.f,0.1f), 100.f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    p.push_back(std::make_unique<juce::AudioParameterBool>("ms", "Mid/Side", false));
    return { p.begin(), p.end() };
}

void XQAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    dryBuffer.setSize (2, juce::jmax(samplesPerBlock, 1));
    lowCoeffs  = new juce::dsp::IIR::Coefficients<float>(1,0,0,1,0,0);
    midCoeffs  = new juce::dsp::IIR::Coefficients<float>(1,0,0,1,0,0);
    highCoeffs = new juce::dsp::IIR::Coefficients<float>(1,0,0,1,0,0);
    lowL.coefficients=lowCoeffs; lowR.coefficients=lowCoeffs;
    midL.coefficients=midCoeffs; midR.coefficients=midCoeffs;
    highL.coefficients=highCoeffs; highR.coefficients=highCoeffs;
    lowL.reset(); lowR.reset(); midL.reset(); midR.reset(); highL.reset(); highR.reset();
    mixSmoothed.reset(sampleRate, 0.02);
    outGainSmoothed.reset(sampleRate, 0.02);
    mixSmoothed.setCurrentAndTargetValue(mixP->load()/100.f);
    outGainSmoothed.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(outGainP->load()));
    cache = {};
    updateFiltersIfChanged();
}

bool XQAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono()
                      || in == juce::AudioChannelSet::stereo());
}

void XQAudioProcessor::updateFiltersIfChanged()
{
    Cache next;
    next.lowGain=lowGainP->load(); next.lowFreq=lowFreqP->load();
    next.midGain=midGainP->load(); next.midFreq=midFreqP->load(); next.midQ=midQP->load();
    next.highGain=highGainP->load(); next.highFreq=highFreqP->load();
    if (!(next != cache)) return;
    cache = next;
    auto lo = juce::dsp::IIR::ArrayCoefficients<float>::makeLowShelf(
                  sr, cache.lowFreq, 0.707f, juce::Decibels::decibelsToGain(cache.lowGain));
    auto mi = juce::dsp::IIR::ArrayCoefficients<float>::makePeakFilter(
                  sr, cache.midFreq, cache.midQ, juce::Decibels::decibelsToGain(cache.midGain));
    auto hi = juce::dsp::IIR::ArrayCoefficients<float>::makeHighShelf(
                  sr, cache.highFreq, 0.707f, juce::Decibels::decibelsToGain(cache.highGain));
    std::copy(lo.begin(), lo.end(), lowCoeffs->coefficients);
    std::copy(mi.begin(), mi.end(), midCoeffs->coefficients);
    std::copy(hi.begin(), hi.end(), highCoeffs->coefficients);
}

void XQAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n  = buffer.getNumSamples();
    const int nc = juce::jmin(2, buffer.getNumChannels());
    for (int ch = buffer.getNumChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, n);
    if (n == 0 || nc == 0) return;

    for (int ch = 0; ch < nc; ++ch) dryBuffer.copyFrom(ch, 0, buffer, ch, 0, n);
    updateFiltersIfChanged();
    mixSmoothed.setTargetValue(mixP->load()/100.f);
    outGainSmoothed.setTargetValue(juce::Decibels::decibelsToGain(outGainP->load()));
    const bool msOn = (msP->load() > 0.5f) && (nc == 2);

    if (msOn) {
        auto* L = buffer.getWritePointer(0); auto* R = buffer.getWritePointer(1);
        for (int i = 0; i < n; ++i) {
            const float l = L[i], r = R[i];
            L[i] = 0.5f*(l+r); R[i] = 0.5f*(l-r);
        }
    }

    for (int ch = 0; ch < nc; ++ch) {
        auto* data = buffer.getWritePointer(ch);
        auto* lo = (ch==0)?&lowL :&lowR;
        auto* mi = (ch==0)?&midL :&midR;
        auto* hi = (ch==0)?&highL:&highR;
        for (int i = 0; i < n; ++i) {
            float x = data[i];
            x = lo->processSample(x);
            x = mi->processSample(x);
            x = hi->processSample(x);
            data[i] = x;
        }
    }

    if (msOn) {
        auto* L = buffer.getWritePointer(0); auto* R = buffer.getWritePointer(1);
        for (int i = 0; i < n; ++i) {
            const float m = L[i], s = R[i];
            L[i] = m+s; R[i] = m-s;
        }
    }

    for (int i = 0; i < n; ++i) {
        const float mix = mixSmoothed.getNextValue();
        const float g   = outGainSmoothed.getNextValue();
        for (int ch = 0; ch < nc; ++ch) {
            const float wet = buffer.getSample(ch, i) * g;
            const float dry = dryBuffer.getSample(ch, i);
            buffer.setSample(ch, i, dry + mix*(wet-dry));
        }
    }
}

juce::AudioProcessorEditor* XQAudioProcessor::createEditor()
{
    return new XQAudioProcessorEditor(*this);
}

void XQAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void XQAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new XQAudioProcessor();
}

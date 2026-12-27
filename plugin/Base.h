#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

/** Parameters, in one line each. */
struct Maker
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    void number (const char* id, const char* name, float lo, float hi, float def, const char* unit = "", int places = 1, float middle = 0) { juce::NormalisableRange<float> r (lo, hi); if (middle > 0) r.setSkewForCentre (middle); layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID (id, 1), name, r, def, juce::AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction ([places] (float v, int) { return places > 0 ? juce::String (v, places) : juce::String (juce::roundToInt (v)); }))); }
    void toggle (const char* id, const char* name, bool on) { layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID (id, 1), name, on)); }
    void choice (const char* id, const char* name, juce::StringArray of, int def) { layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID (id, 1), name, of, def)); }
    void key (const char* id, const char* name, int lo, int hi, int def) { layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID (id, 1), name, lo, hi, def, juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return juce::MidiMessage::getMidiNoteName (v, true, true, 3); }))); }
    void whole (const char* id, const char* name, int lo, int hi, int def) { layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID (id, 1), name, lo, hi, def)); }
};
struct Preset { const char* name; std::vector<std::pair<const char*, double>> values; };

/** What both instruments' processors share: presets, saving, the song's tempo, and notes from the window. */
class BaseProcessor : public juce::AudioProcessor
{
public:
    BaseProcessor (const char* tag, juce::AudioProcessorValueTreeState::ParameterLayout l) : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo())), state (*this, nullptr, tag, std::move (l)) {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { const auto& s = l.getMainOutputChannelSet(); return l.inputBuses.isEmpty() && (s == juce::AudioChannelSet::mono() || s == juce::AudioChannelSet::stereo()); }
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; }
    /** The mouse can start a sound when nothing is playing, so a host must never put it to sleep. */
    double getTailLengthSeconds() const override { return std::numeric_limits<double>::infinity(); }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& b) override { if (auto x = state.copyState().createXml()) copyXmlToBinary (*x, b); }
    void setStateInformation (const void* d, int n) override { if (auto x = getXmlFromBinary (d, n); x != nullptr && x->hasTagName (state.state.getType())) { const Loading l (*this); state.replaceState (juce::ValueTree::fromXml (*x)); } }
    virtual const std::vector<Preset>& presets() const = 0;
    void usePreset (int i)
    {
        if (! juce::isPositiveAndBelow (i, (int) presets().size())) return; const Loading l (*this);
        for (auto* raw : getParameters()) if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (raw)) { if (p->getParameterID() == "output") continue; float v = p->getDefaultValue(); for (auto& [id, plain] : presets()[(size_t) i].values) if (p->getParameterID() == id) v = p->convertTo0to1 ((float) plain); if (std::abs (v - p->getValue()) > 1e-6f) { p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture(); } }
    }
    float value (const char* id) const { return state.getRawParameterValue (id)->load(); }
    juce::AudioProcessorValueTreeState state; juce::MidiKeyboardState keys;
    static juce::StringArray stepNames (bool free) { juce::StringArray s { "1/32", "1/16 triplet", "1/16", "1/8 triplet", "1/8", "1/8 dotted", "1/4", "1/4 dotted", "1/2", "1 bar" }; if (free) s.insert (0, "Free"); return s; }
protected:
    /** While a song or a preset is being read, nothing should start by itself. */
    std::atomic<bool> loading { false }, loaded { true };
    struct Loading { BaseProcessor& p; explicit Loading (BaseProcessor& q) : p (q) { p.loading = true; } ~Loading() { p.loaded = true; p.loading = false; } };
    double stepSeconds (int i) const { static const double b[] = { 0.125, 1 / 6.0, 0.25, 1 / 3.0, 0.5, 0.75, 1, 1.5, 2, 4 }; return b[juce::jlimit (0, 9, i)] * 60 / tempo; }
    void findTempo() { if (auto* h = getPlayHead()) if (const auto p = h->getPosition()) if (const auto b = p->getBpm()) if (*b > 1) tempo = *b; }
    std::atomic<double> tempo { 120 };
};

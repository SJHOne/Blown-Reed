#pragma once
#include "Base.h"
#include "Engine.h"
#include "Phrase.h"

class ReedProcessor : public BaseProcessor
{
public:
    ReedProcessor(); void prepareToPlay (double r, int) override { engine.prepare (r); bendBy = 0; droning = droneWas = wasPlaying = false; loaded = true; } void reset() override { engine.reset(); } void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override; juce::AudioProcessorEditor* createEditor() override;
    const std::vector<Preset>& presets() const override; reed::Settings settings() const;
    /** The breath: moved by the modulation wheel, a breath controller, or the window. */
    std::atomic<float> breath { 0 }, blowing { 0 }, level { 0 }; std::array<std::atomic<bool>, 128> lit {};
    juce::String describe (int store) const;
    /** The last phrase, played again with the sound as it is now; or as a WAV file, with all its echoes. Another press, or any key, stops it. */
    void playAgain(); std::atomic<bool> replaying { false }; Recorder recorder; juce::AudioBuffer<float> rendered (const Phrase&, double rate) const; bool writeWav (const juce::File&) const;
private:
    struct Replay { Phrase phrase; size_t next = 0; double at = 0; float breathWas = 0; bool started = false, droneWas = false; }; std::unique_ptr<Replay> replay; juce::SpinLock replayLock; std::atomic<bool> halt { false }; double clock = 0; float breathSeen = 0;
    reed::Engine engine; double bendBy = 0; bool droning = false, droneWas = false, wasPlaying = false;
};

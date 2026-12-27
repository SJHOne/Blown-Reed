#pragma once
#include "Base.h"
#include "Engine.h"

class ReedProcessor : public BaseProcessor
{
public:
    ReedProcessor(); void prepareToPlay (double r, int) override { engine.prepare (r); bendBy = 0; droning = droneWas = wasPlaying = false; loaded = true; } void reset() override { engine.reset(); } void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override; juce::AudioProcessorEditor* createEditor() override;
    const std::vector<Preset>& presets() const override; reed::Settings settings() const;
    /** The breath: moved by the modulation wheel, a breath controller, or the window. */
    std::atomic<float> breath { 0 }, blowing { 0 }, level { 0 }; std::array<std::atomic<bool>, 128> lit {};
private:
    reed::Engine engine; double bendBy = 0; bool droning = false, droneWas = false, wasPlaying = false;
};

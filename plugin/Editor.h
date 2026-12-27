#pragma once
#include "Processor.h"

/** The instrument lying on its side: two rows of buttons from C to C, and the mouthpiece. Buttons play; the mouthpiece blows. Our own drawing, with no maker's name. */
class Instrument : public juce::Component
{
public:
    explicit Instrument (ReedProcessor& q) : p (q) { setTitle ("Reed instrument"); }
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); } void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    juce::Rectangle<float> button (int note) const, mouth() const; static constexpr int lowest = 60, highest = 84;
private: ReedProcessor& p; int held = -1;
};
class ReedEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int width = 1096, height = 706; explicit ReedEditor (ReedProcessor&); ~ReedEditor() override { list.setLookAndFeel (nullptr); } void paint (juce::Graphics&) override; void resized() override; void timerCallback() override { instrument.repaint(); }
    ReedProcessor& p; juce::Component all; Instrument instrument; Panel panel; juce::ComboBox list;
};

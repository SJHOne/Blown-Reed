#pragma once
#include "Processor.h"
#include "Art.h"

/** The melodica on the bench, two octaves from C to C. Its buttons play, and go down when keys play them; along the mouthpiece is the breath. The pictures are in art/bench.py, with the same places. */
class Instrument : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Instrument (ReedProcessor&); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); } void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void look();
    juce::Rectangle<float> button (int note) const; juce::Rectangle<float> mouth() const { return { 34, 72, 100, 52 }; } int noteAt (juce::Point<float>) const; static constexpr int lowest = 60, highest = 84, top = 44, high = 196;
private: ReedProcessor& p; art::Backdrop pressed; int held = -1; float shown = -1, blown = -1; std::array<bool, 25> down {};
};
/** One of the eight stores: a card with a small picture of its sound. */
class Card : public juce::Component, public juce::SettableTooltipClient
{
public:
    Card (ReedProcessor&, int); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void refresh(); void choose (int);     // 1 keep, 2 clear, 3 use
private: ReedProcessor& processor; const int index;
};

/** Drag it out of the window to take the sound along as a WAV file. */
class Handle : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override { dragging = false; } std::function<juce::File()> make;
private: bool dragging = false;
};

class ReedEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int width = 1100, height = 706; explicit ReedEditor (ReedProcessor&); ~ReedEditor() override { setLookAndFeel (nullptr); } void paint (juce::Graphics&) override; void resized() override; void timerCallback() override;
    Instrument instrument; juce::OwnedArray<Card> cards; juce::TextButton again { "Play again" }, keeper { "Keep this sound" }, saver { "Save as WAV..." }; Handle handle;
    struct Control { std::unique_ptr<juce::Component> part; juce::String label; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> slider; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> button; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> box; juce::String id; }; std::vector<Control> controls;
private:
    using State = juce::AudioProcessorValueTreeState; struct Group { juce::String title; juce::Rectangle<int> area; }; std::vector<Group> groups;
    void knob (int x, int y, const char* id, const char* label, const char* tip); void lever (int x, int y, int w, const char* id, const char* label, const char* tip); void choice (int x, int y, int w, const char* id, const char* label, const char* tip); void common (juce::Component&, juce::SettableTooltipClient&, const char* id, const char* tip); void add (Control c, const char* id) { c.id = id; controls.push_back (std::move (c)); }
    ReedProcessor& p; art::Look style; art::Backdrop backdrop; juce::Component content; juce::ComboBox presets; juce::TooltipWindow tips { this, 700 }; juce::String said; int bar = -1, seen = -1; std::unique_ptr<juce::FileChooser> chooser; void save(); juce::File inDocuments() const;
};

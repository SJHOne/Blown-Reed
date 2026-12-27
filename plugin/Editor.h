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

class Tag : public juce::Button
{
public:
    explicit Tag (const juce::String& t, bool onPaper = false) : juce::Button (t), paper (onPaper) { setMouseCursor (juce::MouseCursor::PointingHandCursor); } void paintButton (juce::Graphics&, bool, bool) override;
private: const bool paper;
};

/** Words that open a page in the web browser. */
class Link : public juce::Button
{
public:
    Link (const juce::String& words, const juce::String& page) : juce::Button (words), address (page) { setTooltip (page); setMouseCursor (juce::MouseCursor::PointingHandCursor); onClick = [this] { address.launchInDefaultBrowser(); }; }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const auto f = art::face (12, false, true); const auto r = getLocalBounds().toFloat().reduced (2, 0); g.setFont (f); g.setColour (over ? art::red : juce::Colour (0xff1f5a60)); g.drawText (getButtonText(), r, juce::Justification::centredLeft, true);
        g.fillRect (r.getX(), r.getCentreY() + 8, juce::jmin (r.getWidth(), juce::GlyphArrangement::getStringWidth (f, getButtonText())), 0.8f); if (hasKeyboardFocus (true)) { g.setColour (art::red); g.drawRect (getLocalBounds(), 1); }
    }
    const juce::URL address;
};

class About : public juce::Component
{
public:
    About(); void show(); void close() { setVisible (false); } void paint (juce::Graphics&) override; void resized() override; bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent& e) override { if (! card().contains (e.position)) close(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}
    Tag done { "Close", true }; juce::OwnedArray<Link> links;
private: juce::Rectangle<float> card() const { return getLocalBounds().toFloat().withSizeKeepingCentre (660, 500); } float source (int i) const { return card().getY() + 262 + 46 * (float) i; }
};

class ReedEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int width = 1100, height = 706; static constexpr const char* reminder = "To blow, push up the modulation wheel"; explicit ReedEditor (ReedProcessor&); ~ReedEditor() override { setLookAndFeel (nullptr); } void paint (juce::Graphics&) override; void resized() override; void timerCallback() override;
    Instrument instrument; juce::OwnedArray<Card> cards; juce::TextButton again { "Play again" }, keeper { "Keep this sound" }, saver { "Save as WAV..." }; Handle handle; Tag help { "Help" }, about { "About" }; About card;
    /** The PDF: inside the plugin's own folder, or beside the program that runs alone. A program is given to test this. */
    static juce::File manualFor (const juce::File& program);
    struct Control { std::unique_ptr<juce::Component> part; juce::String label; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> slider; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> button; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> box; juce::String id; }; std::vector<Control> controls;
private:
    using State = juce::AudioProcessorValueTreeState; struct Group { juce::String title; juce::Rectangle<int> area; }; std::vector<Group> groups;
    void knob (int x, int y, const char* id, const char* label, const char* tip); void lever (int x, int y, int w, const char* id, const char* label, const char* tip); void choice (int x, int y, int w, const char* id, const char* label, const char* tip); void common (juce::Component&, juce::SettableTooltipClient&, const char* id, const char* tip); void add (Control c, const char* id) { c.id = id; controls.push_back (std::move (c)); }
    ReedProcessor& p; art::Look style; art::Backdrop backdrop; juce::Component content; juce::ComboBox presets; juce::TooltipWindow tips { this, 700 }; juce::String said; int bar = -1, seen = -1; std::unique_ptr<juce::FileChooser> chooser; void save(); void openManual(); juce::File inDocuments() const;
};

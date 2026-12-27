#include "Editor.h"
using namespace juce;
static const Colour shell (0xffb5202a), cream (0xfff1e8cf), ink (0xff24302d), red (0xffb8402f);
static bool sharp (int n) { return MidiMessage::isMidiNoteBlack (n); }

Rectangle<float> Instrument::mouth() const { return { 0, 30, 150, 76 }; }
Rectangle<float> Instrument::button (int note) const { int white = 0; for (int n = lowest; n < note; ++n) white += ! sharp (n); const float x = 190 + 58.0f * (float) white; return sharp (note) ? Rectangle<float> (x - 21, 24, 40, 33) : Rectangle<float> (x, 74, 46, 36); }
void Instrument::paint (Graphics& g)
{
    const auto body = Rectangle<float> (140, 6, (float) getWidth() - 142, 122); g.setColour (Colours::black.withAlpha (0.18f)); g.fillRoundedRectangle (body.translated (0, 5), 16); g.setColour (cream.darker (0.12f)); g.fillRoundedRectangle (body.withTrimmedTop (8).translated (0, 5), 16); g.setGradientFill (ColourGradient (shell.brighter (0.2f), 0, body.getY(), shell.darker (0.25f), 0, body.getBottom(), false)); g.fillRoundedRectangle (body, 16); g.setColour (Colours::white.withAlpha (0.35f)); g.drawLine (body.getX() + 16, body.getY() + 4, body.getRight() - 16, body.getY() + 4, 2);
    const auto m = mouth(); Path t; t.startNewSubPath (m.getX(), m.getCentreY() - 16); t.lineTo (m.getX() + 70, m.getCentreY() - 24); t.lineTo (m.getRight(), m.getY()); t.lineTo (m.getRight(), m.getBottom()); t.lineTo (m.getX() + 70, m.getCentreY() + 24); t.lineTo (m.getX(), m.getCentreY() + 16); t.closeSubPath(); g.setColour (cream); g.fillPath (t); { Graphics::ScopedSaveState s (g); g.reduceClipRegion (t); g.setColour (red.withAlpha (0.55f)); g.fillRect (m.withWidth (m.getWidth() * jlimit (0.0f, 1.0f, p.breath.load()))); } g.setColour (ink.withAlpha (0.6f)); g.strokePath (t, PathStrokeType (1.2f)); g.setColour (ink); g.setFont (FontOptions (13.0f, Font::bold)); g.drawText ("Breath " + String (roundToInt (100 * p.breath.load())) + "%", m.withTrimmedLeft (18), Justification::centred);
    for (int n = lowest; n <= highest; ++n) { const bool on = p.lit[(size_t) n]; auto r = button (n); g.setColour (Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.expanded (3), 9); if (on) r.translate (0, 2); const auto c = sharp (n) ? Colour (0xff1b1b1d) : cream; g.setGradientFill (ColourGradient (c.brighter (0.2f), 0, r.getY(), c.darker (0.15f), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 5); if (on) { g.setColour (red.withAlpha (0.35f + 0.6f * jmin (1.0f, p.blowing.load()))); g.fillRoundedRectangle (r.reduced (4), 4); } if (n % 12 == 0) { g.setColour (ink); g.setFont (FontOptions (12.0f)); g.drawText (MidiMessage::getMidiNoteName (n, true, true, 3), r, Justification::centred); } }
    if (p.breath < 0.01f && p.value ("blow") != 1) { g.setColour (Colours::white); g.setFont (FontOptions (13.0f, Font::bold)); g.drawText ("Push the modulation wheel up to blow, or drag along the mouthpiece", Rectangle<float> (400, 111, 620, 16), Justification::centredRight); }
}
void Instrument::mouseDrag (const MouseEvent& e)
{
    const auto at = e.position; if (held < 0 && mouth().contains (e.mouseDownPosition)) { p.breath = jlimit (0.0f, 1.0f, (at.x - mouth().getX()) / mouth().getWidth()); repaint(); return; }
    int n = -1; for (int k = lowest; k <= highest; ++k) if (button (k).expanded (3).contains (at)) n = k; if (n == held) return; if (held >= 0) p.keys.noteOff (1, held, 0); held = n; if (n >= 0) p.keys.noteOn (1, n, 0.8f);
}
void Instrument::mouseUp (const MouseEvent&) { if (held >= 0) p.keys.noteOff (1, held, 0); held = -1; }

ReedEditor::ReedEditor (ReedProcessor& q) : AudioProcessorEditor (q), p (q), instrument (q), panel (q.state, {
    { "Reed and breath", 0, 0, 9, { "reed", "blow", "speak", "hiss", "unsteady", "tremble", "tremblerate" } }, { "Plate", 9, 0, 5, { "plate", "platetime", "platemuch", "output" } },
    { "Filters, one after another", 0, 1, 14, { "filter1", "filter2", "filter3", "filter4", "lowcut", "spread", "peak", "opens", "follow", "top", "highcut" } },
    { "Drone", 0, 2, 14, { "drone", "dronefrom", "dronenote", "chord", "split", "hold", "droneby", "dronebreath", "swell", "dronelevel" } }, { "Ring modulator", 8, 3, 6, { "ring", "ringon", "ringhz", "ringmuch" } },
    { "Tape echo", 0, 3, 8, { "echo", "echosync", "echotime", "again", "echomuch", "drive" } } }, ink, red, Colour (0x90fffaf0))
{
    addAndMakeVisible (all); all.addAndMakeVisible (instrument); all.addAndMakeVisible (panel); all.addAndMakeVisible (list); all.setInterceptsMouseClicks (false, true); list.setTextWhenNothingSelected ("Presets"); list.setTitle ("Presets"); list.setLookAndFeel (&panel.look); int i = 0; for (auto& s : p.presets()) list.addItem (s.name, ++i); list.onChange = [this] { p.usePreset (list.getSelectedId() - 1); };
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) width / height); setResizeLimits (width * 2 / 3, height * 2 / 3, width * 2, height * 2); setSize (width, height); startTimerHz (30);
}
void ReedEditor::paint (Graphics& g) { g.fillAll (Colour (0xffd9cdb2)); g.addTransform (AffineTransform::scale ((float) getWidth() / width)); g.setColour (ink); g.setFont (FontOptions (Font::getDefaultSerifFontName(), 26.0f, Font::italic)); g.drawText ("Blown Reed", 20, 662, 300, 34, Justification::left); }
void ReedEditor::resized() { all.setTransform (AffineTransform::scale ((float) getWidth() / width)); all.setBounds (0, 0, width, height); instrument.setBounds (16, 8, width - 32, 136); panel.setBounds (18, 152, 14 * Panel::wide, 4 * (Panel::head + Panel::tall + Panel::gap)); list.setBounds (774, 666, 300, 28); }

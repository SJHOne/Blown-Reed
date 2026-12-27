#include "Editor.h"
using namespace juce;

// The instrument.
Instrument::Instrument (ReedProcessor& q) : p (q) { setTitle ("Melodica"); setTooltip ("Press a button to play it. Drag along the mouthpiece to blow, as the modulation wheel does"); }
Rectangle<float> Instrument::button (int note) const { int white = 0; for (int n = lowest; n < note; ++n) white += ! MidiMessage::isMidiNoteBlack (n); const bool sharp = MidiMessage::isMidiNoteBlack (note); return Rectangle<float> (sharp ? 35.0f : 41.0f, 36).withCentre ({ 268 + 55 * ((float) white - (sharp ? 0.5f : 0.0f)), (sharp ? 111.0f : 170.0f) - top }); }
int Instrument::noteAt (Point<float> at) const { for (int k = lowest; k <= highest; ++k) if (button (k).expanded (5).contains (at)) return k; return -1; }
void Instrument::look()
{
    const float b = p.breath, w = p.blowing; bool changed = std::abs (b - shown) > 0.002f || std::abs (w - blown) > 0.02f; for (int n = lowest; n <= highest; ++n) if (const bool on = p.lit[(size_t) n]; on != down[(size_t) (n - lowest)]) { down[(size_t) (n - lowest)] = on; changed = true; }
    if (changed) { shown = b; blown = w; repaint(); }
}
void Instrument::paint (Graphics& g)
{
    // A button that is down is cut from the other picture, and the reed below it warms with the breath.
    for (int n = lowest; n <= highest; ++n) if (down[(size_t) (n - lowest)]) { const auto r = button (n); { Graphics::ScopedSaveState s (g); g.reduceClipRegion (r.expanded (5.5f).toNearestInt()); pressed.draw (g, 1); } Path p1; p1.addRoundedRectangle (r.reduced (3), 5); g.setGradientFill (ColourGradient (Colour (0xffff8a30).withAlpha (0.7f * jmin (1.0f, jmax (0.0f, blown))), r.getCentre(), Colour (0x00ff8a30), r.getCentre().translated (24, 0), true)); g.fillPath (p1); }
    const auto m = mouth().withSizeKeepingCentre (mouth().getWidth(), 6); g.setColour (Colours::white.withAlpha (0.5f)); g.fillRoundedRectangle (m.translated (0, 0.8f).expanded (1), 4); g.setColour (Colour (0xff2a211a)); g.fillRoundedRectangle (m.expanded (1), 4); if (shown > 0.005f) { g.setColour (Colour (0xffe2542c)); g.fillRoundedRectangle (m.withWidth (jmax (5.0f, m.getWidth() * jmin (1.0f, shown))), 3); }
    const float x = m.getX() + m.getWidth() * jlimit (0.0f, 1.0f, shown); g.setColour (Colours::black.withAlpha (0.3f)); g.fillEllipse (Rectangle<float> (14, 14).withCentre ({ x + 1, m.getCentreY() + 2 })); g.setColour (art::cream); g.fillEllipse (Rectangle<float> (13, 13).withCentre ({ x, m.getCentreY() })); g.setColour (art::red); g.drawEllipse (Rectangle<float> (13, 13).withCentre ({ x, m.getCentreY() }), 1.6f);
}
void Instrument::mouseMove (const MouseEvent& e) { setMouseCursor (mouth().expanded (12, 6).contains (e.position) ? MouseCursor::LeftRightResizeCursor : noteAt (e.position) >= 0 ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor); }
void Instrument::mouseDrag (const MouseEvent& e)
{
    if (held < 0 && mouth().expanded (12, 6).contains (e.mouseDownPosition)) { p.breath = jlimit (0.0f, 1.0f, (e.position.x - mouth().getX()) / mouth().getWidth()); look(); return; }
    const int n = noteAt (e.position); if (n == held) return; if (held >= 0) p.keys.noteOff (1, held, 0); held = n; if (n >= 0) p.keys.noteOn (1, n, 0.8f);
}
void Instrument::mouseUp (const MouseEvent&) { if (held >= 0) p.keys.noteOff (1, held, 0); held = -1; }

// The cards.
Card::Card (ReedProcessor& p, int i) : processor (p), index (i) { setMouseCursor (MouseCursor::PointingHandCursor); setRepaintsOnMouseActivity (true); refresh(); }
void Card::refresh() { setTitle ("Store " + String (index + 1) + ": " + processor.describe (index)); setTooltip (processor.kept (index) ? processor.describe (index) + ". Click to bring it back; then Play again plays your last phrase with it. Right-click to replace or clear it" : "Empty. Click to keep the present sound here"); repaint(); }
void Card::choose (int what) { if (what == 1) processor.keep (index); else if (what == 2) processor.clear (index); else if (what == 3) processor.recall (index); }
void Card::mouseDown (const MouseEvent& e)
{
    if (! e.mods.isPopupMenu()) return; PopupMenu m; const bool full = processor.kept (index); m.addItem (3, "Use", full); m.addItem (1, full ? "Replace with the present sound" : "Keep the present sound here"); m.addItem (2, "Clear", full);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<Card> (this)] (int r) { if (safe != nullptr) safe->choose (r); });
}
void Card::mouseUp (const MouseEvent& e) { if (! e.mods.isPopupMenu() && getLocalBounds().contains (e.getPosition())) choose (processor.kept (index) ? 3 : 1); }
void Card::paint (Graphics& g)
{
    // Laid down by hand: never quite straight.
    const float turned[] = { -0.7f, 0.8f, -0.3f, 0.6f, -0.9f, 0.3f, 0.9f, -0.5f }; const auto r = getLocalBounds().toFloat().reduced (3, 2.5f); g.addTransform (AffineTransform::rotation (degreesToRadians (turned[index]), r.getCentreX(), r.getCentreY()));
    for (int k = 3; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.16f)); g.fillRoundedRectangle (r.translated (0.6f * (float) k, 0.8f * (float) k), 1.5f); }
    const bool full = processor.kept (index); g.setColour (isMouseOver() ? Colour (0xfffbf2d8) : Colour (0xffe6dcc2)); g.fillRect (r); g.setColour (Colour (0x507896aa)); for (int k = 0; k < 3; ++k) g.fillRect (r.getX(), r.getY() + 26 + 13 * (float) k, r.getWidth(), 0.7f);
    g.setFont (art::face (12, true)); g.setColour (full ? art::red : art::ink.withAlpha (0.5f)); g.drawText (String (index + 1), r.reduced (5, 3).removeFromTop (15), Justification::left); if (! full) return;
    // A small one, larger for the lower reeds, and a bar for each filter; a line below for the drone.
    const auto words = StringArray::fromTokens (processor.describe (index), ",", ""); g.setFont (art::face (10)); g.setColour (art::pencil); g.drawText (words[0], r.reduced (5, 3).removeFromTop (15), Justification::right);
    const float big = 1 + 0.12f * processor.stored (index, "reed"); const auto body = Rectangle<float> (42 * big, 12 * big).withCentre ({ r.getCentreX() + 4, r.getY() + 31 }); Path spout; spout.addTriangle (body.getX(), body.getY() + 1, body.getX(), body.getBottom() - 1, body.getX() - 13, body.getCentreY()); g.setColour (Colour (0xfffbf6e6)); g.fillPath (spout); g.setColour (art::pencil); g.strokePath (spout, PathStrokeType (0.8f)); g.setColour (Colour (0xffb5202a)); g.fillRoundedRectangle (body, 2); g.setColour (art::pencil); g.drawRoundedRectangle (body, 2, 0.8f); g.setColour (art::cream); for (int k = 0; k < 7; ++k) g.fillRect (body.getX() + 4 + (body.getWidth() - 8) * (float) k / 7, body.getCentreY() + 0.5f, 3.2f, 3.0f);
    int n = 0; g.setColour (art::pencil); for (auto* id : { "filter1", "filter2", "filter3", "filter4" }) if (processor.stored (index, id) > 0.5f) g.fillRect (r.getCentreX() - 14 + 8 * (float) n++, r.getY() + 43, 5.0f, 2.4f); if (processor.stored (index, "drone") > 0.5f) { g.setColour (art::red); g.fillRect (r.getCentreX() - 22, r.getY() + 48, 44.0f, 1.4f); }
    g.setFont (art::face (8.5f, false, true)); g.setColour (art::pencil); g.drawFittedText (words.size() > 1 ? words[1].trim() + (words.size() > 2 ? " +" + String (words.size() - 2) : String()) : String ("plain"), r.reduced (4, 2).removeFromBottom (13).toNearestInt(), Justification::centred, 1, 0.8f);
}

void Handle::paint (Graphics& g)
{
    // A luggage label.
    g.addTransform (AffineTransform::rotation (-0.008f, (float) getWidth() / 2, (float) getHeight() / 2)); const auto r = getLocalBounds().toFloat().reduced (2, 2.5f); Path p; p.startNewSubPath (r.getX() + 11, r.getY()); p.lineTo (r.getTopRight()); p.lineTo (r.getBottomRight()); p.lineTo (r.getX() + 11, r.getBottom()); p.lineTo (r.getX(), r.getBottom() - 8); p.lineTo (r.getX(), r.getY() + 8); p.closeSubPath();
    for (int k = 3; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.16f)); g.fillPath (p, AffineTransform::translation (0.6f * (float) k, 0.7f * (float) k)); } g.setColour (Colour (isMouseOver() ? 0xffdcb87c : 0xffceaa70)); g.fillPath (p);
    const Point<float> eye (r.getX() + 13, r.getCentreY()); g.setColour (art::red); g.fillEllipse (Rectangle<float> (10, 10).withCentre (eye)); g.setColour (Colour (0xff1e140e)); g.fillEllipse (Rectangle<float> (4, 4).withCentre (eye)); g.setColour (art::ink); g.setFont (art::face (12.5f)); g.drawText ("Drag as WAV", r, Justification::centred);
}
void Handle::mouseDrag (const MouseEvent& e)
{
    if (! isEnabled() || dragging || e.getDistanceFromDragStart() < 6 || make == nullptr) return;
    dragging = true; if (const auto f = make(); f.existsAsFile()) DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}
File ReedEditor::manualFor (const File& program)
{
    const String name ("Blown Reed Manual.pdf"); for (auto& f : { program.getSiblingFile (name), program.getParentDirectory().getSiblingFile ("Resources").getChildFile (name) }) if (f.existsAsFile()) return f;
    return {};
}
void ReedEditor::openManual()
{
    const auto f = manualFor (File::getSpecialLocation (File::currentExecutableFile));
    if (f == File() || ! f.startAsProcess()) AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "Blown Reed", "The manual could not be opened. It is \"Blown Reed Manual.pdf\", which came with the plugin.");
}
File ReedEditor::inDocuments() const { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Blown Reed").getNonexistentChildFile ("Phrase " + Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S"), ".wav"); }
void ReedEditor::save()
{
    chooser = std::make_unique<FileChooser> ("Save the last phrase", inDocuments(), "*.wav");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [this] (const FileChooser& c) { const auto f = c.getResult(); if (f != File() && ! p.writeWav (f.withFileExtension ("wav"))) AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Blown Reed", "That file could not be written."); });
}

void Tag::paintButton (Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (1); g.setColour (paper ? Colour (over ? 0xffd9c9a0 : 0xffe6dcc2) : Colours::black.withAlpha (over ? 0.2f : 0.45f)); g.fillRoundedRectangle (r, 4); g.setColour (paper ? art::red : art::gilt.withAlpha (over ? 1.0f : 0.75f)); g.drawRoundedRectangle (r, 4, hasKeyboardFocus (true) ? 2.0f : 1.0f);
    g.setFont (art::face (12)); const auto t = r.translated (0, down ? 1.0f : 0.0f); if (paper) { g.setColour (art::ink); g.drawText (getButtonText(), t, Justification::centred); } else art::gold (g, getButtonText(), t, Justification::centred);
}

struct Source { const char* title; const char* gave; const char* page; };
static const Source sources[] = {
    { "WikiDelia: Radio Scotland interview", "Her own account of the reedy sound, to John Cavanagh, in the late 1990s", "https://wikidelia.net/wiki/Radio_Scotland_interview" },
    { "WikiDelia: Blue Veils and Golden Sands", "How the piece was made, and for whom", "https://wikidelia.net/wiki/Blue_Veils_and_Golden_Sands" } };
About::About() { setTitle ("About Blown Reed"); setDescription ("In tribute to Delia Derbyshire, who took all the bass out of square waves to make a high, slow, reedy sound."); setWantsKeyboardFocus (true); setFocusContainerType (FocusContainerType::keyboardFocusContainer); for (auto& x : sources) addAndMakeVisible (links.add (new Link (x.title, x.page))); addAndMakeVisible (done); done.onClick = [this] { close(); }; }
void About::show() { setVisible (true); toFront (false); if (isShowing()) done.grabKeyboardFocus(); }
bool About::keyPressed (const KeyPress& k) { if (k == KeyPress::escapeKey) close(); return true; }
void About::resized() { const auto r = card(); for (int i = 0; i < links.size(); ++i) links[i]->setBounds (roundToInt (r.getX() + 54), roundToInt (source (i)), 552, 20); done.setBounds (r.toNearestInt().removeFromBottom (72).withSizeKeepingCentre (96, 28)); }
void About::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.62f)); auto r = card(); for (int k = 6; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.1f)); g.fillRoundedRectangle (r.translated (0, 1.5f * (float) k).expanded ((float) k), 5); }
    g.setColour (Colour (0xfff6ecd2)); g.fillRoundedRectangle (r, 3); g.setColour (art::red); g.drawRect (r.reduced (10), 1.5f); g.drawRect (r.reduced (14), 0.6f);
    const auto line = [&] (const String& t, float y, float high, Font f, Colour c, Justification j = Justification::topLeft) { g.setFont (f); g.setColour (c); g.drawFittedText (t, Rectangle<float> (r.getX() + 56, y, r.getWidth() - 112, high).toNearestInt(), j, 5, 1.0f); };
    line ("Blown Reed", r.getY() + 34, 34, art::face (24, true), art::ink); line ("Version " JucePlugin_VersionString, r.getY() + 68, 18, art::face (11), art::pencil);
    line ("In tribute to Delia Derbyshire of the BBC Radiophonic Workshop, who put square waves through every filter she could find, to take out all the bass, and was left with a high, slow, reedy sound.", r.getY() + 98, 66, art::face (14, false, true), art::ink);
    line ("It was for Blue Veils and Golden Sands: camels seen far off, crossing a desert. Hers came from valve oscillators. This one starts from a blown reed, and takes the bass away in the same spirit.", r.getY() + 172, 40, art::face (12), art::ink); line ("Where this was learned", r.getY() + 232, 20, art::face (13, true), art::red);
    for (int i = 0; i < links.size(); ++i) line (String (sources[i].gave) + ".", source (i) + 20, 18, art::face (11), art::pencil);
    line (String::fromUTF8 ("Copyright \xc2\xa9 2026 Stephen Hobley.\nFree software, with no warranty, under the GNU Affero General Public License, version 3.\nAn independent tribute, not made or endorsed by the BBC."), r.getBottom() - 101, 44, art::face (10.5f), art::pencil, Justification::centred);
}

// The controls.
void ReedEditor::common (Component& c, SettableTooltipClient& t, const char* id, const char* tip) { c.setTitle (p.state.getParameter (id)->getName (64)); t.setTooltip (tip); content.addAndMakeVisible (c); }
void ReedEditor::knob (int x, int y, const char* id, const char* text, const char* tip)
{
    Control c; auto* q = p.state.getParameter (id); auto s = std::make_unique<Slider> (Slider::RotaryHorizontalVerticalDrag, Slider::TextBoxBelow); s->setTextBoxStyle (Slider::TextBoxBelow, false, 66, 15); s->setColour (Slider::textBoxTextColourId, Colour (0xff15171a)); s->setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack); s->setBounds (x - 33, y + 34, 66, 73); common (*s, *s, id, tip); c.slider = std::make_unique<State::SliderAttachment> (p.state, id, *s);
    if (const auto unit = q->getLabel(); unit == "c/s" || unit == "ms" || unit == "dB" || unit == "s") s->setTextValueSuffix (" " + unit); s->setDoubleClickReturnValue (true, q->convertFrom0to1 (q->getDefaultValue())); c.label = text; c.part = std::move (s); add (std::move (c), id);
}
void ReedEditor::lever (int x, int y, int w, const char* id, const char* text, const char* tip) { Control c; auto b = std::make_unique<ToggleButton> (text); b->setBounds (x - 9, y - 6, w + 9, 46); common (*b, *b, id, tip); c.button = std::make_unique<State::ButtonAttachment> (p.state, id, *b); c.part = std::move (b); add (std::move (c), id); }
void ReedEditor::choice (int x, int y, int w, const char* id, const char* text, const char* tip) { Control c; auto b = std::make_unique<ComboBox>(); b->addItemList (dynamic_cast<AudioParameterChoice*> (p.state.getParameter (id))->choices, 1); b->setBounds (x, y, w, 24); common (*b, *b, id, tip); c.box = std::make_unique<State::ComboBoxAttachment> (p.state, id, *b); c.label = text; c.part = std::move (b); add (std::move (c), id); }

ReedEditor::ReedEditor (ReedProcessor& q) : AudioProcessorEditor (q), instrument (q), p (q)
{
    setLookAndFeel (&style); addAndMakeVisible (content); content.setInterceptsMouseClicks (false, true); content.addAndMakeVisible (instrument); instrument.setBounds (0, Instrument::top, width, Instrument::high);
    presets.getProperties().set ("framed", true); { int i = 0; for (auto& s : p.presets()) presets.addItem (s.name, ++i); } presets.setTextWhenNothingSelected ("Choose a sound"); presets.setTitle ("Presets"); content.addAndMakeVisible (presets); presets.setBounds (212, 9, 250, 24); presets.onChange = [this] { p.usePreset (presets.getSelectedItemIndex()); };
    struct K { int x; const char *id, *name, *help; }; const auto row = [this] (int y, std::initializer_list<K> l) { for (auto& k : l) knob (k.x, y, k.id, k.name, k.help); };

    int y = 326; groups.push_back ({ "Reed and breath", { 14, y, 560, 118 } }); choice (28, y + 32, 146, "reed", "", "Soprano is thin, alto is round, and bass buzzes, an octave below the key"); choice (28, y + 80, 146, "blow", "Blown by", "The modulation wheel or a breath controller; how hard each key is struck; or both together");
    row (y, { { 224, "speak", "Speaks", "How quickly the reed starts to sound" }, { 297, "hiss", "Breath noise", "How much of the air itself is heard" }, { 370, "unsteady", "Unsteady", "How much the pitch wanders" }, { 443, "tremble", "Tremble", "How much the breath shakes" }, { 516, "tremblerate", "Speed", "How quickly it shakes, times a second" } });
    groups.push_back ({ "Tape echo", { 582, y, 504, 118 } }); lever (596, y + 24, 62, "echo", "On", "Repeats off tape"); choice (598, y + 80, 126, "echosync", "Step", "In time with the song, or free");
    row (y, { { 782, "echotime", "Time", "When it is free: the time between repeats" }, { 868, "again", "Repeats", "How much goes round again" }, { 954, "echomuch", "Amount", "How loud the repeats are" }, { 1040, "drive", "Drive", "How far the tape is recorded too loud" } });

    y = 452; groups.push_back ({ "Filters, one after another", { 14, y, 720, 118 } }); { const char *ids[] { "filter1", "filter2", "filter3", "filter4" }, *names[] { "1", "2", "3", "4" }; for (int i = 0; i < 4; ++i) lever (28 + 66 * (i % 2), y + 24 + 44 * (i / 2), 58, ids[i], names[i], "Each filter takes away more of the bass"); }
    row (y, { { 202, "lowcut", "Bass cut", "Where the filters begin to take away" }, { 273, "spread", "Spread", "How far apart the four are set" }, { 344, "peak", "Edge", "Makes the first two sing where they cut" }, { 415, "opens", "Breath", "How much blowing harder opens the filters" }, { 486, "follow", "Follow", "How much they move with the keys" } });
    lever (546, y + 50, 82, "top", "Treble", "A filter for the other end, which takes away treble"); knob (686, y, "highcut", "Treble cut", "Where the treble filter begins to take away");
    groups.push_back ({ "Plate", { 742, y, 344, 118 } }); lever (756, y + 50, 62, "plate", "On", "A big metal plate, for reverberation"); row (y, { { 868, "platetime", "Length", "How long it lasts" }, { 944, "platemuch", "Amount", "How loud it is" }, { 1040, "output", "Output", "Loudness" } });

    y = 578; groups.push_back ({ "Drone", { 14, y, 800, 118 } }); lever (28, y + 24, 66, "drone", "On", "Starts the drone at once. After a preset is chosen it waits for the first key"); lever (28, y + 68, 72, "hold", "Hold", "The drone goes on by itself. Off, it lasts only as long as a key is down");
    choice (112, y + 32, 132, "dronefrom", "", "It can play notes of its own, or the keys below a chosen one"); choice (112, y + 80, 132, "chord", "Chord", "What it plays when it has its own notes"); choice (410, y + 56, 116, "droneby", "Blown", "By itself, swelling slowly, or by the same breath as the rest");
    row (y, { { 292, "dronenote", "Note", "The lowest of its own notes" }, { 363, "split", "Keys below", "When it plays from the keys: those below this one" }, { 576, "dronebreath", "Breath", "How hard it is blown, when by itself" }, { 647, "swell", "Swell", "How much that breath comes and goes" }, { 764, "dronelevel", "Level", "How loud it is, against the rest" } });
    groups.push_back ({ "Ring modulator", { 822, y, 264, 118 } }); lever (836, y + 24, 62, "ring", "On", "Multiplies the sound by another tone"); choice (836, y + 80, 104, "ringon", "Works on", "The drone alone, or everything"); row (y, { { 975, "ringhz", "Pitch", "The other tone" }, { 1045, "ringmuch", "Amount", "How much is changed" } });
    for (int i = 0; i < ReedProcessor::stores; ++i) { auto* c = cards.add (new Card (p, i)); content.addAndMakeVisible (c); c->setBounds (18 + 85 * i, 248, 82, 72); }
    content.addAndMakeVisible (again); again.setBounds (706, 252, 116, 28); again.setTooltip ("Plays your last phrase again, breath and all, with the sound as it is now. Press again to stop"); again.onClick = [this] { p.playAgain(); };
    content.addAndMakeVisible (keeper); keeper.setBounds (706, 288, 116, 28); keeper.setTooltip ("Puts everything you have set on the first empty card. It is saved with the song"); keeper.onClick = [this] { for (int i = 0; i < ReedProcessor::stores; ++i) if (! p.kept (i)) { p.keep (i); break; } };
    content.addAndMakeVisible (handle); handle.setBounds (834, 249, 244, 34); handle.setMouseCursor (MouseCursor::DraggingHandCursor); handle.setRepaintsOnMouseActivity (true); handle.setTooltip ("Drag from here to a track or a folder: the last phrase you played, breath and all, with the sound as it is now. A phrase ends when no key has been down for two seconds. The file is kept in Documents, Blown Reed"); handle.make = [this] { const auto f = inDocuments(); return p.writeWav (f) ? f : File(); };
    content.addAndMakeVisible (saver); saver.setBounds (836, 288, 240, 28); saver.setTooltip ("Saves the last phrase you played where you choose"); saver.onClick = [this] { save(); };
    content.addAndMakeVisible (help); help.setBounds (822, 9, 48, 25); help.setTooltip ("Opens the manual, a PDF"); help.onClick = [this] { openManual(); };
    content.addAndMakeVisible (about); about.setBounds (876, 9, 52, 25); about.setTooltip ("What this is"); about.onClick = [this] { card.show(); }; content.addChildComponent (card); card.setBounds (0, 0, width, height);
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) width / height); setResizeLimits (width * 2 / 3, height * 2 / 3, width * 2, height * 2); setSize (width, height); timerCallback(); startTimerHz (30);
}
void ReedEditor::timerCallback()
{
    if (const int n = p.changes; n != seen) { seen = n; bool space = false; for (auto* c : cards) c->refresh(); for (int i = 0; i < ReedProcessor::stores; ++i) space |= ! p.kept (i); keeper.setEnabled (space); }
    const bool any = p.recorder.any(); again.setEnabled (any); saver.setEnabled (any); handle.setEnabled (any); handle.setAlpha (any ? 1.0f : 0.55f); again.setButtonText (p.replaying ? "Stop" : "Play again");
    instrument.look(); const float dB = Decibels::gainToDecibels (p.level.load(), -50.0f); const int now = roundToInt (116 * jlimit (0.0f, 1.0f, (dB + 50) / 50)); const auto say = p.breath < 0.01f && p.value ("blow") != 1 ? String (String (reminder)) : p.value ("blow") == 1 ? String ("Blown by how hard the keys are struck") : "Breath " + String (roundToInt (100 * p.breath.load())) + "%";
    if (now != bar || say != said) { bar = now; said = say; repaint (0, 0, getWidth(), getHeight() * Instrument::top / height); }
}
void ReedEditor::paint (Graphics& g)
{
    g.addTransform (AffineTransform::scale ((float) getWidth() / width)); g.setImageResamplingQuality (Graphics::mediumResamplingQuality); backdrop.draw (g, 0);
    g.setFont (art::face (18.5f, true)); art::gold (g, "Blown Reed", { 30, 6, 170, 30 }, Justification::centredLeft); g.setFont (art::face (12, false, true)); art::gold (g, said, { 482, 7, 332, 28 }, Justification::centredLeft); g.setColour (bar > 108 ? Colour (0xffe04a30) : Colour (0xffe2a03c)); if (bar > 0) g.fillRoundedRectangle (942.0f, 19.0f, (float) bar, 5.0f, 2);
    g.setFont (art::face (12.5f, true)); for (auto& x : groups) art::engraved (g, x.title, x.area.toFloat().withTrimmedLeft (22).withTrimmedTop (4).withHeight (18), Justification::centredLeft);
    g.setFont (art::face (11)); for (auto& c : controls) if (c.label.isNotEmpty()) { const auto r = c.part->getBounds().toFloat(); art::engraved (g, c.label, { r.getX() - (c.slider ? 6.0f : -2.0f), r.getY() - (c.slider ? 14.0f : 17.0f), r.getWidth() + 12, 15 }, c.slider ? Justification::centred : Justification::centredLeft); }
}
void ReedEditor::resized() { content.setBounds (0, 0, width, height); content.setTransform (AffineTransform::scale ((float) getWidth() / width)); }

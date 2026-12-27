// The plugin's own code. Usage: plugin_tests [picture file.png]
#include "../plugin/Editor.h"
#include <cstdio>
using namespace juce;
AudioProcessor* JUCE_CALLTYPE createPluginFilter();
static int failures = 0; static void check (bool ok, const String& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); failures += ! ok; }
struct Rig
{
    std::unique_ptr<AudioProcessor> base { createPluginFilter() }; ReedProcessor& p = static_cast<ReedProcessor&> (*base); int block; explicit Rig (int n = 256) : block (n) { p.setRateAndBufferSizeDetails (48000, n); p.prepareToPlay (48000, n); }
    std::vector<float> run (double s, MidiBuffer m = {}) { std::vector<float> y; AudioBuffer<float> a (2, block); const int total = (int) (s * 48000); for (int at = 0; at < total; at += block) { a.clear(); MidiBuffer now; now.addEvents (m, at, block, -at); p.processBlock (a, now); y.insert (y.end(), a.getReadPointer (0), a.getReadPointer (0) + block); } y.resize ((size_t) total); return y; }
    static MidiBuffer keys (std::initializer_list<int> n, int wheel) { MidiBuffer m; if (wheel >= 0) m.addEvent (MidiMessage::controllerEvent (1, 1, wheel), 0); for (int k : n) m.addEvent (MidiMessage::noteOn (1, k, 0.8f), 100); return m; }
    void set (const char* id, float v) { auto* q = p.state.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
};
static float peak (const std::vector<float>& y, size_t from = 0) { float m = 0; for (size_t i = from; i < y.size(); ++i) m = jmax (m, std::abs (y[i])); return m; }
int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    if (argc > 2) { Rig r; r.p.usePreset (3); r.run (1.5, Rig::keys ({ 60, 65, 76 }, 90)); std::unique_ptr<AudioProcessorEditor> e (r.p.createEditor()); File f (File::getCurrentWorkingDirectory().getChildFile (String::fromUTF8 (argv[2]))); f.deleteFile(); FileOutputStream out (f); PNGImageFormat().writeImageToStream (e->createComponentSnapshot (e->getLocalBounds()), out); return 0; }
    { Rig r; check (peak (r.run (1, Rig::keys ({ 69 }, 0))) < 1e-5f, "with the wheel down a key is silent"); MidiBuffer w; w.addEvent (MidiMessage::controllerEvent (1, 1, 100), 0); check (peak (r.run (1, w)) > 0.05f, "and the wheel blows it"); w.clear(); w.addEvent (MidiMessage::controllerEvent (1, 1, 0), 0); r.run (1, w); check (peak (r.run (0.3)) < 1e-3f, "and stops it"); }
    { Rig r; r.set ("blow", 1); check (peak (r.run (1, Rig::keys ({ 69 }, -1))) > 0.05f, "key velocity can blow instead"); }
    { float least = 1, most = 0; for (int k = 0; k < (int) Rig().p.presets().size(); ++k) { Rig r; r.p.usePreset (k); const float v = peak (r.run (3, Rig::keys ({ 57, 72 }, 100))); std::printf ("      %-32s peak %.2f\n", r.p.presets()[(size_t) k].name, v); for (auto& [id, x] : r.p.presets()[(size_t) k].values) if (r.p.state.getParameter (id) == nullptr) check (false, String ("preset names a missing control: ") + id); least = jmin (least, v); most = jmax (most, v); } check (least > 0.06f && most <= 1, "every preset sounds, none too loud"); }
    {   // The drone, through the plugin, as someone would use it.
        const auto rms = [] (const std::vector<float>& y) { double t = 0; for (float v : y) t += v * v; return (float) Decibels::gainToDecibels (std::sqrt (t / (double) y.size())); };
        Rig r; r.run (0.2); r.set ("drone", 1); r.run (1); const float alone = rms (r.run (1)); r.set ("drone", 0); r.run (1); const float gone = rms (r.run (0.3)); check (alone > -32 && gone < -80, "switching the drone on sounds at once, with no key and no wheel, dB " + String (alone, 1) + ", and switching it off ends it, " + String (gone, 1));
        Rig k; k.run (1, Rig::keys ({ 72 }, 100)); const float key = rms (k.run (1)); check (std::abs (alone - key) < 12, "and is within 12 dB of a played key, " + String (key, 1));
        Rig q; q.p.usePreset (3); const float before = rms (q.run (1)); q.run (1, Rig::keys ({ 76 }, 0)); const float after = rms (q.run (1)); check (before < -80 && after > -45, "a preset's drone waits for the first key: " + String (before, 1) + " then " + String (after, 1));
        MemoryBlock m; q.p.getStateInformation (m); Rig l; l.run (0.1); l.p.setStateInformation (m.getData(), (int) m.getSize()); check (rms (l.run (1)) < -80, "and opening a song does not start it");
        Rig h; h.set ("hold", 0); h.set ("drone", 1); h.run (0.5); MidiBuffer on = Rig::keys ({ 72 }, 0), off; off.addEvent (MidiMessage::noteOff (1, 72), 0); h.run (1, on); const float held = rms (h.run (0.5)); h.run (1, off); check (held > -40 && rms (h.run (0.3)) < -80, "without Hold it lasts as long as a key");
        Rig a; a.run (0.2); a.set ("drone", 1); a.run (1); MidiBuffer stop; stop.addEvent (MidiMessage::allNotesOff (1), 0); a.run (1, stop); check (rms (a.run (0.3)) < -80, "all notes off ends it");
        Rig b; b.set ("dronefrom", 1); b.set ("drone", 1); b.run (1, Rig::keys ({ 48 }, 0)); const float below = rms (b.run (1)); check (below > -36, "or keys below the split play it, " + String (below, 1));
    }
    {   // The reeds must differ to the ear: compare the shares of the harmonics, plain and with every filter in.
        for (int preset : { 0, 2 })
        {
            std::array<std::vector<double>, 3> share; std::array<float, 3> loud {}; for (int k = 0; k < 3; ++k) { Rig r; r.p.usePreset (preset); r.set ("hiss", 0); r.set ("tremble", 0); r.set ("plate", 0); r.set ("reed", (float) k); r.run (1, Rig::keys ({ 69 }, 90)); const auto y = r.run (1); loud[(size_t) k] = peak (y); double all = 0; for (int h = 1; h <= 32; ++h) { double top = 0; for (int c = -14; c <= 8; c += 2) { double a = 0, b = 0; const double f = 220 * h * std::pow (2.0, c / 1200.0); for (int i = 0; i < 48000; ++i) { a += y[(size_t) i] * std::cos (6.283185307179586 * f * i / 48000); b += y[(size_t) i] * std::sin (6.283185307179586 * f * i / 48000); } top = jmax (top, std::hypot (a, b)); } share[(size_t) k].push_back (top); all += top * top; } for (auto& v : share[(size_t) k]) v /= std::sqrt (all); }
            for (auto [i, j] : { std::pair { 0, 1 }, std::pair { 1, 2 }, std::pair { 0, 2 } }) { double same = 0; for (size_t h = 0; h < 32; ++h) same += share[(size_t) i][h] * share[(size_t) j][h]; check (same < 0.9, String (preset == 0 ? "plain" : "filtered") + ", reeds " + String (i + 1) + " and " + String (j + 1) + " are alike by " + String (same, 2)); }
            check (jmax (loud[0], loud[1], loud[2]) < 3 * jmin (loud[0], loud[1], loud[2]), "and about as loud: " + String (loud[0], 2) + ", " + String (loud[1], 2) + ", " + String (loud[2], 2));
        }
        Rig r; r.set ("hiss", 0); r.run (1, Rig::keys ({ 69 }, 90)); const auto a = r.run (0.5); r.set ("reed", 1); const auto b = r.run (0.5); auto jump = [] (const std::vector<float>& y) { float m = 0; for (size_t i = 2; i < y.size(); ++i) m = jmax (m, std::abs (y[i] - 2 * y[i - 1] + y[i - 2])); return m; }; check (jump (b) < 2 * jump (a), "changing the reed under a held note takes effect without a click");
    }
    { Rig a (512), b (37); for (auto* r : { &a, &b }) r->p.usePreset (3); const auto x = a.run (2, Rig::keys ({ 55, 76 }, 90)), y = b.run (2, Rig::keys ({ 55, 76 }, 90)); float d = 0; for (size_t i = 0; i < x.size(); ++i) d = jmax (d, std::abs (x[i] - y[i])); check (d < 1e-4f, "block size makes no difference: " + String (d, 7)); }
    { Rig a; a.p.usePreset (3); a.set ("lowcut", 1234); MemoryBlock m; a.p.getStateInformation (m); Rig b; b.p.setStateInformation (m.getData(), (int) m.getSize()); check (std::abs (b.p.value ("lowcut") - 1234) < 2 && b.p.value ("drone") > 0.5f, "a song keeps the settings"); b.p.setStateInformation ("nonsense", 8); check (b.p.value ("drone") > 0.5f, "damaged data changes nothing"); }
    { Rig r; std::unique_ptr<AudioProcessorEditor> e (r.p.createEditor()); auto& w = dynamic_cast<ReedEditor&> (*e); auto at = [&] (Point<float> q) { return MouseEvent (Desktop::getInstance().getMainMouseSource(), q, ModifierKeys (ModifierKeys::leftButtonModifier), MouseInputSource::defaultPressure, 0, 0, 0, 0, &w.instrument, &w.instrument, Time(), q, Time(), 1, false); };
      const auto m = w.instrument.mouth(); w.instrument.mouseDown (at ({ m.getX() + 0.8f * m.getWidth(), m.getCentreY() })); w.instrument.mouseUp (at (m.getCentre())); check (std::abs (r.p.breath - 0.8f) < 0.02f, "the mouthpiece blows"); const auto b = w.instrument.button (69).getCentre(); w.instrument.mouseDown (at (b)); const auto y = r.run (1); check (peak (y) > 0.05f && r.p.lit[69], "a button plays its note, and lights"); w.instrument.mouseUp (at (b)); r.run (1); check (! r.p.lit[69] && peak (r.run (0.2)) < 1e-3f, "and lets it go"); }
    std::printf ("\n%d failure(s)\n", failures); return failures != 0;
}

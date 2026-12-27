#include "Processor.h"
#include "Editor.h"
using namespace juce;

static AudioProcessorValueTreeState::ParameterLayout make()
{
    Maker m; m.choice ("reed", "Reed", { "Soprano", "Alto", "Bass (octave down)" }, 0); m.choice ("blow", "Blown By", { "Modulation wheel", "Key velocity", "Both" }, 0); m.number ("speak", "Speaks", 0, 10, 5); m.number ("hiss", "Breath Noise", 0, 10, 5); m.number ("unsteady", "Unsteady", 0, 10, 5); m.number ("tremble", "Tremble", 0, 10, 3); m.number ("tremblerate", "Tremble Speed", 1, 12, 5.2f, "a s");
    for (int i = 1; i <= 4; ++i) m.toggle (("filter" + String (i)).toRawUTF8(), ("Filter " + String (i)).toRawUTF8(), false); m.number ("lowcut", "Bass Cut", 100, 8000, 2400, "c/s", 0, 1200); m.number ("spread", "Spread", 0, 10, 3); m.number ("peak", "Edge", 0, 10, 0); m.number ("opens", "Breath Opens", 0, 10, 0); m.number ("follow", "Follow Keys", 0, 10, 0); m.toggle ("top", "Treble Filter", false); m.number ("highcut", "Treble Cut", 1000, 16000, 7500, "c/s", 0, 5000);
    m.toggle ("drone", "Drone", false); m.choice ("dronefrom", "Drone Plays", { "Its own notes", "Keys below" }, 0); m.key ("dronenote", "Drone Note", 24, 72, 48); m.choice ("chord", "Drone Chord", { "One note", "Fifth", "Octave", "Fifth and octave", "Minor" }, 1); m.key ("split", "Keys Below", 36, 84, 60); m.toggle ("hold", "Hold", true); m.choice ("droneby", "Drone Blown", { "By itself", "With the rest" }, 0); m.number ("dronebreath", "Drone Breath", 0, 10, 8); m.number ("swell", "Swell", 0, 10, 3); m.number ("dronelevel", "Drone Level", 0, 10, 6);
    m.toggle ("ring", "Ring Mod", false); m.choice ("ringon", "Ring Works On", { "The drone", "Everything" }, 0); m.number ("ringhz", "Ring Pitch", 1, 2000, 55, "c/s", 0, 120); m.number ("ringmuch", "Ring Amount", 0, 10, 6);
    m.toggle ("echo", "Tape Echo", false); m.choice ("echosync", "Echo Step", BaseProcessor::stepNames (true), 0); m.number ("echotime", "Echo Time", 20, 2000, 375, "ms", 0, 400); m.number ("again", "Repeats", 0, 10, 6); m.number ("echomuch", "Echo Amount", 0, 10, 6); m.number ("drive", "Tape Drive", 0, 10, 0);
    m.toggle ("plate", "Plate", false); m.number ("platetime", "Plate Length", 0.5f, 12, 4, "s", 1, 4); m.number ("platemuch", "Plate Amount", 0, 10, 5); m.number ("output", "Output", -24, 12, 0, "dB"); return std::move (m.layout);
}
ReedProcessor::ReedProcessor() : BaseProcessor ("BlownReed", make()) {}
const std::vector<Preset>& ReedProcessor::presets() const
{
    #define FILTERED { "filter1", 1 }, { "filter2", 1 }, { "filter3", 1 }, { "filter4", 1 }, { "top", 1 }
    static const std::vector<Preset> all { { "Plain reed", {} }, { "Alto, chords", { { "reed", 1 }, { "plate", 1 }, { "platemuch", 1.5 }, { "platetime", 1.5 } } },
        { "Bass filtered away", { FILTERED, { "plate", 1 }, { "platemuch", 7 }, { "platetime", 4.5 } } }, { "All together", { FILTERED, { "lowcut", 1900 }, { "drone", 1 }, { "dronenote", 53 }, { "dronebreath", 7 }, { "swell", 5 }, { "dronelevel", 4.6 }, { "ring", 1 }, { "echo", 1 }, { "echotime", 520 }, { "again", 5.5 }, { "echomuch", 5 }, { "plate", 1 }, { "platemuch", 5.5 }, { "platetime", 5 } } },
        { "The breath opens the filters", { FILTERED, { "lowcut", 3200 }, { "opens", 8 }, { "plate", 1 } } }, { "Thin line, dry", { FILTERED, { "lowcut", 1500 }, { "follow", 7 } } }, { "One filter, singing edge", { { "filter1", 1 }, { "filter2", 1 }, { "lowcut", 1100 }, { "peak", 7 }, { "echo", 1 }, { "echomuch", 3.5 } } },
        { "Far off, over sand", { FILTERED, { "lowcut", 2800 }, { "highcut", 5000 }, { "unsteady", 9 }, { "tremble", 5 }, { "tremblerate", 4.2 }, { "plate", 1 }, { "platemuch", 10 }, { "platetime", 8 } } }, { "Tape echo", { { "echo", 1 }, { "again", 6.6 }, { "echomuch", 7 }, { "drive", 2 } } }, { "Drone and plain reed", { { "drone", 1 }, { "reed", 1 }, { "swell", 8 }, { "plate", 1 }, { "platemuch", 4 } } } };
    #undef FILTERED
    return all;
}
reed::Settings ReedProcessor::settings() const
{
    reed::Settings s; const auto on = [&] (const char* id) { return value (id) > 0.5f; }; const auto ten = [&] (const char* id) { return value (id) / 10.0; }; s.breath = breath; s.blow = (int) value ("blow"); s.kind = (int) value ("reed"); s.speak = std::pow (2.0, (5 - value ("speak")) / 1.8); s.hiss = 2 * std::pow (ten ("hiss"), 2.0); s.unsteady = ten ("unsteady"); s.tremble = 0.4 * ten ("tremble"); s.trembleRate = value ("tremblerate"); s.bend = std::pow (2.0, bendBy / 12);
    s.filter.on = { on ("filter1"), on ("filter2"), on ("filter3"), on ("filter4") }; s.filter.low = value ("lowcut"); s.filter.spread = 0.4 * ten ("spread"); s.filter.peak = ten ("peak"); s.filter.opens = ten ("opens"); s.filter.follow = ten ("follow"); s.filter.top = on ("top"); s.filter.high = value ("highcut");
    s.drone.on = on ("drone"); s.drone.hold = s.drone.on && on ("hold"); s.drone.alone = value ("droneby") < 0.5f; s.drone.split = (int) value ("split"); s.drone.breath = ten ("dronebreath"); s.drone.swell = ten ("swell"); s.drone.level = 3.2 * std::pow (ten ("dronelevel"), 1.5); s.drone.fixed = value ("dronefrom") < 0.5f; s.drone.note = (int) value ("dronenote"); s.drone.chord = (int) value ("chord"); s.ring.on = on ("ring"); s.ring.all = value ("ringon") > 0.5f; s.ring.hz = value ("ringhz"); s.ring.much = ten ("ringmuch"); s.ring.wander = s.ring.hz > 20 ? 0.8 : 0;
    s.drive = 0.6 * ten ("drive"); s.echo = on ("echo") ? ten ("echomuch") : 0; const int step = (int) value ("echosync"); s.echoTime = step == 0 ? value ("echotime") / 1000 : stepSeconds (step - 1); s.again = ten ("again"); s.plate = on ("plate") ? ten ("platemuch") : 0; s.plateTime = value ("platetime"); s.output = Decibels::decibelsToGain (value ("output")); return s;
}
void ReedProcessor::processBlock (AudioBuffer<float>& b, MidiBuffer& midi)
{
    ScopedNoDenormals none; const int total = b.getNumSamples(); if (total == 0) return; findTempo(); keys.processNextMidiBuffer (midi, 0, total, true); auto s = settings(); auto* l = b.getWritePointer (0); auto* r = b.getNumChannels() > 1 ? b.getWritePointer (1) : nullptr; auto next = midi.begin();
    // The drone of its own notes: starts when it is switched on or a key is played; ends with its switch, or when the song stops. Without Hold it lasts as long as a key does.
    const bool wants = s.drone.on && s.drone.fixed; bool stopped = false; if (auto* h = getPlayHead()) if (const auto at = h->getPosition()) { stopped = wasPlaying && ! at->getIsPlaying(); wasPlaying = at->getIsPlaying(); }
    const bool reading = loading || loaded.exchange (false); if (! wants || stopped) droning = false; else if (! reading && ! droneWas) droning = true; droneWas = wants;
    const auto drone = [&] { if (wants && ! s.drone.hold) droning = engine.keysDown(); engine.drone (droning, s); }; drone();
    for (int i = 0; i < total; ++i)
    {
        for (; next != midi.end() && (*next).samplePosition <= i; ++next)
        {
            const auto m = (*next).getMessage(); if (m.isNoteOn()) { engine.on (m.getNoteNumber(), m.getFloatVelocity(), s); droning = wants; } else if (m.isNoteOff()) engine.off (m.getNoteNumber()); else if (m.isPitchWheel()) { bendBy = 2.0 * (m.getPitchWheelValue() - 8192) / 8192; s.bend = std::pow (2.0, bendBy / 12); }
            else if (m.isControllerOfType (1) || m.isControllerOfType (2)) { s.breath = m.getControllerValue() / 127.0; breath = (float) s.breath; } else if (m.isAllNotesOff() || m.isAllSoundOff()) { engine.allOff(); droning = false; }
            if (m.isNoteOnOrOff() || m.isAllNotesOff() || m.isAllSoundOff()) drone();
        }
        const auto y = engine.next (s); if (r != nullptr) { l[i] = (float) y.left; r[i] = (float) y.right; } else l[i] = (float) (0.5 * (y.left + y.right));
    }
    midi.clear(); for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, total); blowing = (float) engine.blowing(); level = jmax (b.getMagnitude (0, 0, total), level.load() * std::exp (-(float) (total / (0.3 * getSampleRate())))); for (int k = 0; k < 128; ++k) lit[(size_t) k] = engine.playing (k);
}
AudioProcessorEditor* ReedProcessor::createEditor() { return new ReedEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReedProcessor(); }

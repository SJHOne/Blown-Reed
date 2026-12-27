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
        { "The breath opens the filters", { FILTERED, { "lowcut", 3200 }, { "opens", 8 }, { "plate", 1 } } }, { "Thin line, dry", { FILTERED, { "lowcut", 1500 }, { "follow", 7 } } }, { "Two filters, singing edge", { { "filter1", 1 }, { "filter2", 1 }, { "lowcut", 1100 }, { "peak", 7 }, { "echo", 1 }, { "echomuch", 3.5 } } },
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
    const auto on = [&] (int n, float v) { engine.on (n, v, s); droning = wants; drone(); }; const auto off = [&] (int n) { engine.off (n); drone(); }; const auto bend = [&] (float v) { bendBy = v; s.bend = std::pow (2.0, bendBy / 12); }; const auto blow = [&] (float v) { s.breath = v; breath = v; breathSeen = v; };
    // The window's breath is noticed here; the wheel's below.
    if (const float b0 = breath; b0 != breathSeen) { breathSeen = b0; if (! replaying) recorder.control (Phrase::breath, b0, clock); }
    const SpinLock::ScopedTryLockType lock (replayLock); auto* r1 = lock.isLocked() ? replay.get() : nullptr; if (r1 != nullptr && ! replaying) r1 = nullptr;
    const auto finish = [&] { if (r1 == nullptr) return; engine.allOff(); droning = droning && r1->droneWas && s.drone.hold; drone(); blow (r1->breathWas); bend (0); replaying = false; r1 = nullptr; };
    if (r1 != nullptr && ! r1->started) { r1->started = true; r1->breathWas = breath; r1->droneWas = droning; engine.allOff(); drone(); } if (halt.exchange (false)) finish();
    const double each = 1 / getSampleRate();
    for (int i = 0; i < total; ++i)
    {
        for (; next != midi.end() && (*next).samplePosition <= i; ++next)
        {
            const auto m = (*next).getMessage();
            if (m.isNoteOn()) { finish(); recorder.key (true, m.getNoteNumber(), m.getFloatVelocity(), clock, (float) s.breath, (float) bendBy); on (m.getNoteNumber(), m.getFloatVelocity()); }
            else if (m.isNoteOff()) { recorder.key (false, m.getNoteNumber(), 0, clock, 0, 0); if (r1 == nullptr) off (m.getNoteNumber()); }
            else if (m.isPitchWheel()) { const float v = 2.0f * (float) (m.getPitchWheelValue() - 8192) / 8192; finish(); bend (v); recorder.control (Phrase::bend, v, clock); }
            else if (m.isControllerOfType (1) || m.isControllerOfType (2)) { const float v = (float) m.getControllerValue() / 127; finish(); blow (v); recorder.control (Phrase::breath, v, clock); }
            else if (m.isAllNotesOff() || m.isAllSoundOff()) { finish(); recorder.allOff (clock); engine.allOff(); droning = false; drone(); }
        }
        if (r1 != nullptr)
        {
            auto& q = *r1; for (; q.next < q.phrase.events.size() && q.phrase.events[q.next].at <= q.at; ++q.next) { const auto& e = q.phrase.events[q.next]; if (e.kind == Phrase::on) on (e.note, e.value); else if (e.kind == Phrase::off) off (e.note); else if (e.kind == Phrase::bend) bend (e.value); else blow (e.value); }
            if (q.at >= q.phrase.seconds) finish(); else q.at += each;
        }
        clock += each; const auto y = engine.next (s); if (r != nullptr) { l[i] = (float) y.left; r[i] = (float) y.right; } else l[i] = (float) (0.5 * (y.left + y.right));
    }
    recorder.time (clock);
    midi.clear(); for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, total); blowing = (float) engine.blowing(); level = jmax (b.getMagnitude (0, 0, total), level.load() * std::exp (-(float) (total / (0.3 * getSampleRate())))); for (int k = 0; k < 128; ++k) lit[(size_t) k] = engine.playing (k);
}
void ReedProcessor::playAgain()
{
    if (replaying) { halt = true; return; } auto q = std::make_unique<Replay>(); q->phrase = recorder.copy(); if (q->phrase.empty()) return;
    { const SpinLock::ScopedLockType lock (replayLock); std::swap (q, replay); halt = false; replaying = true; }
}
AudioBuffer<float> ReedProcessor::rendered (const Phrase& p, double rate) const
{
    if (p.empty()) return {}; auto e = std::make_unique<reed::Engine>(); e->prepare (rate); auto s = settings(); s.bend = 1; const bool wants = s.drone.on && s.drone.fixed; bool live = false; const auto drone = [&] { if (wants && ! s.drone.hold) live = e->keysDown(); e->drone (live, s); };
    // Then until it has died away, echoes and all. The longest gap between echoes is 2 seconds, but for steps in slow songs.
    const int last = (int) (p.seconds * rate), most = last + (int) (rate * 30), patience = (int) (rate * (s.echo > 0 ? s.echoTime + 0.3 : s.plate > 0 ? 0.75 : 0.25)); AudioBuffer<float> y (2, most); auto *l = y.getWritePointer (0), *r = y.getWritePointer (1); size_t next = 0; int n = 0, quiet = 0;
    for (; n < most; ++n)
    {
        for (; next < p.events.size() && p.events[next].at * rate <= n; ++next) { const auto& v = p.events[next]; if (v.kind == Phrase::on) { e->on (v.note, v.value, s); live = wants; drone(); } else if (v.kind == Phrase::off) { e->off (v.note); drone(); } else if (v.kind == Phrase::bend) s.bend = std::pow (2.0, v.value / 12); else s.breath = v.value; }
        if (n == last) { live = false; e->allOff(); } const auto o = e->next (s); l[n] = (float) o.left; r[n] = (float) o.right; if (n < last) continue; quiet = std::max (std::abs (o.left), std::abs (o.right)) < 0.0003 ? quiet + 1 : 0; if (quiet >= patience) break;
    }
    n = jlimit (1, most, n - jmax (0, quiet - (int) (rate * 0.02))); y.setSize (2, n, true); const int fade = jmin (n, (int) (rate * (n > most - 10 ? 2 : 0.05))); y.applyGainRamp (n - fade, fade, 1, 0); return y;
}
bool ReedProcessor::writeWav (const File& f) const
{
    const auto y = rendered (recorder.copy(), 48000); if (y.getNumSamples() == 0 || ! f.getParentDirectory().createDirectory() || ! f.deleteFile()) return false; std::unique_ptr<OutputStream> out = f.createOutputStream(); if (out == nullptr) return false;
    WavAudioFormat wav; auto w = wav.createWriterFor (out, AudioFormatWriterOptions().withSampleRate (48000).withNumChannels (2).withBitsPerSample (24)); return w != nullptr && w->writeFromAudioSampleBuffer (y, 0, y.getNumSamples());
}
String ReedProcessor::describe (int i) const
{
    if (! kept (i)) return "Empty"; const char* names[] = { "Soprano", "Alto", "Bass" }; StringArray s { names[jlimit (0, 2, roundToInt (stored (i, "reed")))] }; int filters = 0; for (auto* id : { "filter1", "filter2", "filter3", "filter4" }) filters += stored (i, id) > 0.5f; if (filters > 0) s.add (String (filters) + (filters == 1 ? " filter" : " filters"));
    for (auto& [id, name] : std::initializer_list<std::pair<const char*, const char*>> { { "drone", "drone" }, { "ring", "ring modulator" }, { "echo", "echo" }, { "plate", "plate" } }) if (stored (i, id) > 0.5f) s.add (name); return s.joinIntoString (", ");
}
AudioProcessorEditor* ReedProcessor::createEditor() { return new ReedEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReedProcessor(); }

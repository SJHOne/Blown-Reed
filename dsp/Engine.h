#pragma once
#include "Reed.h"
#include "Treatment.h"

namespace reed
{
struct Settings
{
    double breath = 0; int blow = 0;                    // blow: 0 the wheel, 1 how hard the key is struck, 2 both
    int kind = 0; double tremble = 0.12, trembleRate = 5.2, hiss = 0.5, unsteady = 0.5, speak = 1, bend = 1;
    struct { std::array<bool, 4> on {}; double low = 2400, spread = 0.12, peak = 0, high = 7500, opens = 0, follow = 0; bool top = false; } filter;
    struct { bool on = false, hold = false, alone = true, fixed = false; int split = 60, note = 48, chord = 0; double level = 0.6, breath = 0.7, swell = 0.5; } drone;
    struct { bool on = false, all = false; double hz = 55, much = 0.6, wander = 0.5; } ring;
    double drive = 0, wobble = 0.3, echo = 0, echoTime = 0.375, again = 0.6, plate = 0, plateTime = 4, output = 1;
};
struct Pair { double left = 0, right = 0; };

class Engine
{
public:
    static constexpr int voices = 16;
    void prepare (double r) { rate = r; Tables::get(); reset(); }
    void reset()
    {
        for (auto& v : voice) v = {}; chance = {}; tick = 0; slow = 0; fresh = true; count = 0; trembleAt = swellAt = ringAt = wanderAt = 0; amount = {}; stage = {}; breath = wind = 0; crowd = { 1, 1 };
        for (auto& f : row) f.clear(); top.clear(); for (auto& b : box) for (auto& f : b) f.clear(); thin[0].y = thin[1].y = 0; airLow.clear(); airHigh.y = 0; airHigh.at (1200, rate); airLow.low (7000, rate); kind = -1;
        for (int i = 0; i < 2; ++i) { side[(size_t) i].tape.prepare (rate); side[(size_t) i].echo.prepare (rate); side[(size_t) i].plate.prepare (rate, i ? 1.063 : 1); }
    }
    void on (int note, double velocity, const Settings& s)
    {
        const bool low = s.drone.on && ! s.drone.fixed && note < s.drone.split; Voice* same = nullptr; for (auto& v : voice) if (v.note == note && ! v.fixed && v.sounding()) same = &v;
        if (low && s.drone.hold && same != nullptr && same->latched) { same->latched = same->down = false; return; }           // a second press lets a held drone go
        begin (same, note, velocity, low, s)->latched = low && s.drone.hold;
    }
    /** A drone of its own notes, which needs no key. Call it whenever something changes: it starts what is missing and lets go what is not wanted. */
    void drone (bool wanted, const Settings& s)
    {
        static const std::vector<std::vector<int>> chords { { 0 }, { 0, 7 }, { 0, 12 }, { 0, 7, 12 }, { 0, 3, 7 } }; const auto& c = chords[(size_t) std::clamp (s.drone.chord, 0, 4)];
        for (auto& v : voice) if (v.fixed && ! (wanted && std::find (c.begin(), c.end(), v.note - s.drone.note) != c.end())) v.fixed = v.latched = v.down = false;
        if (wanted) for (int k : c) { bool there = false; for (auto& v : voice) there = there || (v.fixed && v.note == s.drone.note + k); if (! there) { auto* v = begin (nullptr, s.drone.note + k, 0.8, true, s); v->fixed = v->latched = true; } }
    }
    bool keysDown() const { for (auto& v : voice) if (v.down && ! v.fixed) return true; return false; }
    void off (int note) { for (auto& v : voice) if (v.note == note && ! v.fixed) v.down = false; }
    void allOff() { for (auto& v : voice) v.down = v.latched = v.fixed = false; }

    Pair next (const Settings& s)
    {
        if (fresh) breath = s.breath;                       // an export begins with the wheel where it was
        if (tick == 0) control (s);
        tick = (tick + 1) % 16;
        breath += easeBreath * (s.breath - breath); const double shake = 1 + s.tremble * std::min (1.0, 1.5 * wind) * std::sin (2 * pi * trembleAt); trembleAt += s.trembleRate / rate; trembleAt -= std::floor (trembleAt);
        const auto &t = Tables::get (s.kind), &was = Tables::get (kindWas); turned = std::min (1.0, turned + 1 / (0.03 * rate)); double bus[2] = { 0, 0 }, windy[2] = { 0, 0 }, strongest = 0;
        for (auto& v : voice)
        {
            if (! v.sounding()) { v.air = 0; continue; }
            double b = v.low && s.drone.alone ? droneBreath : s.blow == 0 ? breath : s.blow == 1 ? v.strength : breath * v.strength * 1.25; if (! (v.low && s.drone.alone)) strongest = std::max (strongest, v.air);
            b = std::clamp (b * shake, 0.0, 1.1) / crowd[v.low]; const double y = v.next (b, rate, t, was, turned); bus[v.low] += y; windy[v.low] += v.air * (1 + 0.8 * std::max (0.0, 1 - 4 * std::abs (v.phase - 0.25)));
        }
        wind = strongest;
        const double n = airLow.next (airHigh.high (chance.even() - 0.5)) * 0.10 * amount[6]; double high = body (0, bus[0] + n * windy[0]), low = body (1, bus[1] + n * windy[1]);
        for (size_t i = 0; i < 4; ++i) { const double f = row[i].next (high); high += stage[i] * (f - high); } { const double f = top.next (high); high += stage[4] * (f - high); }
        const double hz = s.ring.hz + 5 * s.ring.wander * std::sin (2 * pi * wanderAt); wanderAt += 0.07 / rate; wanderAt -= std::floor (wanderAt); ringAt += hz / rate; ringAt -= std::floor (ringAt); const double c = 1.4 * std::sin (2 * pi * ringAt);
        low += amount[0] * low * (c - 1); high += amount[1] * high * (c - 1);
        const double y = 0.30 * (high + amount[2] * low); return { through (side[0], y, s), through (side[1], y, s) };
    }
    int sounding() const { int n = 0; for (auto& v : voice) n += v.sounding(); return n; }
    double blowing() const { return wind; }
    bool playing (int note) const { for (auto& v : voice) if (v.note == note && (v.down || v.latched)) return true; return false; }
private:
    Voice* begin (Voice* v, int note, double velocity, bool low, const Settings& s)
    {
        if (v == nullptr) { v = &voice[0]; double least = 1e9; for (auto& q : voice) { const double much = ! q.sounding() ? -1 : (q.down || q.latched ? 10 : 0) + q.air + 1e-6 * q.order; if (much < least) { least = much; v = &q; } } }
        v->start (note, velocity, low, rate, s.speak * makeOf (s.kind).slow); v->order = ++count; v->wantMakeup = makeupFor (*v, s); v->makeup = v->wantMakeup; v->control (rate, s.bend, makeOf (s.kind).pitch, s.unsteady, chance); return v;
    }
    struct Chain { Tape tape; Echo echo; Plate plate; };
    double cutOf (int i, double base) const { return std::clamp (base * (1 + spread * (i - 1.65)), 20.0, rate * 0.4); }
    double lowCut (const Settings& s, double hz) const { return s.filter.low * std::pow (hz / 880, s.filter.follow) * std::exp2 (-2 * s.filter.opens * wind); }
    double sharp (int i, const Settings& s) const { return i < 2 ? 0.7071 * std::pow (5.0, s.filter.peak) : 0.7071; }
    static void high (Biquad& b, double f, double q, double rate) { const double w = 2 * pi * f / rate, c = std::cos (w), a = std::sin (w) / (2 * q); b.set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + a, -2 * c, 1 - a); }
    /** What the filters take away is mostly given back, so that they change the colour more than the loudness. */
    double makeupFor (const Voice& v, const Settings& s) const
    {
        if (v.low) return 1; double before = 0, after = 0; const auto& t = Tables::get (s.kind); const double cut = lowCut (s, followed);
        for (int h = 1; h <= 40; ++h)
        {
            const double f = h * v.base * makeOf (s.kind).pitch; if (f > 16000) break; double e = t.strength (h); e *= e; before += e;
            for (int i = 0; i < 4; ++i) if (s.filter.on[(size_t) i]) { const double x = f / cutOf (i, cut), q = sharp (i, s); e *= x * x * x * x / ((1 - x * x) * (1 - x * x) + x * x / (q * q)); }
            if (s.filter.top) { const double x = f / s.filter.high; e /= 1 + x * x * x * x; } after += e;
        }
        return std::clamp (std::pow (before / std::max (after, 1e-12), 0.5), 0.3, 60.0);
    }
    double body (size_t i, double x) { x = thin[i].high (x); for (auto& f : box[i]) x = f.next (x); return x; }
    double through (Chain& k, double y, const Settings& s)
    {
        const double t = k.tape.next (y * 2, 0.2 + 1.6 * s.wobble); y += amount[7] * (0.5 * t * (1 + 1.3 * s.drive) - y);
        const double dry = y; const double e = k.echo.next (dry, s.echoTime, s.again); y += amount[3] * e; y += amount[4] * 0.16 * k.plate.next (dry + amount[3] * e); y *= amount[5];
        const double m = std::abs (y); return m < 0.7 ? y : std::copysign (0.7 + 0.3 * std::tanh ((m - 0.7) / 0.3), y);
    }
    void control (const Settings& s)
    {
        const double d = 16 / rate, k = fresh ? 1 : towards (0.02, rate / 16); easeBreath = towards (0.012, rate); spread = s.filter.spread;
        const double goal[] = { s.ring.on ? s.ring.much : 0.0, s.ring.on && s.ring.all ? s.ring.much : 0.0, s.drone.level, s.echo, s.plate, s.output, s.hiss, s.drive > 0 ? 1.0 : 0.0 };
        for (size_t i = 0; i < amount.size(); ++i) amount[i] += k * (goal[i] - amount[i]); for (size_t i = 0; i < 5; ++i) stage[i] += k * ((i < 4 ? s.filter.on[i] : s.filter.top) - stage[i]);
        // A drone that blows itself swells slowly, never twice at quite the same time.
        swellAt += d; const double w = 0.5 + 0.32 * std::sin (2 * pi * 0.061 * swellAt) + 0.18 * std::sin (2 * pi * 0.1037 * swellAt + 1); droneBreath = s.drone.breath * (1 - s.drone.swell * w); if (! s.drone.hold) for (auto& v : voice) if (! v.fixed) v.latched = false;
        int n[2] = { 0, 0 }; const Voice* newest = nullptr; for (auto& v : voice) if (v.sounding()) { if (v.down || v.latched) ++n[v.low]; if (! v.low && (newest == nullptr || v.order > newest->order)) newest = &v; }
        for (size_t i = 0; i < 2; ++i) crowd[i] += towards (0.03, rate / 16) * (std::pow (std::max (1, n[i]), 0.22) - crowd[i]);                    // all the reeds share one breath
        if (newest != nullptr) followed += k * (newest->base - followed);
        const bool deep = (slow = (slow + 1) % 32) == 0; for (auto& v : voice) if (v.sounding()) { if (deep) v.wantMakeup = makeupFor (v, s); v.control (rate, s.bend, makeOf (s.kind).pitch, s.unsteady, chance); }
        const double cut = lowCut (s, followed); if (std::abs (cut / madeCut - 1) > 0.0005 || std::abs (s.filter.peak - madePeak) > 0.001 || std::abs (spread - madeSpread) > 0.001 || fresh) { madeCut = cut; madePeak = s.filter.peak; madeSpread = spread; for (int i = 0; i < 4; ++i) high (row[(size_t) i], cutOf (i, cut), sharp (i, s), rate); }
        if (fresh || std::abs (s.filter.high - madeHigh) > 0.5) { madeHigh = s.filter.high; top.low (madeHigh, rate); }
        if (kind != s.kind) { kindWas = kind < 0 ? s.kind : kind; turned = kind < 0 ? 1 : 0; kind = s.kind; const double z = kind == 0 ? 1 : kind == 1 ? 0.8 : 0.55; for (size_t i = 0; i < 2; ++i) { thin[i].at (260 * z, rate); box[i][0].peak (720 * z, 3, 1.2, rate); box[i][1].peak (1650 * z, 5, 1.6, rate); box[i][2].peak (2900 * z, 4, 2, rate); box[i][3].peak (4700 * z, -4, 1.5, rate); box[i][4].low (8500 * std::sqrt (z), rate); } }
        for (auto& q : side) { q.tape.set (0.3 + 2.4 * s.drive, mix (12000, 4200, s.drive)); q.plate.last (s.plateTime); }
        fresh = false;
    }
    std::array<Voice, voices> voice; Random chance; std::array<Chain, 2> side; std::array<Biquad, 4> row; Biquad top, airLow; OnePole airHigh; std::array<std::array<Biquad, 5>, 2> box; std::array<OnePole, 2> thin; std::array<double, 8> amount {}; std::array<double, 5> stage {}; std::array<double, 2> crowd { 1, 1 };
    double rate = 48000, breath = 0, wind = 0, droneBreath = 0, trembleAt = 0, swellAt = 0, ringAt = 0, wanderAt = 0, easeBreath = 0.01, spread = 0.12, followed = 880, madeCut = 1, madePeak = -1, madeSpread = -1, madeHigh = -1, turned = 1; int tick = 0, slow = 0, kind = -1, kindWas = 0; uint32_t count = 0; bool fresh = true;
};
}

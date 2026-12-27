// The engine by itself. Usage: dsp_tests [folder: writes sounds to hear]
#include "../dsp/Engine.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
using namespace reed;
static int failures = 0;
static void check (bool ok, const std::string& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.c_str()); failures += ! ok; }
static std::string n (double v, int p = 2) { char b[40]; std::snprintf (b, 40, "%.*f", p, v); return b; }
struct Note { int note; double on, off; };
using Shape = std::function<void (Settings&, double)>;
static std::vector<Pair> play (Settings s, std::vector<Note> notes, double seconds, Shape shape = {}, double rate = 48000)
{
    auto e = std::make_unique<Engine>(); e->prepare (rate); std::vector<Pair> y; const int N = (int) (seconds * rate); y.reserve ((size_t) N);
    for (int i = 0; i < N; ++i) { if (shape && i % 32 == 0) shape (s, i / rate); for (auto& k : notes) { if (i == (int) (k.on * rate)) e->on (k.note, 0.8, s); if (i == (int) (k.off * rate)) e->off (k.note); } y.push_back (e->next (s)); }
    return y;
}
static double level (const std::vector<Pair>& y, double a, double b, double rate = 48000) { double t = 0; for (int i = (int) (a * rate); i < (int) (b * rate); ++i) t += y[(size_t) i].left * y[(size_t) i].left; return std::sqrt (t / ((b - a) * rate)); }
static double peak (const std::vector<Pair>& y) { double m = 0; for (auto& p : y) m = std::max ({ m, std::abs (p.left), std::abs (p.right) }); return m; }
static double tone (const std::vector<Pair>& y, double f, double a, double b, double rate = 48000) { double c = 0, s = 0, w = 0; const int i0 = (int) (a * rate), i1 = (int) (b * rate); for (int i = i0; i < i1; ++i) { const double h = 0.5 - 0.5 * std::cos (2 * pi * (i - i0) / (i1 - i0)), p = 2 * pi * f * i / rate; c += h * y[(size_t) i].left * std::cos (p); s += h * y[(size_t) i].left * std::sin (p); w += h; } return 2 * std::hypot (c, s) / w; }
static double pitch (const std::vector<Pair>& y, double near, double a, double b) { double best = 0, at = 0; for (double c = -60; c <= 60; c += 1) if (const double t = tone (y, near * std::exp2 (c / 1200), a, b); t > best) { best = t; at = c; } return at; }
static void wav (const std::string& path, const std::vector<Pair>& y)
{
    std::FILE* f = std::fopen (path.c_str(), "wb"); if (f == nullptr) { check (false, "writes " + path); return; } const uint32_t bytes = (uint32_t) y.size() * 4, r = 48000; auto u4 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); }; auto u2 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u4 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f); u4 (16); u2 (1); u2 (2); u4 (r); u4 (r * 4); u2 (4); u2 (16); std::fwrite ("data", 1, 4, f); u4 (bytes);
    const double g = 0.7 / std::max (peak (y), 1e-9); for (auto& p : y) { u2 ((uint16_t) (int16_t) std::lround (p.left * g * 32000)); u2 ((uint16_t) (int16_t) std::lround (p.right * g * 32000)); } std::fclose (f);
}
int main (int argc, char** argv)
{
    Settings plain; plain.tremble = 0; plain.unsteady = 0; plain.hiss = 0; auto blown = [&] (double b) { auto s = plain; s.breath = b; return s; }; const double A = 440;
    Settings veil = plain; veil.breath = 0.7; veil.filter.on.fill (true); veil.filter.top = true;
    if (argc > 1)
    {
        const std::string to = std::string (argv[1]) + "/"; auto at = [] (double t, std::vector<std::pair<double, double>> p) { if (t <= p[0].first) return p[0].second; for (size_t i = 1; i < p.size(); ++i) if (t < p[i].first) return p[i - 1].second + (p[i].second - p[i - 1].second) * (t - p[i - 1].first) / (p[i].first - p[i - 1].first); return p.back().second; };
        Settings all = Settings(); all.filter = veil.filter; all.filter.low = 1900; all.drone.on = all.drone.hold = true; all.drone.split = 67; all.drone.level = 1; all.ring.on = true; all.echo = 0.5; all.echoTime = 0.52; all.again = 0.55; all.plate = 0.55; all.plateTime = 5;
        std::vector<Note> tune { { 53, .2, 24 }, { 60, 3, 23 }, { 56, 9, 16 }, { 55, 16, 24 }, { 81, 6.3, 8.9 }, { 84, 9.1, 10.6 }, { 83, 10.7, 13.7 }, { 79, 14, 16.2 }, { 81, 16.3, 20.3 }, { 76, 20.8, 23.8 } };
        auto breathe = [&] (Settings& s, double t) { double b = 0; for (size_t i = 4; i < tune.size(); ++i) { const double u = (t - tune[i].on) / (tune[i].off - tune[i].on); if (u >= 0 && u < 1) b = 0.45 + 0.5 * std::pow (std::sin (pi * u), 0.7); } s.breath = b; if (t > 24) s.drone.hold = false; };
        wav (to + "10 All together, the real engine.wav", play (all, tune, 31, breathe)); auto dry = all; dry.ring.on = false; wav (to + "11 The same without the ring modulator.wav", play (dry, tune, 31, breathe));
        Settings open; open.filter = veil.filter; open.plate = 0.5; wav (to + "12 Four filters switched in, one by one.wav", play (open, { { 69, .2, 12 } }, 16, [&] (Settings& s, double t) { s.breath = 0.7; for (int i = 0; i < 4; ++i) s.filter.on[(size_t) i] = t > 2.2 + 2 * i; s.filter.top = false; }));
        open.filter.opens = 0.8; open.filter.low = 3200; wav (to + "13 The breath opens the filters.wav", play (open, { { 57, .2, 6 }, { 64, .2, 6 }, { 60, 6.3, 12 }, { 67, 6.3, 12 } }, 16, [&] (Settings& s, double t) { s.breath = at (t, { { 0, 0 }, { 3.5, 1 }, { 6, .1 }, { 6.3, .1 }, { 9.5, 1 }, { 12, 0 } }); }));
        Settings three; three.plate = 0.15; wav (to + "14 Soprano, alto, bass - plain, then filtered.wav", play (three, { { 69, .2, 1.8 }, { 72, 2, 3.8 }, { 69, 4.2, 5.8 }, { 72, 6, 7.8 }, { 69, 8.2, 9.8 }, { 72, 10, 11.8 }, { 69, 12.2, 13.8 }, { 72, 14, 15.8 }, { 69, 16.2, 17.8 }, { 72, 18, 19.8 }, { 69, 20.2, 21.8 }, { 72, 22, 23.8 } }, 26, [&] (Settings& q, double t) { q.breath = 0.7; q.kind = (int) (t / 4) % 3; if (t >= 12) q.filter = veil.filter; }));
        return failures != 0;
    }
    { const auto y = play (blown (0), { { 69, .1, 1 } }, 1.5); check (peak (y) < 1e-6, "no breath, no sound"); }
    { const auto s = play (blown (0.25), { { 69, 0, 2 } }, 2), l = play (blown (1), { { 69, 0, 2 } }, 2); auto bright = [&] (const std::vector<Pair>& y) { return (tone (y, 6 * A, 1, 1.8) + tone (y, 5 * A, 1, 1.8)) / tone (y, 2 * A, 1, 1.8); }; double ps = pitch (s, A, 1, 1.8), pl = pitch (l, A, 1, 1.8);
      check (level (l, 1, 1.8) > 4 * level (s, 1, 1.8), "more breath is louder: " + n (level (s, 1, 1.8), 3) + " to " + n (level (l, 1, 1.8), 3)); check (bright (play (blown (1), { { 69, 0, 2 } }, 2)) > 0.9 * bright (s), "and no duller: " + n (bright (s), 3) + " to " + n (bright (l), 3)); check (ps > pl + 8 && std::abs (ps) < 8 && std::abs (pl) < 16, "and flatter, by cents: " + n (ps, 0) + " to " + n (pl, 0)); check (peak (l) > 0.15 && peak (l) < 0.7, "one reed at full breath, peak " + n (peak (l))); }
    { bool ok = true; for (int k : { 41, 53, 65, 77, 89, 96 }) { const double c = pitch (play (blown (0.4), { { k, 0, 2 } }, 2), hertz (k), 1, 1.8); ok = ok && std::abs (c) < 4; } check (ok, "in tune from F2 to C7"); }
    { const auto y = play (blown (0.9), { { 96, 0, 1.5 } }, 1.5); double f = hertz (96) * std::exp2 (-8.4 / 1200), worst = 0; for (double t = 500; t < 20000; t += 41) { const double h = t / f; if (std::abs (h - std::round (h)) * f > 60) worst = std::max (worst, tone (y, t, .7, 1.4)); } check (worst < 0.002 * tone (y, f, .7, 1.4), "no false tones in a high note: " + n (20 * std::log10 (worst / tone (y, f, .7, 1.4)), 0) + " dB"); }
    { auto open = blown (0.7); const auto a = play (open, { { 69, 0, 2 } }, 2), b = play (veil, { { 69, 0, 2 } }, 2); const double was = tone (a, A, 1, 1.8) / tone (a, 7 * A, 1, 1.8), is = tone (b, A, 1, 1.8) / tone (b, 7 * A, 1, 1.8); check (is < was / 1000, "four filters take the bass away: " + n (20 * std::log10 (is / was), 0) + " dB"); const double q = 20 * std::log10 (level (b, 1, 1.8) / level (a, 1, 1.8)); check (std::abs (q) < 9, "with most of the loudness given back: " + n (q, 1) + " dB");
      double least = 1, most = 0; for (int k = 57; k < 97; k += 5) { const double v = level (play (veil, { { k, 0, 1.5 } }, 1.5), 0.8, 1.4); least = std::min (least, v); most = std::max (most, v); } check (most / least < 3.5, "and even across the keys, " + n (least, 3) + " to " + n (most, 3)); }
    { const auto a = play (blown (0.7), { { 60, 0, 2 } }, 2), b = play (blown (0.7), { { 60, 0, 2 }, { 64, 0, 2 }, { 67, 0, 2 } }, 2); const double c = 20 * std::log10 (tone (b, hertz (60) * std::exp2 (-4 / 1200.), 1, 1.8) / tone (a, hertz (60) * std::exp2 (-5 / 1200.), 1, 1.8)); check (c < -1 && c > -9, "in a chord each reed gets less breath: " + n (c, 1) + " dB"); }
    { auto s = plain; s.drone.on = s.drone.hold = true; auto e = std::make_unique<Engine>(); e->prepare (48000); auto run = [&] (double t) { double m = 0; for (int i = 0; i < t * 48000; ++i) m = std::max (m, std::abs (e->next (s).left)); return m; }; e->on (48, .8, s); run (.5); e->off (48); run (.5); const double held = run (.5); e->on (48, .8, s); e->off (48); run (.6); const double gone = run (.3); e->on (48, .8, s); e->off (48); run (.5); s.drone.hold = false; run (.6); check (held > 0.02 && gone < 1e-4 && run (.2) < 1e-4, "a drone holds without wheel or key, and a second press or the switch ends it"); }
    { double worst = 0; for (double r : { 44100., 96000., 192000. }) { auto s = veil; const auto y = play (s, { { 76, 0, 1.5 } }, 1.5, {}, r); worst = std::max (worst, std::abs (20 * std::log10 (level (y, .8, 1.4, r) / level (play (s, { { 76, 0, 1.5 } }, 1.5), .8, 1.4)))); } check (worst < 1, "the same at other sample rates, within dB " + n (worst, 2)); }
    { auto s = Settings(); s.breath = 1; s.filter = veil.filter; s.filter.opens = 0.5; s.drone.on = s.ring.on = true; s.drive = 0.4; s.echo = s.plate = 0.5; std::vector<Note> many; for (int k = 0; k < 16; ++k) many.push_back ({ 48 + 3 * k, 0, 9 }); const auto t0 = std::chrono::steady_clock::now(); const auto y = play (s, many, 5); const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count(); check (ms / 5000 < 0.25, "16 reeds and every treatment use " + n (ms / 50, 1) + "% of one processor"); check (peak (y) <= 1, "and never pass full level: " + n (peak (y))); }
    std::printf ("\n%d failure(s)\n", failures); return failures != 0;
}

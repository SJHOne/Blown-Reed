#pragma once
#include "Common.h"

namespace reed
{
/** The three reeds: how far the tongue must swing to clear its slot, how much air gets by on the way back, how soft its edges are, how slowly it speaks, and its pitch against the key.
    The soprano lets air by on both sides, and so is thin; the alto stays open longer, on one side, and is rounder; the bass opens late, in short puffs, and buzzes. All guessed. */
struct Make { double clear, back, soft, slow, pitch; };
constexpr int makes = 3;
inline const Make& makeOf (int k) { static const Make m[] = { { 0.16, 0.42, 0.13, 1, 1 }, { -0.15, 0.04, 0.09, 1.4, 1 }, { 0.42, 0.0, 0.07, 2, 0.5 } }; return m[std::clamp (k, 0, makes - 1)]; }

/** One swing of the reed at 23 strengths of breath. The tongue passes through its slot; air gets by when it is clear, more on one side than the other;
    what is heard is the change in that flow. Each is kept with several limits on its harmonics, so that high notes make no false tones. */
class Tables
{
public:
    static constexpr int size = 2048, rows = 23, limits = 13, most = 256; static constexpr double step = 0.05;
    static const Tables& get (int kind = 0) { static const Tables t[] = { Tables (makeOf (0)), Tables (makeOf (1)), Tables (makeOf (2)) }; return t[std::clamp (kind, 0, makes - 1)]; }
    static int limitFor (double hz, double rate) { const double room = std::min (19000.0, 0.45 * rate) / hz; int l = 0; while (l + 1 < limits && upTo (l + 1) <= room) ++l; return l; }
    double at (double phase, double breath, int limit) const
    {
        const double p = phase * size, r = std::clamp (breath / step, 0.0, rows - 1.001); const int i = (int) p, k = (int) r; const float f = (float) (p - i), g = (float) (r - k);
        const float *a = row (k, limit), *b = a + limits * (size + 1); const float x = a[i] + f * (a[i + 1] - a[i]), y = b[i] + f * (b[i + 1] - b[i]); return x + g * (y - x);
    }
    /** How strong each harmonic is at a middling breath, for judging what a filter takes away. */
    double strength (int harmonic) const { return harmonic <= 64 ? spectrum[(size_t) harmonic] : 0; }
private:
    static int upTo (int l) { static const int n[] = { 1, 2, 3, 4, 6, 9, 13, 20, 32, 50, 85, 150, 256 }; return n[l]; }
    const float* row (int k, int l) const { return wave.data() + ((size_t) k * limits + (size_t) l) * (size + 1); }
    explicit Tables (const Make& m)
    {
        wave.assign ((size_t) rows * limits * (size + 1), 0); std::vector<double> s (size), y (size), sum (size); for (int i = 0; i < size; ++i) s[(size_t) i] = std::sin (2 * pi * i / size);
        const auto soft = [&] (double x) { const double w = m.soft; return w * std::log1p (std::exp (x / w)); };
        for (int k = 0; k < rows; ++k)
        {
            for (int i = 0; i < size; ++i) { const double x = s[(size_t) i] * (0.25 + 1.05 * k * step); y[(size_t) i] = std::sqrt (std::min (soft (x - m.clear) + m.back * soft (-x - 0.30) + 0.05, 1.4) + 0.02); }
            std::fill (sum.begin(), sum.end(), 0.0); int l = 0;
            for (int h = 1; h <= most; ++h)
            {
                double a = 0, b = 0; for (int i = 0; i < size; ++i) { const int j = (i * h) & (size - 1); a += y[(size_t) i] * s[(size_t) ((j + size / 4) & (size - 1))]; b += y[(size_t) i] * s[(size_t) j]; }
                a *= 2.0 * h / size; b *= 2.0 * h / size; if (k == 13 && h <= 64) spectrum[(size_t) h] = std::hypot (a, b);
                for (int i = 0; i < size; ++i) { const int j = (i * h) & (size - 1); sum[(size_t) i] += b * s[(size_t) ((j + size / 4) & (size - 1))] - a * s[(size_t) j]; }
                if (h == upTo (l)) { auto* w = wave.data() + ((size_t) k * limits + (size_t) l) * (size + 1); for (int i = 0; i <= size; ++i) w[i] = (float) sum[(size_t) (i % size)]; ++l; }
            }
        }
        double power = 0; for (int h = 1; h <= 64; ++h) power += spectrum[(size_t) h] * spectrum[(size_t) h]; const double g = 0.4 / std::sqrt (power); for (auto& v : wave) v *= (float) g; for (auto& v : spectrum) v *= g;     // all three equally loud
    }
    std::vector<float> wave; std::array<double, 65> spectrum {};
};

/** One reed and the key that opens it. */
struct Voice
{
    int note = -1; bool down = false, latched = false, low = false, fixed = false; double strength = 0.8, air = 0, phase = 0, age = 0, makeup = 1, wantMakeup = 1, wander = 0, aim = 0, wait = 0; uint32_t order = 0;
    double base = 440, slowness = 0.028, up = 0, fall = 0, easeWander = 0, step = 0; int limit = 0;
    bool sounding() const { return note >= 0 && (down || latched || air > 1e-4); }
    void start (int n, double velocity, bool isLow, double rate, double speak)
    {
        if (n != note || air < 1e-4) { phase = 0; air = 0; } note = n; down = true; latched = fixed = false; low = isLow; strength = velocity; age = 0; base = hertz (n);
        slowness = 0.028 * std::pow (440 / base, 0.7) * speak; up = towards (slowness, rate); fall = towards (0.035, rate); easeWander = towards (0.1, rate / 16);
    }
    /** Every 16 samples. */
    void control (double rate, double bend, double pitch, double unsteady, Random& chance)
    {
        wait -= 16 / rate; if (wait <= 0) { wait = 0.2; aim = chance.bell(); } wander += easeWander * (aim - wander); makeup += 0.02 * (wantMakeup - makeup);
        const double cents = 6 - 16 * air + 3.5 * unsteady * wander - 22 * std::exp (-age / 0.03), hz = base * pitch * bend * std::exp2 (cents / 1200); step = hz / rate; limit = Tables::limitFor (hz, rate);
    }
    double next (double breath, double rate, const Tables& t, const Tables& was, double turned)
    {
        const double want = down || latched ? breath : 0; air += (want > air ? up * (0.35 + 1.3 * want) : fall) * (want - air); age += 1 / rate; phase += step; phase -= std::floor (phase);
        double y = t.at (phase, air, limit); if (turned < 1) y = mix (was.at (phase, air, limit), y, turned); return y * std::pow (std::max (air, 1e-9), 1.1) * makeup;
    }
};
}

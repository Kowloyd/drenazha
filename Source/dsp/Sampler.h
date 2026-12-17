// DRENAZHA – sampler data: four built-in sounds (generated, no external files) + one user sample.
//
// A SampleData is immutable once handed to the audio thread.  The engine swaps user samples
// lock-free (see SynthEngine::setUserSample): the message thread builds a new SampleData, the
// audio thread picks it up at the start of a block and hands the old one back for deletion.
#pragma once
#include "DspUtil.h"
#include <vector>

namespace drz
{
struct SampleData
{
    std::vector<float> data;   // mono
    float sampleRate = 48000;
    int   size() const { return (int) data.size(); }

    // linear-interpolated read, pos in samples (clamped)
    inline float read (double pos) const
    {
        const int n = (int) data.size();
        if (n < 2) return 0.0f;
        if (pos <= 0) return data[0];
        int i = (int) pos;
        if (i >= n - 1) return data[(size_t) n - 1];
        const float f = (float) (pos - i);
        return data[(size_t) i] + f * (data[(size_t) i + 1] - data[(size_t) i]);
    }
};

// The built-in sounds are rendered once (deterministically) when the engine is prepared.
// All are recorded at C4 (261.63 Hz) so the default root note is 60.
namespace builtin
{
    inline SampleData make (int kind, float fs)
    {
        SampleData s; s.sampleRate = fs;
        const float f = 261.6256f;
        const int   len = (int) (fs * 4.0f);
        s.data.assign ((size_t) len, 0.0f);
        Rng rng; rng.seed (0x51u + (uint32_t) kind * 977u);
        float lp = 0, lp2 = 0, bp1 = 0, bp2 = 0;
        double ph = 0;
        for (int i = 0; i < len; ++i)
        {
            const float t = (float) i / fs;
            const float onset = std::min (1.0f, t / 0.04f);
            float v = 0;
            switch (kind)
            {
                case 0: // Staklena flauta: soft partials, breath, gentle tremolo
                {
                    ph += f / fs; const float p = (float) (kTwoPi * (ph - std::floor (ph)));
                    const float tone = std::sin (p) * .6f + std::sin (2 * p) * .18f + std::sin (3 * p) * .1f + std::sin (5 * p) * .04f;
                    lp = lp * 0.96f + rng.bi() * 0.04f;
                    v = (tone * (1.0f + 0.12f * std::sin (kTwoPi * 4.7f * t)) + lp * 1.6f) * 0.75f * onset;
                    break;
                }
                case 1: // Gudalo: bowed string body, slow vibrato, bow noise
                {
                    const float vib = 1.0f + 0.004f * std::sin (kTwoPi * 5.2f * t) * std::min (1.0f, t / 1.5f);
                    ph += f * vib / fs; const float p = (float) (kTwoPi * (ph - std::floor (ph)));
                    float body = 0;
                    for (int k = 1; k <= 14; ++k) body += ((k & 1) ? 1.0f : -1.0f) * std::sin (k * p) / k * (1.0f + 0.6f * std::sin (k * 0.7f));
                    lp = lp * 0.65f + body * 0.35f;
                    lp2 = lp2 * 0.95f + rng.bi() * 0.05f;
                    v = (lp * 0.9f + lp2 * 2.5f * (1.0f + 0.5f * std::sin (kTwoPi * 0.8f * t))) * 0.55f * std::min (1.0f, t / 0.25f);
                    break;
                }
                case 2: // Zvono: struck bell, inharmonic partials, rings out
                {
                    ph += f / fs; const float p = (float) (kTwoPi * ph);
                    const float r[5] = { 1.0f, 2.76f, 5.4f, 8.93f, 0.5f }, a[5] = { 1, .5f, .3f, .15f, .4f }, d[5] = { 2.2f, 1.2f, .6f, .3f, 3.0f };
                    for (int k = 0; k < 5; ++k) v += std::sin (r[k] * p) * a[k] * std::exp (-t / d[k]);
                    v *= 0.45f * std::min (1.0f, t / 0.002f);
                    break;
                }
                default: // Dah: breath noise resonated at the pitch
                {
                    const float w0 = kTwoPi * f / fs, q = 25.0f, al = std::sin (w0) / (2 * q);
                    const float x = rng.bi();
                    // simple resonator (bandpass state variable)
                    const float g = std::tan (kPi * f / fs), k = 1.0f / q;
                    const float hp = (x - (k + g) * bp1 - bp2) / (1 + g * (g + k));
                    const float bp = g * hp + bp1; bp1 = g * hp + bp; const float lpv = g * bp + bp2; bp2 = g * bp + lpv;
                    (void) al; (void) w0;
                    lp = lp * 0.98f + x * 0.02f;
                    v = (bp * 2.2f + lp * 0.8f) * onset * (1.0f + 0.2f * std::sin (kTwoPi * 0.35f * t));
                    break;
                }
            }
            s.data[(size_t) i] = v;
        }
        // normalise to -6 dBFS peak
        float pk = 1.0e-6f; for (float x : s.data) pk = std::max (pk, std::fabs (x));
        for (float& x : s.data) x *= 0.5f / pk;
        return s;
    }
}
} // namespace drz

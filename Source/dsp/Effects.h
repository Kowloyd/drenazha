// DRENAZHA – sound-shaping effects inside the synthesis engine
//   Lampa   : asymmetric triode-style saturation (even harmonics) with TOPLINA – the tube
//             "warms up" with the energy that goes through it and cools down in silence.
//   Prostor : 8-line feedback-delay-network reverb (Hadamard matrix, damped, modulated).
//   Sirina  : mid/side stereo width.
//   Chorus  : master-section stereo chorus (rate, depth, mix, feedback, width).
#pragma once
#include "DspUtil.h"
#include <vector>
#include <array>

namespace drz
{
// ------------------------------------------------------------------------------------ Lampa
class Tube
{
public:
    void setSampleRate (float sr)
    {
        fs = sr;
        for (auto& c : ch) { c.dc.setCutoff (12.0f, fs); c.dc.reset(); c.tone.reset(); }
        heat = 0; env = 0;
        upCoef = 1.0f - std::exp (-1.0f / (12.0f * fs));     // warms up in ~12 s of playing
        dnCoef = 1.0f - std::exp (-1.0f / (35.0f * fs));     // cools down in ~35 s
        envCoef = 1.0f - std::exp (-1.0f / (0.3f * fs));
    }

    void process (float* l, float* r, int n, float drive, float heatAmt)
    {
        for (int i = 0; i < n; ++i)
        {
            const float x2 = 0.5f * (l[i] * l[i] + r[i] * r[i]);
            env += envCoef * (x2 - env);
            const float target = heatAmt * clampf (std::sqrt (env) * 5.0f, 0.0f, 1.0f);
            heat += (target > heat ? upCoef : dnCoef) * (target - heat);
            if ((i & 31) == 0)
            {
                const float d = clampf (drive + heat * 0.45f, 0.0f, 1.4f);
                g = 0.35f + d * d * 5.0f;
                makeup = 1.0f / (0.9f * std::sqrt (g) + 0.1f * g);
                const float bright = 16000.0f - 9000.0f * heat;
                for (auto& c : ch) c.tone.setCutoff (bright, fs);
            }
            l[i] = stage (ch[0], l[i]);
            r[i] = stage (ch[1], r[i]);
        }
    }
    float temperature() const { return heat; }

private:
    struct Ch { OnePoleHP dc; OnePoleLP tone; };
    Ch ch[2];
    float fs = 96000, heat = 0, env = 0, upCoef = 0, dnCoef = 0, envCoef = 0, g = 1, makeup = 1;

    inline float stage (Ch& c, float x)
    {
        // grid bias pushes the transfer curve off centre → 2nd harmonic like a triode
        constexpr float k = 1.6f, b = 0.28f;
        static const float o = std::tanh (k * b);
        const float y = std::tanh (k * (x * g + b)) - o;
        return c.tone.process (c.dc.process (y)) * makeup;
    }
};

// ------------------------------------------------------------------------------------ Prostor
class FdnReverb
{
public:
    void setSampleRate (float sr)
    {
        fs = sr;
        static const int base[8] = { 1557, 1617, 1491, 1422, 1277, 1356, 1188, 1116 };
        for (int i = 0; i < 8; ++i)
        {
            maxLen[i] = (int) (base[i] * fs / 44100.0f * 2.2f) + 64;
            line[i].assign ((size_t) maxLen[i], 0.0f);
            w[i] = 0; damp[i].reset(); modPh[i] = (float) i / 8.0f;
        }
        static const int ap[4] = { 142, 107, 379, 277 };
        for (int i = 0; i < 4; ++i) { apLen[i] = (int) (ap[i] * fs / 44100.0f); apBuf[i].assign ((size_t) apLen[i] + 1, 0.0f); apW[i] = 0; }
        for (int i = 0; i < 8; ++i) baseLen[i] = (float) base[i] * fs / 44100.0f;
    }

    void process (float* l, float* r, int n, float mix, float size)
    {
        if (mix < 1.0e-4f && ! tail) return;
        const float scale = 0.45f + size * 1.5f;
        const float rt60 = 0.6f + size * size * 11.0f;
        const float dampHz = 9000.0f - size * 4500.0f;
        float gain[8];
        for (int i = 0; i < 8; ++i)
        {
            const float len = baseLen[i] * scale;
            gain[i] = std::pow (10.0f, -3.0f * len / (rt60 * fs));
            damp[i].setCutoff (dampHz, fs);
        }
        const float wet = std::sin (mix * kPi * 0.5f), dry = std::cos (mix * kPi * 0.5f);
        float peak = 0;
        for (int s = 0; s < n; ++s)
        {
            float in = (l[s] + r[s]) * 0.35f;
            for (int a = 0; a < 4; ++a) in = allpass (a, in);
            float o[8];
            for (int i = 0; i < 8; ++i)
            {
                modPh[i] += (0.07f + 0.013f * i) / fs; if (modPh[i] >= 1) modPh[i] -= 1;
                const float d = baseLen[i] * scale + 6.0f * std::sin (kTwoPi * modPh[i]);
                o[i] = read (i, d);
            }
            // Hadamard 8x8 (normalised) – energy preserving
            float h[8];
            for (int i = 0; i < 8; ++i) h[i] = o[i];
            for (int len = 1; len < 8; len <<= 1)
                for (int i = 0; i < 8; i += len << 1)
                    for (int j = i; j < i + len; ++j) { const float a = h[j], b = h[j + len]; h[j] = a + b; h[j + len] = a - b; }
            for (int i = 0; i < 8; ++i)
            {
                const float fb = damp[i].process (h[i] * 0.35355339f) * gain[i];
                line[i][(size_t) w[i]] = fb + in;
                if (++w[i] >= maxLen[i]) w[i] = 0;
            }
            const float wl = (o[0] + o[2] + o[4] + o[6]) * 0.5f, wr = (o[1] + o[3] + o[5] + o[7]) * 0.5f;
            peak = std::max (peak, std::fabs (wl) + std::fabs (wr));
            l[s] = l[s] * dry + wl * wet;
            r[s] = r[s] * dry + wr * wet;
        }
        tail = peak > 1.0e-6f;
    }

private:
    float fs = 48000;
    std::vector<float> line[8]; int w[8] {}, maxLen[8] {}; float baseLen[8] {}, modPh[8] {};
    OnePoleLP damp[8];
    std::vector<float> apBuf[4]; int apLen[4] {}, apW[4] {};
    bool tail = false;

    inline float read (int i, float d) const
    {
        const int N = maxLen[i];
        d = std::clamp (d, 1.0f, (float) (N - 2));
        float rp = (float) w[i] - d; if (rp < 0) rp += (float) N;
        int i0 = (int) rp; const float f = rp - (float) i0;
        if (i0 >= N) i0 -= N;                  // float rounding can land exactly on N
        const int i1 = (i0 + 1) % N;
        return line[i][(size_t) i0] + f * (line[i][(size_t) i1] - line[i][(size_t) i0]);
    }
    inline float allpass (int a, float x)
    {
        const int N = apLen[a] + 1;
        const int rIdx = (apW[a] + 1) % N;
        const float d = apBuf[a][(size_t) rIdx];
        const float y = -0.6f * x + d;
        apBuf[a][(size_t) apW[a]] = x + 0.6f * y;
        apW[a] = rIdx;
        return y;
    }
};

// ------------------------------------------------------------------------------------ Sirina
inline void stereoWidth (float* l, float* r, int n, float width)
{
    const float wgt = width * 1.6f;            // 0 = mono, 0.625 = unchanged, 1 = wide
    for (int i = 0; i < n; ++i)
    {
        const float m = 0.5f * (l[i] + r[i]), s = 0.5f * (l[i] - r[i]) * wgt;
        l[i] = m + s; r[i] = m - s;
    }
}

// ------------------------------------------------------------------------------------ Chorus
// Two modulated delay taps per side (quadrature LFOs), cubic interpolation, feedback with a
// high-pass in the loop (no low-end build-up), parameter smoothing and click-free on/off.
class StereoChorus
{
public:
    void setSampleRate (float sr)
    {
        fs = sr;
        size = (int) (fs * 0.06f) + 8;
        bufL.assign ((size_t) size, 0.0f); bufR.assign ((size_t) size, 0.0f);
        w = 0; ph = 0; fbL = fbR = 0; amt = 0;
        hpL.setCutoff (90.0f, fs); hpR.setCutoff (90.0f, fs); hpL.reset(); hpR.reset();
        smRate = 0.45f; smDepth = 0.45f; smMix = 0.45f; smFb = 0.1f; smWidth = 0.8f;
    }
    bool isSilent() const { return amt < 1.0e-5f; }

    void process (float* l, float* r, int n, bool on, float rate, float depth, float mix, float feedback, float width)
    {
        const float target = on ? 1.0f : 0.0f;
        if (! on && amt < 1.0e-5f) { amt = 0; return; }
        const float k = 1.0f - std::exp (-1.0f / (0.03f * fs));
        for (int i = 0; i < n; ++i)
        {
            amt += k * (target - amt);
            smRate += k * (rate - smRate); smDepth += k * (depth - smDepth); smMix += k * (mix - smMix);
            smFb += k * (feedback - smFb); smWidth += k * (width - smWidth);

            ph += smRate / fs; if (ph >= 1.0f) ph -= 1.0f;
            const float off = 0.5f * smWidth;                   // LFO phase offset between sides (0..180°)
            const float centre = 0.0075f * fs, dep = (0.0005f + 0.0055f * smDepth) * fs;
            const float lA = std::sin (kTwoPi * ph), lB = std::sin (kTwoPi * (ph + 0.25f));
            const float rA = std::sin (kTwoPi * (ph + off)), rB = std::sin (kTwoPi * (ph + off + 0.25f));

            const float inL = l[i], inR = r[i];
            bufL[(size_t) w] = inL + hpL.process (fbL) * smFb;
            bufR[(size_t) w] = inR + hpR.process (fbR) * smFb;
            const float wl = 0.5f * (read (bufL, centre + dep * lA) + read (bufL, centre * 1.37f + dep * lB));
            const float wr = 0.5f * (read (bufR, centre + dep * rA) + read (bufR, centre * 1.37f + dep * rB));
            fbL = wl; fbR = wr;
            if (++w >= size) w = 0;

            const float m = smMix * amt;
            // equal-power dry/wet so loudness does not jump with the mix knob
            const float dg = std::cos (m * kPi * 0.5f), wg = std::sin (m * kPi * 0.5f);
            l[i] = inL * dg + wl * wg;
            r[i] = inR * dg + wr * wg;
        }
    }

private:
    float fs = 48000, ph = 0, fbL = 0, fbR = 0, amt = 0;
    float smRate = 0, smDepth = 0, smMix = 0, smFb = 0, smWidth = 0;
    int size = 1, w = 0;
    std::vector<float> bufL, bufR; OnePoleHP hpL, hpR;

    inline float read (const std::vector<float>& b, float d) const
    {
        d = std::clamp (d, 2.0f, (float) (size - 4));
        float rp = (float) w - d; if (rp < 0) rp += (float) size;
        int i1 = (int) rp; const float t = rp - (float) i1;
        if (i1 >= size) i1 -= size;            // float rounding can land exactly on size
        if (i1 < 0) i1 += size;
        const int i0 = (i1 - 1 + size) % size, i2 = (i1 + 1) % size, i3 = (i1 + 2) % size;
        const float y0 = b[(size_t) i0], y1 = b[(size_t) i1], y2 = b[(size_t) i2], y3 = b[(size_t) i3];
        // 4-point Hermite
        const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * t + c2) * t + c1) * t + y1;
    }
};
} // namespace drz

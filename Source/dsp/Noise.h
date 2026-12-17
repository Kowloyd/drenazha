// DRENAZHA – OSC 4 · NOISE.  Five sources, one generator shared by all voices (it is not pitched,
// so it is not affected by glide).  Each voice takes it through its own filter and VCA.
//
//   0 Puls     : noise bursts on a tempo grid (DAW-synced or free BPM).  A = gate width, B = swing,
//                C = decay.  Every 4th step is accented.
//   1 Glitch   : random digital events.  A = density, B = crush (bit depth / sample-rate),
//                C = probability of stutters (repeats of the last event) vs. new blips.
//   2 Bijeli   : white noise.  A = colour (dark … bright tilt), B = low-pass, C = grain (decimation)
//   3 Rozi     : pink noise (Kellet filter), same A / B / C
//   4 EM polje : mains hum and its harmonics, crackles and a high whine.  A = hum (40-70 Hz and
//                its harmonic content), B = crackle, C = instability (wobble, drift, drop-outs).
#pragma once
#include "DspUtil.h"

namespace drz
{
class NoiseOsc
{
public:
    void setSampleRate (float sr)
    {
        fs = sr;
        rng.seed (0xD1E5Eu);
        for (auto& b : pink) b = 0;
        tilt.reset(); lp.reset(); hp.reset(); crk.reset();
        humPh = 0; whinePh = 0; pulseEnv = 0; glitchLeft = 0; holdCount = 0; held = 0;
        stepIdx = -1; freePpq = 0;
    }

    // fills out[0..n) at the internal rate.  ppq / bpm are the host transport at the start.
    void render (float* out, int n, int src, float A, float B, float C,
                 bool synced, float freeBpm, double stepBeats, double ppq, double bpm, bool playing)
    {
        lp.setCutoff (200.0f * fastExp2 (B * 6.5f), fs);
        const float tiltHz = 300.0f * fastExp2 (A * 5.0f);
        tilt.setCutoff (tiltHz, fs);
        hp.setCutoff (src == 0 ? 400.0f : 30.0f, fs);
        crk.setCutoff (900.0f, fs);
        const double bpmUse = synced ? (bpm > 0 ? bpm : 120.0) : (double) freeBpm;
        const double ppqPerSample = bpmUse / 60.0 / fs;
        double t = (synced && playing) ? ppq : freePpq;

        for (int i = 0; i < n; ++i)
        {
            const float w = rng.bi();
            float y = 0;
            switch (src)
            {
                case 0: // Puls
                {
                    const double pos = t / stepBeats;
                    const long k = (long) std::floor (pos);
                    double frac = pos - (double) k;
                    // swing: odd steps start later
                    const double sw = (k & 1) ? B * 0.5 : 0.0;
                    if (frac >= sw && k != stepIdx)
                    {
                        stepIdx = k;
                        pulseEnv = (k % 4 == 0) ? 1.0f : 0.62f;
                        pulseAge = 0;
                    }
                    const float gateLen = (float) (stepBeats / ppqPerSample) * (0.05f + 0.85f * A);
                    const float decay = 0.005f + C * 0.3f;
                    float g = 0;
                    if (pulseAge < gateLen) g = pulseEnv * std::exp (-(float) pulseAge / (decay * fs));
                    else pulseEnv *= 0.995f;
                    ++pulseAge;
                    y = hp.process (w) * g * 1.4f;
                    (void) frac;
                    break;
                }
                case 1: // Glitch
                {
                    if (glitchLeft <= 0)
                    {
                        const float rate = 1.0f + A * 39.0f;
                        if (rng.uni() < rate / fs)
                        {
                            glitchLeft = (int) (fs * (0.005f + 0.075f * rng.uni()));
                            const bool stutter = rng.uni() < C && lastLen > 0;
                            glitchKind = stutter ? 3 : (int) (rng.uni() * 3.0f);
                            blipInc = (400.0f + 2600.0f * rng.uni()) / fs;
                            glitchPos = 0;
                            if (! stutter) lastLen = std::min (glitchLeft, (int) memSize);
                        }
                    }
                    if (glitchLeft > 0)
                    {
                        --glitchLeft;
                        const float bits = 2.0f + (1.0f - B) * 10.0f;
                        const float q = std::pow (2.0f, bits);
                        const int dec = 1 + (int) (B * 24.0f);
                        switch (glitchKind)
                        {
                            case 0: if (++holdCount >= dec) { holdCount = 0; held = std::round (w * 3.0f * q) / q; } y = held; break;
                            case 1: blipPh += blipInc; blipPh -= std::floor (blipPh); y = blipPh < 0.5f ? 0.8f : -0.8f; break;
                            case 2: y = std::round (std::sin (kTwoPi * blipPh) * q) / q; blipPh += blipInc * 0.25f; blipPh -= std::floor (blipPh); break;
                            default: y = mem[(size_t) (glitchPos % std::max (1, lastLen))]; break;
                        }
                        if (glitchKind != 3 && glitchPos < (int) memSize) mem[(size_t) glitchPos] = y;
                        ++glitchPos;
                        y *= 0.9f;
                    }
                    break;
                }
                case 2: case 3: // Bijeli / Rozi
                {
                    float x = w;
                    if (src == 3)
                    {
                        pink[0] = 0.99886f * pink[0] + w * 0.0555179f; pink[1] = 0.99332f * pink[1] + w * 0.0750759f;
                        pink[2] = 0.96900f * pink[2] + w * 0.1538520f; pink[3] = 0.86650f * pink[3] + w * 0.3104856f;
                        pink[4] = 0.55000f * pink[4] + w * 0.5329522f; pink[5] = -0.7616f * pink[5] - w * 0.0168980f;
                        x = (pink[0] + pink[1] + pink[2] + pink[3] + pink[4] + pink[5] + pink[6] + w * 0.5362f) * 0.22f;
                        pink[6] = w * 0.115926f;
                    }
                    // colour: blend of the low and high part around the tilt frequency
                    const float lo = tilt.process (x), hi = x - lo;
                    x = lo * (1.4f - A) + hi * (0.4f + A);
                    x = lp.process (x);
                    // grain: sample-and-hold decimation
                    const int dec = 1 + (int) (C * C * 40.0f);
                    if (++holdCount >= dec) { holdCount = 0; held = x; }
                    y = held * 1.1f;
                    break;
                }
                default: // EM polje
                {
                    const float hz = 40.0f + 30.0f * A;
                    wob += (rng.bi() * 0.02f - wob) * 0.0005f;
                    const float inst = 1.0f + C * (0.6f * std::sin (kTwoPi * (float) (slowPh += 0.31 / fs)) * std::sin (kTwoPi * (float) (slowPh2 += 1.7 / fs)) + 8.0f * wob);
                    humPh += hz * (1.0f + C * 0.01f * wob * 50.0f) / fs; humPh -= std::floor (humPh);
                    float hum = 0;
                    const int nh = 2 + (int) (A * 11.0f);
                    for (int h = 1; h <= nh; ++h) hum += std::sin (kTwoPi * humPh * (float) h + (float) h) / std::pow ((float) h, 0.9f);
                    hum = fastTanh (hum * 1.2f) * inst;
                    // drop-outs
                    if (dropLeft > 0) { --dropLeft; hum *= 0.15f; }
                    else if (rng.uni() < C * 0.6f / fs) dropLeft = (int) (fs * (0.02f + 0.1f * rng.uni()));
                    float c = 0;
                    if (rng.uni() < (2.0f + 400.0f * B * B) / fs) c = rng.bi() * 3.0f;
                    c = crk.process (c);
                    whinePh += (7800.0f + 400.0f * std::sin (kTwoPi * (float) slowPh * 0.6f)) / fs; whinePh -= std::floor (whinePh);
                    y = hum * 0.35f + c * (0.3f + 0.7f * B) + std::sin (kTwoPi * whinePh) * 0.025f;
                    break;
                }
            }
            out[i] = y;
            t += ppqPerSample;
        }
        if (! (synced && playing)) freePpq = t;
    }

private:
    float fs = 96000;
    Rng rng;
    float pink[7] {};
    OnePoleLP tilt, lp; OnePoleHP hp, crk;
    // puls
    long stepIdx = -1; long pulseAge = 1 << 30; float pulseEnv = 0; double freePpq = 0;
    // glitch
    int glitchLeft = 0, glitchKind = 0, glitchPos = 0, lastLen = 0, holdCount = 0; float held = 0, blipPh = 0, blipInc = 0;
    static constexpr int memSize = 8192; float mem[memSize] {};
    // em
    float humPh = 0, whinePh = 0, wob = 0; double slowPh = 0, slowPh2 = 0; int dropLeft = 0;
};
} // namespace drz

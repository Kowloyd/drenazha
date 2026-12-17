// DRENAZHA – band-limited oscillators (OSC 1-3)
//
// Eight waveforms per oscillator: Sinus, Trougao, Trougao-pila, Pila, Kvadrat, Sirok puls (30 %),
// Uzak puls (10 %) and Sample (one cycle scanned from the sampler buffer, see Voice).
// Steps are band-limited with polyBLEP and corners with polyBLAMP; the output is delayed by one
// sample so corrections can be applied on both sides of a discontinuity.  The whole voice runs
// at 2x oversampling, so the residual aliasing is far below the audible band.
// (The BLEP/BLAMP core is the one proven in SHEMSINT.)
#pragma once
#include "DspUtil.h"

namespace drz
{
enum Wave { W_SINE, W_TRI, W_TRISAW, W_SAW, W_SQUARE, W_WIDE, W_NARROW, W_SAMPLE, W_NUM };

class BlepOsc
{
public:
    void reset (float startPhase = 0.0f) { phase = startPhase; pending = 0; accum = 0; lastOut = 0; }

    // dt = cycles per sample.  Returns the next sample (one-sample latency).
    inline float process (float dt, int wave)
    {
        dt = clampf (dt, 1.0e-7f, 0.45f);
        const Mix m = mixFor (wave);
        const float p0 = phase, p1 = p0 + dt;
        // band-limit corrections for the discontinuities crossed in (p0, p1]
        checkStep (p0, p1, m.pw,        dt, -2.0f * m.pulse);
        checkStep (p0, p1, 1.0f + m.pw, dt, -2.0f * m.pulse);
        checkStep (p0, p1, 1.0f,        dt, -2.0f * m.saw + 2.0f * m.pulse);
        checkCorner (p0, p1, 0.5f,      dt, -8.0f * m.tri * dt);
        checkCorner (p0, p1, 1.5f,      dt, -8.0f * m.tri * dt);
        checkCorner (p0, p1, 1.0f,      dt,  8.0f * m.tri * dt);
        wrapped = p1 >= 1.0f;
        phase = p1 - std::floor (p1);
        const float vNew = naive (phase, m) + accum;
        accum = 0;
        const float out = pending;
        pending = vNew;
        lastOut = out;
        return out;
    }

    float last() const { return lastOut; }
    float getPhase() const { return phase; }
    bool  didWrap() const { return wrapped; }

private:
    struct Mix { float saw = 0, tri = 0, pulse = 0, sine = 0, pw = 0.5f; };
    float phase = 0, pending = 0, accum = 0, lastOut = 0; bool wrapped = false;

    static Mix mixFor (int w)
    {
        Mix m;
        switch (w)
        {
            case W_SINE:   m.sine = 1; break;
            case W_TRI:    m.tri = 1; break;
            case W_TRISAW: m.tri = 0.5f; m.saw = 0.5f; break;
            case W_SAW:    m.saw = 1; break;
            case W_SQUARE: m.pulse = 1; m.pw = 0.5f; break;
            case W_WIDE:   m.pulse = 1; m.pw = 0.30f; break;
            case W_NARROW: m.pulse = 0.9f; m.pw = 0.10f; break;
            default: break;                                   // W_SAMPLE: handled by the voice
        }
        return m;
    }

    static inline float naive (float p, const Mix& m)
    {
        float v = 0;
        if (m.saw != 0)   v += m.saw * (2.0f * p - 1.0f);
        if (m.tri != 0)   v += m.tri * (p < 0.5f ? (-1.0f + 4.0f * p) : (3.0f - 4.0f * p));
        if (m.pulse != 0) v += m.pulse * (p < m.pw ? 1.0f : -1.0f);
        if (m.sine != 0)  v += m.sine * std::sin (kTwoPi * p);
        return v;
    }

    inline void addStep (float d, float h) { pending += 0.5f * h * d * d; accum -= 0.5f * h * (1.0f - d) * (1.0f - d); }
    inline void addCorner (float d, float g)
    {
        const float a = 1.0f - d;
        pending += g * d * d * d * (1.0f / 6.0f);
        accum   += g * a * a * a * (1.0f / 6.0f);
    }
    inline void checkStep (float p0, float p1, float at, float dt, float h)
    { if (h != 0 && p0 < at && p1 >= at) addStep ((p1 - at) / dt, h); }
    inline void checkCorner (float p0, float p1, float at, float dt, float g)
    { if (g != 0 && p0 < at && p1 >= at) addCorner ((p1 - at) / dt, g); }
};
} // namespace drz

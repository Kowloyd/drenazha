// DRENAZHA – one of the eight voices (runs at the 2x oversampled internal rate)
//
//   OSC 1 ─┐
//   OSC 2 ─┼─ mixer (fader + on/off per source) ─ soft rail ─ FILTER ─┬─ VCA ─ pan
//   OSC 3 ─┤   (OSC 3 leaves the audio path in LFO mode)              │
//   SAMPLER┤                                                          │
//   NOISE ─┘ (shared OSC 4 generator, not glided)      FLAZOLETI ─────┘ (pressure)
//
// Glide (time + RANGE ±24 st, Uvijek / Legato) acts on OSC 1-3 and the sampler only.
// Pressure (poly / channel aftertouch or MPE) brings in flageolets: the fundamental fades and a
// pure harmonic from the chosen scale takes over, stepping (Skok) or sliding (Klizanje).
#pragma once
#include "ParamDefs.h"
#include "Oscillators.h"
#include "Filters.h"
#include "Modulators.h"
#include "Sampler.h"

namespace drz
{
struct VoiceContext
{
    const float* p = nullptr;
    float fs = 96000;
    const float* noise = nullptr;           // OSC 4 buffer for this chunk (internal rate)
    const SampleData* sample = nullptr;     // current sampler sound
    float modWheel = 0, bendSemis = 0, chanPressure = 0, cc74 = 0, ribbonSemis = 0;
    float modSource = 0;                    // OSC3-LFO / noise mix (global when OSC 3 is in LFO mode)
    float voiceGain = 0.25f;
    // MPE per-channel expression (index = MIDI channel 0..15)
    bool  mpe = false;
    float chBend[16] {}, chPressure[16] {}, chTimbre[16] {};
};

class Voice
{
public:
    static constexpr int kCtrl = 16;

    void init (int index, float internalFs)
    {
        idx = index; fs = internalFs;
        rng.seed (0xD7E1u + 7919u * (uint32_t) index);
        for (auto& o : osc) o.reset (rng.uni());
        filter.setSampleRate (fs);
        aenv.setSampleRate (fs); fenv.setSampleRate (fs);
        for (int i = 0; i < 3; ++i) { staticDetune[i] = rng.bi(); drift[i] = 0; driftTarget[i] = rng.bi(); }
        cutTol = rng.bi();
        bowLp.setCutoff (1800.0f, fs);
        active = false; gate = false;
    }

    bool isActive() const { return active; }
    bool isGateOn() const { return gate; }
    int  getNote() const { return note; }
    int  getChannel() const { return channel; }
    uint64_t getAge() const { return age; }
    bool isReleasing() const { return active && ! gate; }
    float meterLevel() const { return active ? aenv.value() : 0.0f; }
    float flageoletHarmonic() const { return active ? curHarm : 0.0f; }

    // startPitch: where the pitch starts (glide), glide: true if it should glide there
    void noteOn (int n, int ch, float vel, float startPitch, bool doGlide, float panPos, uint64_t stamp, const VoiceContext& ctx)
    {
        const bool wasActive = active;
        note = n; channel = ch; velocity = vel; age = stamp; gate = true; pan0 = panPos;
        targetPitch = (float) n;
        glideFrom = doGlide ? startPitch : (float) n;
        curPitch = glideFrom;
        glideStart = glideFrom;
        polyPressure = 0;
        aenv.gateOn (true); fenv.gateOn (true);
        if (! wasActive)
        {
            filter.reset(); ctrlCounter = 0;
            samplePos = -1.0;
            harmSmooth = 0; curHarm = 1; flagAmt = 0;
            for (auto& o : osc) o.reset (rng.uni());
        }
        resetSampleLoop = true;
        active = true;
        (void) ctx;
    }

    void noteOff() { gate = false; aenv.gateOff(); fenv.gateOff(); }
    void kill() { active = false; gate = false; aenv.kill(); fenv.kill(); }
    void setPolyPressure (float v) { polyPressure = v; }
    void setPitchDirect (float semis) { targetPitch = semis; }   // ribbon voice

    // render n internal-rate samples, ADDING into outL/outR; noise = shared OSC 4 buffer
    void render (float* outL, float* outR, int n, const VoiceContext& ctx)
    {
        if (! active) return;
        const float* p = ctx.p;
        const int w1 = (int) p[O1_WAVE], w2 = (int) p[O2_WAVE], w3 = (int) p[O3_WAVE];
        const bool o3lfo = p[O3_LFO] > 0.5f;
        const SampleData* smp = ctx.sample;
        const bool hasSample = smp != nullptr && smp->size() > 16;

        for (int i = 0; i < n; ++i)
        {
            if (ctrlCounter <= 0) { controlTick (ctx); ctrlCounter = kCtrl; }
            --ctrlCounter;
            dt[0] += dtInc[0]; dt[1] += dtInc[1]; dt[2] += dtInc[2];
            ampG += ampInc; panL += panLInc; panR += panRInc;

            // ---- OSC 1-3 ----
            float o[3];
            const int waves[3] = { w1, w2, w3 };
            for (int k = 0; k < 3; ++k)
            {
                if (waves[k] == W_SAMPLE)
                {
                    osc[k].process (dt[k], W_SINE);                       // advance the phase
                    o[k] = hasSample ? sampleCycle (*smp, osc[k].getPhase()) : 0.0f;
                }
                else o[k] = osc[k].process (dt[k], waves[k]);
            }

            // ---- SAMPLER (looped playback, pitched with the voice, glided) ----
            float sm = 0;
            if (hasSample && lvlSm > 0.0f) sm = samplePlay (*smp);

            const float nz = ctx.noise ? ctx.noise[i] : 0.0f;
            float mix = o[0] * lvl[0] + o[1] * lvl[1] + (o3lfo ? 0.0f : o[2] * lvl[2]) + sm * lvlSm + nz * lvlNz;
            mix *= (1.0f - 0.85f * flagAmt);                           // pressure fades the fundamental
            mix = railClip (mix * 0.55f, 2.4f);

            float y = filter.process (mix);

            // ---- FLAZOLETI: pure harmonic(s) of the fundamental + bow noise ----
            if (flagAmt > 1.0e-4f)
            {
                fPhase += fDt; fPhase -= std::floor (fPhase);
                const float a = std::sin (kTwoPi * fPhase * hLo), b = std::sin (kTwoPi * fPhase * hHi);
                float f = a + hFrac * (b - a);
                const float bow = bowLp.process (rng.bi()) * fgBow * 2.5f;
                f = f * 0.9f + bow * std::fabs (f);
                y += f * flagAmt * 0.6f;
            }

            const float env = aenv.tick(); fenv.tick();
            const float out = y * env * ampG;
            outL[i] += out * panL;
            outR[i] += out * panR;
            if (! aenv.active()) { active = false; break; }
        }
    }

private:
    int idx = 0, note = 60, channel = 0; float fs = 96000;
    bool active = false, gate = false, resetSampleLoop = true;
    uint64_t age = 0;
    float velocity = 1, pan0 = 0, polyPressure = 0;
    float targetPitch = 60, curPitch = 60, glideFrom = 60, glideStart = 60;
    Rng rng;
    BlepOsc osc[3];
    VoiceFilter filter;
    ADSR aenv, fenv;
    float staticDetune[3] {}, drift[3] {}, driftTarget[3] {}; int driftTimer = 0; float cutTol = 0;
    int ctrlCounter = 0;
    float dt[3] {}, dtInc[3] {}, ampG = 0, ampInc = 0, panL = 0.7f, panR = 0.7f, panLInc = 0, panRInc = 0;
    float lvl[3] {}, lvlSm = 0, lvlNz = 0;
    // sampler playback
    double samplePos = -1.0, sampleRate = 1.0, loopStart = 0, loopLen = 1, xfadeLen = 0; float cycleLen = 100, cycleStart = 0;
    // flageolets
    float fPhase = 0, fDt = 0, hLo = 1, hHi = 2, hFrac = 0, flagAmt = 0, harmSmooth = 0, curHarm = 1, fgBow = 0;
    OnePoleLP bowLp;

    static inline float semisToDt (float semis, float fs) { return 440.0f * fastExp2 ((semis - 69.0f) * (1.0f / 12.0f)) / fs; }

    inline float sampleCycle (const SampleData& s, float ph) const
    {
        return s.read (cycleStart + ph * cycleLen) * 1.6f;
    }

    inline float samplePlay (const SampleData& s)
    {
        if (samplePos < 0.0 || resetSampleLoop) { samplePos = loopStart; resetSampleLoop = false; }
        const double end = loopStart + loopLen;
        float v = s.read (samplePos);
        // crossfade across the loop point: blend with the audio just before the loop start
        if (xfadeLen > 1.0 && samplePos > end - xfadeLen)
        {
            const float t = (float) ((samplePos - (end - xfadeLen)) / xfadeLen);
            const float other = s.read (samplePos - loopLen);
            v = v * std::cos (t * kPi * 0.5f) + other * std::sin (t * kPi * 0.5f);
        }
        samplePos += sampleRate;
        if (samplePos >= end) samplePos -= loopLen;
        return v;
    }

    void controlTick (const VoiceContext& ctx)
    {
        const float* p = ctx.p;
        const float ctrlRate = fs / kCtrl;
        const float analog = p[ANALOG];

        aenv.set (p[A_A], p[A_D], p[A_S], p[A_R]);
        fenv.set (p[F_A], p[F_D], p[F_S], p[F_R]);

        // ---- glide (exponential, reaches the target in ~ the set time) ----
        const float gT = p[GL_TIME];
        if (gT < 0.002f || curPitch == targetPitch) curPitch = targetPitch;
        else
        {
            curPitch += (targetPitch - curPitch) * (1.0f - std::exp (-4.0f / (gT * ctrlRate)));
            if (std::fabs (targetPitch - curPitch) < 0.002f) curPitch = targetPitch;
        }

        // ---- analog drift ----
        if (--driftTimer <= 0) { driftTimer = (int) (ctrlRate * (0.4f + rng.uni() * 1.6f)); for (auto& t : driftTarget) t = rng.bi(); }
        for (int k = 0; k < 3; ++k) drift[k] += (driftTarget[k] - drift[k]) * (2.0f / ctrlRate);

        // ---- expression (MPE per channel or global) ----
        const float perBend = ctx.mpe ? ctx.chBend[channel & 15] : 0.0f;
        const float pressure = std::max (polyPressure, ctx.mpe ? ctx.chPressure[channel & 15] : ctx.chanPressure);
        const float timbre = ctx.mpe ? ctx.chTimbre[channel & 15] : ctx.cc74;

        // ---- modulation (OSC 3 as LFO / noise, scaled by the mod wheel if enabled) ----
        const float depth = p[MOD_WHL] > 0.5f ? ctx.modWheel : 1.0f;
        const float modPitch = ctx.modSource * p[MOD_OSC] * p[MOD_OSC] * 12.0f * depth;
        const float modCut = ctx.modSource * p[MOD_FLT] * 4.0f * depth;

        // ---- pitch ----
        const float common = curPitch + ctx.bendSemis + perBend + ctx.ribbonSemis + p[TUNE] * 0.01f + modPitch;
        float det[3];
        for (int k = 0; k < 3; ++k) det[k] = analog * (0.04f * staticDetune[k] + 0.08f * drift[k]);
        const float s1 = common + p[O1_OCT] * 12 + p[O1_SEMI] + p[O1_FINE] * 0.01f + det[0];
        const float s2 = common + p[O2_OCT] * 12 + p[O2_SEMI] + p[O2_FINE] * 0.01f + det[1];
        const float s3 = common + p[O3_OCT] * 12 + p[O3_SEMI] + p[O3_FINE] * 0.01f + det[2];
        const float tgt[3] = { semisToDt (s1, fs), semisToDt (s2, fs), semisToDt (s3, fs) };
        for (int k = 0; k < 3; ++k) { if (dt[k] == 0) dt[k] = tgt[k]; dtInc[k] = (tgt[k] - dt[k]) / kCtrl; }

        // ---- mixer levels ----
        lvl[0] = p[MX_O1ON] > 0.5f ? p[MX_O1] : 0.0f;
        lvl[1] = p[MX_O2ON] > 0.5f ? p[MX_O2] : 0.0f;
        lvl[2] = p[MX_O3ON] > 0.5f ? p[MX_O3] : 0.0f;
        lvlNz  = p[MX_NZON] > 0.5f ? p[MX_NZ] * 0.8f : 0.0f;
        lvlSm  = p[MX_SMON] > 0.5f ? p[MX_SM] : 0.0f;

        // ---- sampler geometry ----
        if (const SampleData* s = ctx.sample)
        {
            const float rootHz = 440.0f * fastExp2 ((p[SM_ROOT] - 69.0f) / 12.0f);
            const float fHz = 440.0f * fastExp2 ((common - 69.0f) / 12.0f);
            sampleRate = (double) (fHz / rootHz) * (double) s->sampleRate / (double) fs;
            const double N = (double) s->size();
            const double start = clampf (p[SM_START] + p[SM_SCAN] * (1.0f - p[SM_START]), 0.0f, 0.98f) * N;
            loopLen = std::max (256.0, (double) p[SM_LOOP] * (N - start));
            loopStart = start;
            if (loopStart + loopLen > N - 2) loopLen = std::max (64.0, N - 2 - loopStart);
            xfadeLen = std::min ((double) p[SM_XFADE] * loopLen, loopStart);   // needs audio before the loop
            cycleLen = (float) (s->sampleRate / rootHz);
            cycleStart = (float) std::min (start, N - cycleLen - 2.0);
        }

        // ---- filter ----
        static const int typeMap[5] = { 2, 0, 1, 3, 4 };       // Lestvica 24, Diodni 12, SVF 12, Cesalj, Formant
        const float cutOct = std::log2 (std::max (20.0f, p[F_CUT]))
                           + fenv.value() * p[F_ENV] * 7.0f
                           + (curPitch - 60.0f) / 12.0f * p[F_KEY]
                           + modCut + timbre * 3.0f + analog * 0.05f * cutTol;
        filter.set (typeMap[(int) clampf (p[F_TYPE], 0, 4)], 0, fastExp2 (clampf (cutOct, 3.0f, 14.6f)), p[F_RES], p[F_DRIVE], 0.0f);

        // ---- flageolets ----
        flagAmt = 0;
        if (p[FG_ON] > 0.5f)
        {
            static const int scales[5][12] = {
                { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 },   // Prirodni (natural series)
                { 1, 2, 4, 8, 0 },                           // Oktave
                { 1, 3, 6, 12, 0 },                          // Kvinte (fifths)
                { 1, 2, 3, 4, 5, 0 },                        // Gitara: 12th, 7th, 5th, 4th fret
                { 1, 3, 5, 7, 9, 11, 0 } };                  // Neparni (odd)
            const int sIdx = (int) clampf (p[FG_SCALE], 0, 4);
            const int maxH = (int) p[FG_MAX];
            int list[12]; int count = 0;
            for (int k = 0; k < 12 && scales[sIdx][k] > 0; ++k) if (scales[sIdx][k] <= maxH) list[count++] = scales[sIdx][k];
            const float thr = p[FG_THR];
            float x = clampf ((pressure - thr) / std::max (0.05f, 1.0f - thr), 0.0f, 1.0f);
            x = std::pow (x, 1.6f - 1.2f * p[FG_SENS]);
            const float pos = x * (float) (count - 1);
            float idxF;
            if (p[FG_GLIDE] < 0.5f)       // Skok: stepped, with hysteresis so it does not flutter
            {
                float cur = harmSmooth;
                if (pos > cur + 0.65f || pos < cur - 0.65f) cur = std::round (pos);
                harmSmooth = cur; idxF = cur;
            }
            else
            {
                harmSmooth += (pos - harmSmooth) * 0.08f;   // Klizanje: smooth slide between harmonics
                idxF = harmSmooth;
            }
            idxF = clampf (idxF, 0.0f, (float) (count - 1));
            const int i0 = (int) idxF; const int i1 = std::min (count - 1, i0 + 1);
            hLo = (float) list[i0]; hHi = (float) list[i1]; hFrac = idxF - (float) i0;
            curHarm = hLo + hFrac * (hHi - hLo);
            flagAmt = clampf (x * 4.0f, 0.0f, 1.0f) * (curHarm > 1.01f || x > 0 ? 1.0f : 0.0f);
            if (curHarm <= 1.001f) flagAmt *= 0.35f;
            fDt = semisToDt (common + p[O1_OCT] * 12, fs);
            fgBow = p[FG_BOW];
        }

        // ---- VCA ----
        const float velGain = 1.0f - p[A_VEL] * (1.0f - velocity);
        const float g = velGain * ctx.voiceGain;
        ampInc = (g - ampG) / kCtrl;

        const float th = (pan0 + 1.0f) * kPi * 0.25f;
        const float tl = std::cos (th), tr = std::sin (th);
        panLInc = (tl - panL) / kCtrl; panRInc = (tr - panR) / kCtrl;
    }
};
} // namespace drz

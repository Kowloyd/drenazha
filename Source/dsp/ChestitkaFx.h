// DRENAZHA – MASTER EFFECTS: CHESTITKA! granular delay / pitch shifter.
//
// This is the original CHESTITKA! DSP (Source/dsp/chestitka/GranularEngine.h and WetFilters.h are
// byte-identical copies of the files in the CHESTITKA! repository; the pedal itself is untouched
// and keeps working on its own).  This adapter does what CestitkaProcessor::processBlock does
// around the engine: tempo-synced delay, equal-power BLEND, MONO / STEREO, LO / HI CUT on the wet
// signal and an on/off switch with trails (when switched off the engine input fades out and the
// grains still in flight ring out; once they are silent the engine is not processed at all).
#pragma once
#include "chestitka/GranularEngine.h"
#include "chestitka/WetFilters.h"
#include "DspUtil.h"
#include <vector>

namespace drz
{
class ChestitkaFx
{
public:
    struct Params
    {
        bool on = false, sync = false, stereo = true, freeze = false;
        int mode = 1, quant = 1, fbType = 0, division = 8;
        float delayMs = 450, grainMs = 100, density = 14, pitch = 0, mod = 0.5f, feedback = 0.35f,
              toneHz = 7000, loCut = 20, hiCut = 20000, blend = 0.35f, spread = 0.5f;
    };

    static double divisionInQuarters (int i)
    {
        static const double q[] { 0.125, 1.0 / 6.0, 0.25, 1.0 / 3.0, 0.375, 0.5, 2.0 / 3.0,
                                  0.75, 1.0, 4.0 / 3.0, 1.5, 2.0, 3.0, 4.0 };
        return q[std::max (0, std::min (13, i))];
    }

    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        engine.prepare (sr, maxBlock);
        filters.prepare (sr);
        inL.assign ((size_t) maxBlock, 0.0f); inR.assign ((size_t) maxBlock, 0.0f);
        wetL.assign ((size_t) maxBlock, 0.0f); wetR.assign ((size_t) maxBlock, 0.0f);
        k = 1.0f - (float) std::exp (-1.0 / (0.02 * sr));
        onMix = 0; monoMix = 0; dryG = 1; wetG = 0; silentSamples = 1 << 30;
    }

    bool isRunning() const { return onMix > 1.0e-4f || silentSamples < (int) (sr * 0.5); }
    uint32_t grainCount() const { return engine.spawnCount(); }

    // in-place on l / r (n <= maxBlock)
    void process (float* l, float* r, int n, const Params& p, double bpm)
    {
        const float onTarget = p.on ? 1.0f : 0.0f;
        if (! p.on && onMix < 1.0e-4f && silentSamples > (int) (sr * 0.5)) { onMix = 0; return; }

        cestitka::EngineParams ep;
        const double seconds = p.sync ? std::min (divisionInQuarters (p.division) * 60.0 / std::max (20.0, bpm),
                                                  cestitka::GranularEngine::maxDelaySeconds)
                                      : p.delayMs * 0.001;
        ep.delaySamples = seconds * sr;
        ep.grainMs = p.grainMs; ep.densityHz = p.density; ep.pitchSemis = p.pitch; ep.mod = p.mod;
        ep.feedback = p.feedback; ep.toneHz = p.toneHz; ep.spread = p.spread * (p.stereo ? 1.0 : 0.0);
        ep.mode = (cestitka::Mode) p.mode; ep.quantize = (cestitka::Quantize) p.quant;
        ep.fbType = (cestitka::FeedbackType) p.fbType; ep.freeze = p.freeze;
        engine.setParams (ep);

        const float monoTarget = p.stereo ? 0.0f : 1.0f;
        const float dryT = std::cos (p.blend * kPi * 0.5f), wetT = std::sin (p.blend * kPi * 0.5f);

        // input to the engine (fades out when switched off: trails keep ringing)
        float om = onMix, mm = monoMix;
        for (int i = 0; i < n; ++i)
        {
            om += k * (onTarget - om); mm += k * (monoTarget - mm);
            const float mid = 0.5f * (l[i] + r[i]);
            const float a = l[i] + mm * (mid - l[i]), b = r[i] + mm * (mid - r[i]);
            inL[(size_t) i] = a * om; inR[(size_t) i] = b * om;
        }
        engine.process (inL.data(), inR.data(), wetL.data(), wetR.data(), n);
        filters.setCutoffs (p.loCut, p.hiCut);
        filters.process (wetL.data(), wetR.data(), n);

        float peak = 0;
        for (int i = 0; i < n; ++i)
        {
            onMix += k * (onTarget - onMix); monoMix += k * (monoTarget - monoMix);
            dryG += k * (dryT - dryG); wetG += k * (wetT - wetG);
            float wl = wetL[(size_t) i], wr = wetR[(size_t) i];
            const float wm = 0.5f * (wl + wr);
            wl += monoMix * (wm - wl); wr += monoMix * (wm - wr);
            peak = std::max (peak, std::fabs (wl) + std::fabs (wr));
            // dry: the synth at unity when the pedal is off, the blended dry when on
            const float d = 1.0f + onMix * (dryG - 1.0f);
            const float mid = 0.5f * (l[i] + r[i]);
            const float dl = l[i] + onMix * monoMix * (mid - l[i]), dr = r[i] + onMix * monoMix * (mid - r[i]);
            l[i] = dl * d + wl * wetG;
            r[i] = dr * d + wr * wetG;
        }
        if (peak < 1.0e-6f) silentSamples += n; else silentSamples = 0;
    }

private:
    cestitka::GranularEngine engine;
    cestitka::WetFilters filters;
    std::vector<float> inL, inR, wetL, wetR;
    double sr = 48000;
    float k = 0.001f, onMix = 0, monoMix = 0, dryG = 1, wetG = 0;
    int silentSamples = 1 << 30;
};
} // namespace drz

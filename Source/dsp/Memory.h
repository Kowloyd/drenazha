// DRENAZHA – SJECANJE (memory): the instrument records the last 10 s of what it plays and
// feeds grains of that recording back into the sound.  Recording only happens while voices
// sound (so silence does not overwrite the memory) and stops while FREEZE is on.
// The memory can also be cleared or seeded with the current sample ("Usadi sample").
// Everything is pre-allocated in prepare(); nothing allocates on the audio thread.
#pragma once
#include "DspUtil.h"
#include "Sampler.h"
#include <vector>

namespace drz
{
class GrainMemory
{
public:
    static constexpr int kMaxGrains = 48;

    void prepare (float sampleRate)
    {
        fs = sampleRate;
        len = (int) (fs * 10.0f);
        buf.assign ((size_t) len, 0.0f);
        clear();
        rng.seed (0x51E3u);
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); wp = 0; filled = 0; for (auto& g : grains) g.active = false; }

    // copy a sample into the memory (resampled to the memory rate)
    void plant (const SampleData& s)
    {
        clear();
        const double step = s.sampleRate / fs;
        const int n = std::min (len, (int) (s.size() / step));
        for (int i = 0; i < n; ++i) buf[(size_t) i] = s.read (i * step);
        wp = n % len; filled = n;
    }

    float fillLevel() const { return len > 0 ? (float) filled / (float) len : 0.0f; }
    float writePos() const { return len > 0 ? (float) wp / (float) len : 0.0f; }
    // coarse envelope of the memory for the GUI ring (amplitude per bin)
    void overview (float* out, int bins) const
    {
        const int step = std::max (1, len / bins);
        for (int b = 0; b < bins; ++b)
        {
            float m = 0; const int s0 = b * step;
            for (int j = 0; j < step; j += 64) m = std::max (m, std::fabs (buf[(size_t) std::min (len - 1, s0 + j)]));
            out[b] = m;
        }
    }

    // monoIn: what the voices play (recorded); adds grains to outL/outR.
    // When nothing plays the memory keeps whispering and fades out (time constant 1 s, about -40 dB
    // after 4.5 s), so the instrument falls silent on its own; with FREEZE on it keeps playing.
    void process (const float* monoIn, float* outL, float* outR, int n, bool record, bool frozen,
                  float mix, float density, float grainSec)
    {
        if (record)
            for (int i = 0; i < n; ++i)
            {
                buf[(size_t) wp] = monoIn[i];
                if (++wp >= len) wp = 0;
                if (filled < len) ++filled;
            }
        if (mix < 1.0e-4f) { anyActive = false; return; }
        const float minFill = 0.3f * fs;
        const float norm = 0.8f / std::sqrt (std::max (1.0f, density * grainSec)) * mix;
        const float fadeK = std::exp (-1.0f / fs);
        anyActive = false;
        for (int i = 0; i < n; ++i)
        {
            if (record || frozen) life = 1.0f; else life *= fadeK;
            // scheduler
            if (filled > minFill && life > 1.0e-3f)
            {
                nextGrain -= 1.0f;
                if (nextGrain <= 0.0f)
                {
                    spawn (grainSec);
                    nextGrain = fs * (0.5f + rng.uni()) / std::max (0.5f, density);
                }
            }
            float l = 0, r = 0;
            for (auto& g : grains)
            {
                if (! g.active) continue;
                const float ph = (float) g.age / (float) g.length;
                const float w = std::sin (kPi * ph); const float win = w * w;
                double p = g.pos; while (p >= len) p -= len; while (p < 0) p += len;
                const int i0 = (int) p; const float f = (float) (p - i0);
                const float s = buf[(size_t) i0] + f * (buf[(size_t) ((i0 + 1) % len)] - buf[(size_t) i0]);
                const float v = s * win * norm * life;
                l += v * g.gl; r += v * g.gr;
                g.pos += g.rate;
                if (++g.age >= g.length) g.active = false;
                anyActive = true;
            }
            outL[i] += l; outR[i] += r;
        }
    }
    bool isActive() const { return anyActive; }

private:
    struct Grain { bool active = false; double pos = 0, rate = 1; int age = 0, length = 1; float gl = 0.7f, gr = 0.7f; };
    float fs = 96000; int len = 1, wp = 0, filled = 0; float nextGrain = 0, life = 0; bool anyActive = false;
    std::vector<float> buf;
    Grain grains[kMaxGrains];
    Rng rng;

    void spawn (float grainSec)
    {
        for (auto& g : grains)
        {
            if (g.active) continue;
            static const double rates[] = { 1.0, 1.0, 0.5, 2.0, 1.5 };
            g.rate = rates[rng.next() % 5];
            g.length = std::max (64, (int) (grainSec * (0.7f + 0.6f * rng.uni()) * fs));
            const double need = g.length * g.rate;
            // read from the last 8 s (or what exists), never across the write head
            const double span = std::min ((double) filled, 8.0 * fs) - need - 0.05 * fs;
            if (span <= 0) return;
            const double back = need + 0.05 * fs + rng.uni() * span;
            g.pos = wp - back; while (g.pos < 0) g.pos += len;
            const float pan = rng.bi() * 0.8f, th = (pan + 1.0f) * kPi * 0.25f;
            g.gl = std::cos (th); g.gr = std::sin (th);
            g.age = 0; g.active = true;
            return;
        }
    }
};
} // namespace drz

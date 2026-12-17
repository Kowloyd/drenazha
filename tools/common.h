// DRENAZHA – shared helpers for the offline tools (engine rig, WAV writer, analysis)
#pragma once
#include "dsp/SynthEngine.h"
#include "Presets.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <cmath>
#include <fstream>

namespace tool
{
using namespace drz;

struct Rig
{
    SynthEngine e; double sr; int block;
    std::vector<MidiMsg> in, out; std::vector<float> L, R, recL, recR;
    double bpm = 120, ppq = 0; bool playing = false;
    explicit Rig (double sr_ = 48000, int block_ = 256) : sr (sr_), block (block_) { L.resize ((size_t) block); R.resize ((size_t) block); }
    void prep() { e.prepare (sr, block); }
    void preset (int i) { float v[NUM_PARAMS]; applyFactoryPreset (i, v); for (int k = 0; k < NUM_PARAMS; ++k) if (! isGlobalParam (k)) e.params[k] = v[k]; }
    void msg (int off, int b0, int b1, int b2) { in.push_back ({ off, (uint8_t) b0, (uint8_t) b1, (uint8_t) b2 }); }
    std::vector<MidiMsg> run (double seconds, bool record = true)
    {
        std::vector<MidiMsg> all;
        const int blocks = (int) std::ceil (seconds * sr / block);
        for (int b = 0; b < blocks; ++b)
        {
            e.setTransport (bpm, ppq, playing); out.clear();
            e.process (L.data(), R.data(), block, in, out);
            for (auto m : out) all.push_back (m);
            in.clear();
            ppq += block / sr * bpm / 60.0;          // the host clock always runs (transport "playing" decides sync)
            if (record) { recL.insert (recL.end(), L.begin(), L.end()); recR.insert (recR.end(), R.begin(), R.end()); }
        }
        return all;
    }
    double peak (size_t from = 0) const { double p = 0; for (size_t i = from; i < recL.size(); ++i) p = std::max (p, (double) std::max (std::fabs (recL[i]), std::fabs (recR[i]))); return p; }
    double rms (size_t from = 0, size_t to = 0) const
    {
        if (to == 0 || to > recL.size()) to = recL.size();
        double s = 0; size_t n = 0; for (size_t i = from; i < to; ++i) { s += recL[i] * recL[i] + recR[i] * recR[i]; n += 2; }
        return n ? std::sqrt (s / n) : 0.0;
    }
    bool finite() const { for (size_t i = 0; i < recL.size(); ++i) if (! std::isfinite (recL[i]) || ! std::isfinite (recR[i])) return false; return true; }
};

// chord used by the calibration and the preset tests
inline void playChord (Rig& r, int vel = 100, double hold = 2.5, double tail = 2.0)
{
    for (int n : { 48, 55, 60, 64 }) r.msg (0, 0x90, n, vel);
    r.run (hold);
    for (int n : { 48, 55, 60, 64 }) r.msg (0, 0x80, n, 0);
    r.run (tail);
}

// crude timbre fingerprint: energy in 10 log-spaced bands (one-pole band splits) + envelope shape
inline std::vector<double> fingerprint (const std::vector<float>& x, double sr)
{
    std::vector<double> f;
    const double edges[] = { 60, 120, 250, 500, 1000, 2000, 4000, 8000, 16000 };
    double prev = 0;
    std::vector<double> lowE;
    for (double e : edges)
    {
        const double a = 1.0 - std::exp (-2.0 * 3.14159265358979323846 * e / sr);
        double z = 0, s = 0; for (float v : x) { z += a * (v - z); s += z * z; }
        lowE.push_back (s);
    }
    double tot = 0; for (float v : x) tot += (double) v * v;
    for (size_t i = 0; i < lowE.size(); ++i) { f.push_back (std::log10 (1e-9 + (lowE[i] - prev) / (tot + 1e-12))); prev = lowE[i]; }
    f.push_back (std::log10 (1e-9 + (tot - prev) / (tot + 1e-12)));
    // envelope: rms in 8 segments
    const size_t seg = x.size() / 8;
    for (int s = 0; s < 8; ++s) { double e = 0; for (size_t i = s * seg; i < (s + 1) * seg; ++i) e += (double) x[i] * x[i]; f.push_back (std::log10 (1e-9 + e / (tot + 1e-12)) * 0.5); }
    return f;
}

// 24-bit PCM WAV
inline bool writeWav24 (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    std::ofstream o (path, std::ios::binary); if (! o) return false;
    const uint32_t n = (uint32_t) L.size(), dataBytes = n * 2 * 3;
    auto w32 = [&] (uint32_t v) { o.write ((const char*) &v, 4); }; auto w16 = [&] (uint16_t v) { o.write ((const char*) &v, 2); };
    o.write ("RIFF", 4); w32 (36 + dataBytes); o.write ("WAVEfmt ", 8); w32 (16); w16 (1); w16 (2); w32 ((uint32_t) sr); w32 ((uint32_t) sr * 6); w16 (6); w16 (24);
    o.write ("data", 4); w32 (dataBytes);
    for (uint32_t i = 0; i < n; ++i)
        for (float s : { L[i], R[i] })
        {
            // TPDF dither at 24-bit
            static uint32_t rs = 22222; rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; const double d1 = (rs >> 8) / 16777216.0;
            rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; const double d2 = (rs >> 8) / 16777216.0;
            double v = (double) s * 8388607.0 + (d1 - d2);
            int32_t q = (int32_t) std::lround (std::max (-8388608.0, std::min (8388607.0, v)));
            const char b[3] = { (char) (q & 0xFF), (char) ((q >> 8) & 0xFF), (char) ((q >> 16) & 0xFF) };
            o.write (b, 3);
        }
    return true;
}
} // namespace tool

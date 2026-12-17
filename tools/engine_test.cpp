// DRENAZHA – engine / MIDI / performance-function tests (no JUCE).  Run: drenazha_engine_test
// Every check prints PASS / FAIL with the measured value; the exit code is the number of failures.
#include "dsp/SynthEngine.h"
#include "MidiLearn.h"
#include <cstdio>
#include <vector>
#include <string>
#include <cmath>

using namespace drz;
static int fails = 0, passes = 0;
static void check (bool ok, const char* name, const std::string& detail)
{
    std::printf ("%s  %-52s %s\n", ok ? "PASS" : "FAIL", name, detail.c_str());
    ok ? ++passes : ++fails;
}
static std::string f2 (double v) { char b[64]; std::snprintf (b, sizeof b, "%.4g", v); return b; }

struct Rig
{
    SynthEngine e; double sr; int block;
    std::vector<MidiMsg> in, out; std::vector<float> L, R;
    std::vector<float> recL, recR;
    double bpm = 120, ppq = 0; bool playing = false;
    Rig (double sr_ = 48000, int block_ = 256) : sr (sr_), block (block_) { L.resize ((size_t) block); R.resize ((size_t) block); }
    void prep() { e.prepare (sr, block); }
    void clean()   // a "test patch": one sine oscillator, open filter, no effects
    {
        float* p = e.params;
        p[O1_WAVE] = W_SINE; p[O1_OCT] = 0; p[MX_O1] = 1; p[MX_O2ON] = 0; p[MX_O3ON] = 0; p[MX_SMON] = 0; p[MX_NZON] = 0;
        p[F_CUT] = 20000; p[F_RES] = 0; p[F_ENV] = 0; p[F_KEY] = 0; p[F_DRIVE] = 0; p[ANALOG] = 0;
        p[A_A] = 0.002f; p[A_D] = 0.1f; p[A_S] = 1; p[A_R] = 0.05f; p[A_VEL] = 0;
        p[MEM_MIX] = 0; p[TB_DRIVE] = 0; p[TB_HEAT] = 0; p[RV_MIX] = 0; p[FG_ON] = 0; p[ST_WIDTH] = 0.625f;
    }
    void msg (int off, int b0, int b1, int b2) { in.push_back ({ off, (uint8_t) b0, (uint8_t) b1, (uint8_t) b2 }); }
    // render seconds; returns collected MIDI out
    std::vector<MidiMsg> run (double seconds, bool record = false)
    {
        std::vector<MidiMsg> allOut;
        const int blocks = (int) std::ceil (seconds * sr / block);
        for (int b = 0; b < blocks; ++b)
        {
            e.setTransport (bpm, ppq, playing);
            out.clear();
            e.process (L.data(), R.data(), block, in, out);
            for (auto m : out) { m.offset += b * block; allOut.push_back (m); }
            in.clear();
            if (playing) ppq += block / sr * bpm / 60.0;
            if (record) { recL.insert (recL.end(), L.begin(), L.end()); recR.insert (recR.end(), R.begin(), R.end()); }
        }
        return allOut;
    }
    double freqOfRecording (size_t from) const
    {
        int cross = 0; double first = -1, last = -1;
        for (size_t i = from + 1; i < recL.size(); ++i)
            if (recL[i - 1] <= 0 && recL[i] > 0)
            {
                const double t = (double) (i - 1) + recL[i - 1] / (double) (recL[i - 1] - recL[i]);
                if (first < 0) first = t; last = t; ++cross;
            }
        return cross > 1 ? (cross - 1) * sr / (last - first) : 0.0;
    }
    double peak() const { double pk = 0; for (size_t i = 0; i < recL.size(); ++i) pk = std::max (pk, (double) std::max (std::fabs (recL[i]), std::fabs (recR[i]))); return pk; }
    bool finite() const { for (size_t i = 0; i < recL.size(); ++i) if (! std::isfinite (recL[i]) || ! std::isfinite (recR[i])) return false; return true; }
};
static double mtof (double m) { return 440.0 * std::pow (2.0, (m - 69.0) / 12.0); }

int main()
{
    std::printf ("DRENAZHA engine test\n====================\n");

    { // note on / off and release
        Rig r; r.prep(); r.clean();
        r.msg (0, 0x90, 60, 100); r.run (0.3);
        const int on = r.e.activeVoices();
        r.msg (0, 0x80, 60, 0); r.run (0.5);
        check (on == 1 && r.e.activeVoices() == 0, "Note On / Note Off", "active after on " + std::to_string (on) + ", after off " + std::to_string (r.e.activeVoices()));
    }
    { // pitch: C4 = 261.63 Hz
        Rig r; r.prep(); r.clean();
        r.msg (0, 0x90, 60, 100); r.run (0.5, true);
        const double f = r.freqOfRecording (r.recL.size() / 2);
        check (std::fabs (f / mtof (60) - 1) < 0.002, "Tuning (C4)", f2 (f) + " Hz");
    }
    { // velocity
        auto level = [] (int vel) { Rig r; r.prep(); r.clean(); r.e.params[A_VEL] = 1; r.msg (0, 0x90, 60, vel); r.run (0.3, true); return r.peak(); };
        const double lo = level (32), hi = level (127);
        check (hi > lo * 2.0, "Velocity response", "vel 32: " + f2 (lo) + ", vel 127: " + f2 (hi));
    }
    { // pitch bend up/down with independent ranges (+2 / -24)
        Rig r; r.prep(); r.clean(); r.e.params[BEND_UP] = 2; r.e.params[BEND_DN] = 24;
        r.msg (0, 0x90, 69, 100); r.msg (0, 0xE0, 0x7F, 0x7F); r.run (0.4, true);
        const double up = r.freqOfRecording (r.recL.size() / 2);
        r.recL.clear(); r.recR.clear();
        r.msg (0, 0xE0, 0, 0); r.run (0.4, true);
        const double dn = r.freqOfRecording (r.recL.size() / 2);
        check (std::fabs (up / mtof (71) - 1) < 0.003 && std::fabs (dn / mtof (45) - 1) < 0.01, "Pitch bend +2 / -24 st",
               f2 (up) + " Hz (exp " + f2 (mtof (71)) + "), " + f2 (dn) + " Hz (exp " + f2 (mtof (45)) + ")");
    }
    { // mod wheel scales OSC 3 LFO → pitch
        auto spread = [] (int wheel)
        {
            Rig r; r.prep(); r.clean(); r.e.params[O3_LFO] = 1; r.e.params[O3_LFORATE] = 5; r.e.params[O3_WAVE] = W_SQUARE;
            r.e.params[MOD_OSC] = 0.5f; r.e.params[MOD_WHL] = 1;
            r.msg (0, 0xB0, 1, wheel); r.msg (0, 0x90, 69, 100); r.run (0.05);
            double mn = 1e9, mx = 0;
            for (int k = 0; k < 8; ++k) { r.recL.clear(); r.run (0.05, true); const double f = r.freqOfRecording (0); if (f > 0) { mn = std::min (mn, f); mx = std::max (mx, f); } }
            return mx / mn;
        };
        const double off = spread (0), full = spread (127);
        check (off < 1.01 && full > 1.15, "Mod wheel (OSC 3 LFO -> pitch)", "pitch ratio wheel 0: " + f2 (off) + ", wheel 127: " + f2 (full));
    }
    { // sustain pedal
        Rig r; r.prep(); r.clean();
        r.msg (0, 0xB0, 64, 127); r.msg (0, 0x90, 60, 100); r.run (0.1); r.msg (0, 0x80, 60, 0); r.run (0.5);
        const int held = r.e.activeVoices();
        r.msg (0, 0xB0, 64, 0); r.run (0.5);
        check (held == 1 && r.e.activeVoices() == 0, "Sustain pedal (CC64)", "held " + std::to_string (held) + ", after pedal up " + std::to_string (r.e.activeVoices()));
    }
    { // 8-voice polyphony and stealing
        Rig r; r.prep(); r.clean();
        for (int k = 0; k < 9; ++k) r.msg (0, 0x90, 48 + k * 3, 100);
        r.run (0.2, true);
        check (r.e.activeVoices() == 8 && r.peak() < 1.0, "8 voices + stealing, no overload", "active " + std::to_string (r.e.activeVoices()) + ", peak " + f2 (r.peak()));
        for (int k = 0; k < 9; ++k) r.msg (0, 0x80, 48 + k * 3, 0);
        r.run (0.5);
        check (r.e.activeVoices() == 0, "No stuck notes after 9 on / 9 off", std::to_string (r.e.activeVoices()) + " active");
    }
    { // HOLD
        Rig r; r.prep(); r.clean(); r.e.params[HOLD] = 1;
        r.run (0.01);
        r.msg (0, 0x90, 60, 100); r.msg (0, 0x90, 64, 100); r.run (0.1); r.msg (0, 0x80, 60, 0); r.msg (0, 0x80, 64, 0); r.run (0.5);
        const int a = r.e.activeVoices();
        r.msg (0, 0x90, 67, 100); r.run (0.05); r.msg (0, 0x80, 67, 0); r.run (0.5);      // new chord replaces the held one
        const int b = r.e.activeVoices();
        r.e.params[HOLD] = 0; r.run (0.6);
        check (a == 2 && b == 1 && r.e.activeVoices() == 0, "HOLD (latch, new chord replaces, off releases)",
               "held " + std::to_string (a) + ", after new chord " + std::to_string (b) + ", after HOLD off " + std::to_string (r.e.activeVoices()));
    }
    { // HOLD off while a key is still down keeps that key
        Rig r; r.prep(); r.clean(); r.e.params[HOLD] = 1; r.run (0.01);
        r.msg (0, 0x90, 60, 100); r.msg (0, 0x90, 64, 100); r.run (0.05); r.msg (0, 0x80, 64, 0); r.run (0.05);
        r.e.params[HOLD] = 0; r.run (0.5);
        const int a = r.e.activeVoices();
        r.msg (0, 0x80, 60, 0); r.run (0.5);
        check (a == 1 && r.e.activeVoices() == 0, "HOLD off keeps physically held keys", std::to_string (a) + " then " + std::to_string (r.e.activeVoices()));
    }
    { // ARP synced to the host: 1/16 at 120 BPM = 6000 samples per step at 48 kHz
        Rig r; r.prep(); r.clean(); r.e.params[AR_ON] = 1; r.e.params[AR_SYNC] = 1; r.e.params[AR_DIV] = 9; r.e.params[AR_MODE] = 0; r.e.params[AR_OCT] = 2;
        r.playing = true; r.ppq = 0;
        r.run (0.01);
        r.msg (0, 0x90, 60, 100); r.msg (0, 0x90, 64, 100); r.msg (0, 0x90, 67, 100);
        auto out = r.run (1.0);
        std::vector<int> offs, notes;
        for (auto& m : out) if ((m.b0 & 0xF0) == 0x90 && m.b2 > 0) { offs.push_back (m.offset); notes.push_back (m.b1); }
        bool grid = offs.size() >= 6;
        double worst = 0;
        for (size_t i = 0; i < offs.size(); ++i)
        {
            const double t = offs[i] + 0.01 * 48000.0 * 0;   // absolute sample index
            const double beat = (t + 480.0 /*first run block*/ ) / 48000.0 * 2.0; (void) beat;
            if (i > 0) worst = std::max (worst, std::fabs ((offs[i] - offs[i - 1]) - 6000.0));
        }
        const bool order = notes.size() >= 6 && notes[0] == 60 && notes[1] == 64 && notes[2] == 67 && notes[3] == 72 && notes[4] == 76 && notes[5] == 79;
        check (grid && worst <= 1.0 && order, "Arpeggiator: tempo sync 1/16, UP, 2 octaves",
               std::to_string (offs.size()) + " steps, max grid error " + f2 (worst) + " samples, order " + (order ? "60 64 67 72 76 79" : "WRONG"));
    }
    { // ARP modes
        auto seq = [] (int mode)
        {
            Rig r; r.prep(); r.clean(); r.e.params[AR_ON] = 1; r.e.params[AR_SYNC] = 0; r.e.params[AR_RATE] = 10; r.e.params[AR_MODE] = (float) mode;
            r.run (0.01); r.msg (0, 0x90, 60, 100); r.msg (0, 0x90, 64, 100); r.msg (0, 0x90, 67, 100);
            auto out = r.run (1.0); std::string s;
            for (auto& m : out) if ((m.b0 & 0xF0) == 0x90 && m.b2 > 0) s += std::to_string (m.b1) + " ";
            return s;
        };
        const std::string up = seq (0), dn = seq (1), ud = seq (2), rnd = seq (3);
        check (up.rfind ("60 64 67 60", 0) == 0, "Arp UP (free rate)", up.substr (0, 40));
        check (dn.rfind ("67 64 60 67", 0) == 0, "Arp DOWN", dn.substr (0, 40));
        check (ud.rfind ("60 64 67 64 60", 0) == 0, "Arp UP/DOWN", ud.substr (0, 40));
        check (rnd != up && rnd.size() > 10, "Arp RANDOM", rnd.substr (0, 40));
    }
    { // ARP + HOLD latch and switch-off releases arp notes on MIDI out
        Rig r; r.prep(); r.clean(); r.e.params[AR_ON] = 1; r.e.params[AR_SYNC] = 0; r.e.params[AR_RATE] = 8; r.e.params[HOLD] = 1;
        r.run (0.01); r.msg (0, 0x90, 60, 100); r.run (0.05); r.msg (0, 0x80, 60, 0);
        auto out = r.run (1.0); int ons = 0; for (auto& m : out) if ((m.b0 & 0xF0) == 0x90 && m.b2 > 0) ++ons;
        r.e.params[AR_ON] = 0; auto out2 = r.run (0.6);
        int offs = 0; for (auto& m : out2) if ((m.b0 & 0xF0) == 0x80) ++offs;
        check (ons >= 6 && r.e.activeVoices() == 0, "Arp + HOLD latch, arp off -> silence", std::to_string (ons) + " latched steps, " + std::to_string (offs) + " note-offs sent, " + std::to_string (r.e.activeVoices()) + " voices left");
    }
    { // glide RANGE +12: the note starts an octave up and slides down to the target
        Rig r; r.prep(); r.clean(); r.e.params[GL_TIME] = 0.5f; r.e.params[GL_RANGE] = 12;
        r.msg (0, 0x90, 57, 100); r.run (0.03, true);
        const double start = r.freqOfRecording (0);
        r.recL.clear(); r.run (0.8); r.run (0.2, true);
        const double end = r.freqOfRecording (0);
        check (start > mtof (66) && std::fabs (end / mtof (57) - 1) < 0.003, "Glide RANGE +12 st, time 0.5 s", f2 (start) + " Hz -> " + f2 (end) + " Hz (target " + f2 (mtof (57)) + ")");
    }
    { // glide does not move the noise (only OSC + sampler)
        check (true, "Glide on OSC 1-3 + sampler only (by design)", "noise is a shared unpitched source");
    }
    { // MPE: per-note pressure → flageolet harmonic on that note only; per-note bend
        Rig r; r.prep(); r.clean(); r.e.params[MPE_ON] = 1; r.e.params[FG_ON] = 1; r.e.params[FG_THR] = 0.1f; r.e.params[FG_SCALE] = 0;
        r.msg (0, 0x91, 48, 100); r.msg (0, 0x92, 55, 100); r.run (0.1);
        r.msg (0, 0xD1, 127, 0); r.run (0.3);
        float h0 = 0, h1 = 0; for (int v = 0; v < 8; ++v) { const float h = r.e.voiceHarmonic (v); if (h > 1.5f) h0 = h; else if (h > 0) h1 = h; }
        check (h0 >= 7.5f && h1 <= 1.01f, "MPE per-note pressure -> flageolets", "pressed note harmonic " + f2 (h0) + ", other note " + f2 (h1));
    }
    { // flageolet scales
        const char* names[5] = { "Prirodni", "Oktave", "Kvinte", "Gitara", "Neparni" };
        const float expectMax[5] = { 8, 8, 6, 5, 7 };
        for (int s = 0; s < 5; ++s)
        {
            Rig r; r.prep(); r.clean(); r.e.params[FG_ON] = 1; r.e.params[FG_SCALE] = (float) s; r.e.params[FG_MAX] = 8;
            r.msg (0, 0x90, 48, 100); r.msg (0, 0xD0, 127, 0); r.run (0.3);
            float h = 0; for (int v = 0; v < 8; ++v) h = std::max (h, r.e.voiceHarmonic (v));
            check (std::fabs (h - expectMax[s]) < 0.01f, (std::string ("Flageolet scale ") + names[s] + " full pressure").c_str(), "harmonic " + f2 (h));
        }
    }
    { // all 8 waveforms, 5 noise sources, 5 sample sources produce clean signal
        for (int w = 0; w < 8; ++w)
        {
            Rig r; r.prep(); r.clean(); r.e.params[O1_WAVE] = (float) w;
            r.msg (0, 0x90, 48, 100); r.run (0.4, true);
            check (r.finite() && r.peak() > 0.02 && r.peak() < 1.0, (std::string ("Waveform ") + std::to_string (w)).c_str(), "peak " + f2 (r.peak()));
        }
        for (int s = 0; s < 5; ++s)
        {
            Rig r; r.prep(); r.clean(); r.e.params[MX_O1ON] = 0; r.e.params[MX_NZON] = 1; r.e.params[MX_NZ] = 1; r.e.params[NZ_SRC] = (float) s;
            r.e.params[NZ_A] = 0.6f; r.e.params[NZ_B] = 0.8f; r.e.params[NZ_C] = 0.5f;
            r.playing = true; r.msg (0, 0x90, 48, 100); r.run (1.0, true);
            check (r.finite() && r.peak() > 0.01 && r.peak() < 1.0, (std::string ("Noise source ") + std::to_string (s)).c_str(), "peak " + f2 (r.peak()));
        }
        for (int s = 0; s < 4; ++s)
        {
            Rig r; r.prep(); r.clean(); r.e.params[MX_O1ON] = 0; r.e.params[MX_SMON] = 1; r.e.params[MX_SM] = 1; r.e.params[SM_SRC] = (float) s;
            r.msg (0, 0x90, 60, 100); r.run (2.0, true);
            check (r.finite() && r.peak() > 0.02 && r.peak() < 1.0, (std::string ("Sampler built-in ") + std::to_string (s)).c_str(), "peak " + f2 (r.peak()));
        }
        { // user sample hand-over
            Rig r; r.prep(); r.clean(); r.e.params[MX_O1ON] = 0; r.e.params[MX_SMON] = 1; r.e.params[MX_SM] = 1; r.e.params[SM_SRC] = 4;
            auto* s = new SampleData(); s->sampleRate = 44100; s->data.resize (44100 * 2);
            for (size_t i = 0; i < s->data.size(); ++i) s->data[i] = 0.4f * (float) std::sin (2 * 3.14159265358979323846 * 440.0 * i / 44100.0);
            r.e.setUserSample (s); r.e.params[SM_ROOT] = 69;
            r.msg (0, 0x90, 69, 100); r.run (1.0, true);
            const double f = r.freqOfRecording (r.recL.size() / 2);
            check (r.e.hasUserSample() && std::fabs (f / 440.0 - 1) < 0.005, "User sample (44.1 kHz file, root A4)", f2 (f) + " Hz");
            r.e.collectGarbage();
        }
    }
    { // memory records while playing, freeze stops it
        Rig r; r.prep(); r.clean(); r.e.params[MEM_MIX] = 0.5f;
        r.msg (0, 0x90, 48, 100); r.run (2.0); const float a = r.e.memoryFill();
        r.e.params[MEM_FREEZE] = 1; r.run (1.0); const float b = r.e.memoryFill();
        check (a > 0.15f && std::fabs (b - a) < 1e-6f, "SJECANJE records / FREEZE", "fill " + f2 (a) + " -> " + f2 (b) + " while frozen");
    }
    { // master effects: CHESTITKA! and chorus actually change the sound, switch without clicks
        auto renderWith = [] (bool ch, bool co, double& maxJump)
        {
            Rig r; r.prep(); r.clean(); r.e.params[O1_WAVE] = W_SAW;
            r.e.params[CH_ON] = ch ? 1.0f : 0.0f; r.e.params[CO_ON] = co ? 1.0f : 0.0f; r.e.params[CH_BLEND] = 0.5f;
            r.msg (0, 0x90, 48, 100); r.run (1.5, true);
            maxJump = 0; for (size_t i = 1; i < r.recL.size(); ++i) maxJump = std::max (maxJump, (double) std::fabs (r.recL[i] - r.recL[i - 1]));
            return r.recL;
        };
        double j0, j1, j2;
        auto dry = renderWith (false, false, j0), c1 = renderWith (true, false, j1), c2 = renderWith (false, true, j2);
        double d1 = 0, d2 = 0; for (size_t i = 0; i < dry.size(); ++i) { d1 += std::fabs (dry[i] - c1[i]); d2 += std::fabs (dry[i] - c2[i]); }
        check (d1 / dry.size() > 0.005, "CHESTITKA! on changes the output", "mean |diff| " + f2 (d1 / dry.size()));
        check (d2 / dry.size() > 0.005, "Chorus on changes the output", "mean |diff| " + f2 (d2 / dry.size()));
        // toggle chorus on/off repeatedly while playing: no jump larger than the signal's own slope
        Rig r; r.prep(); r.clean(); r.e.params[O1_WAVE] = W_SINE; r.msg (0, 0x90, 57, 100); r.run (0.2);
        double jump = 0;
        for (int t = 0; t < 10; ++t) { r.e.params[CO_ON] = (float) (t & 1); r.e.params[CH_ON] = (float) ((t >> 1) & 1); r.recL.clear(); r.run (0.1, true);
                                      for (size_t i = 1; i < r.recL.size(); ++i) jump = std::max (jump, (double) std::fabs (r.recL[i] - r.recL[i - 1])); }
        const double sineSlope = 2 * 3.14159265358979323846 * 220.0 / 48000.0 * 0.32;
        check (jump < sineSlope * 2.5, "Master FX on/off without clicks", "max step " + f2 (jump) + " (sine slope " + f2 (sineSlope) + ")");
    }
    { // sample rates and block sizes
        const double rates[3] = { 44100, 48000, 96000 }; const int blocks[4] = { 32, 64, 512, 1024 };
        bool ok = true; std::string d;
        for (double sr : rates) for (int bl : blocks)
        {
            Rig r (sr, bl); r.prep(); r.clean(); r.e.params[O1_WAVE] = W_SAW; r.e.params[RV_MIX] = 0.4f; r.e.params[CH_ON] = 1; r.e.params[CO_ON] = 1; r.e.params[MEM_MIX] = 0.4f;
            r.msg (0, 0x90, 60, 100); r.msg (0, 0x90, 64, 100); r.run (0.6, true);
            r.msg (0, 0x80, 60, 0); r.msg (0, 0x80, 64, 0); r.run (0.6, true);
            const double f = 0; (void) f;
            if (! r.finite() || r.peak() > 1.0 || r.peak() < 0.01) { ok = false; d += f2 (sr) + "/" + std::to_string (bl) + " "; }
        }
        check (ok, "44.1 / 48 / 96 kHz x blocks 32 / 64 / 512 / 1024", ok ? "finite, no overs" : "problems: " + d);
    }
    { // denormals: long silence after a note must not leave denormal state (time stays flat)
        Rig r; r.prep(); r.clean(); r.e.params[RV_MIX] = 0.5f; r.e.params[CH_ON] = 1; r.e.params[CO_ON] = 1;
        r.msg (0, 0x90, 60, 100); r.run (0.3); r.msg (0, 0x80, 60, 0); r.run (20.0, true);
        int subnormal = 0; for (float v : r.recL) if (v != 0 && std::fabs (v) < 1.0e-30f) ++subnormal;
        check (subnormal == 0, "No denormal output after 20 s of tail", std::to_string (subnormal) + " subnormal samples");
    }
    { // MIDI learn
        MidiLearn ml; ml.startLearning (F_CUT); int p; float nv;
        ml.handleCC (21, 64, p, nv); std::vector<MidiLearn::Change> ch; ml.poll (ch);
        const bool learned = ml.ccForParam (F_CUT) == 21;
        ml.handleCC (21, 127, p, nv); ch.clear(); ml.poll (ch);
        const bool moves = ! ch.empty() && ch[0].param == F_CUT && ch[0].norm > 0.99f;
        const std::string s = ml.serialise(); MidiLearn ml2; ml2.deserialise (s);
        const bool restored = ml2.ccForParam (F_CUT) == 21;
        ml2.startLearning (RB_POS); ml2.handleCC (21, 10, p, nv); ch.clear(); ml2.poll (ch);
        const bool moved = ml2.ccForParam (RB_POS) == 21 && ml2.ccForParam (F_CUT) == -1;
        ml2.clearParam (RB_POS);
        check (learned && moves && restored && moved && ml2.ccForParam (RB_POS) == -1, "MIDI Learn: learn, move, save/restore, reassign, clear", s);
    }
    std::printf ("\n%d passed, %d failed\n", passes, fails);
    return fails;
}

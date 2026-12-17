// DRENAZHA – offline demo renderer.  Every sound here is produced by the plugin's own engine
// (Source/dsp/SynthEngine.h, the same code the VST3 / AU / Standalone run) playing factory presets
// from MIDI written in this file.  Several instances are mixed where a piece layers two sounds,
// exactly as two plugin instances would be in a DAW.  Output: 24-bit / 48 kHz stereo WAV.
//   drenazha_render_demos <output folder>
#include "common.h"
#include <functional>
#include <map>
using namespace tool;

static constexpr double SR = 48000; static constexpr int BL = 256;

struct Inst
{
    SynthEngine e; std::vector<MidiMsg> in, out; std::vector<float> L, R; double gain = 1.0;
    std::multimap<long, MidiMsg> score;                      // sample time → message
    std::function<void (SynthEngine&, double t)> automate;
    explicit Inst (int preset, double g = 1.0) : gain (g)
    {
        e.prepare (SR, BL); L.resize (BL); R.resize (BL);
        float v[NUM_PARAMS]; applyFactoryPreset (preset, v);
        for (int k = 0; k < NUM_PARAMS; ++k) if (! isGlobalParam (k)) e.params[k] = v[k];
        e.params[CH_ON] = 0; e.params[CO_ON] = 0;        // master effects are switched on explicitly per demo
    }
    void note (double t, int n, double dur, int vel = 100, int ch = 0)
    {
        score.insert ({ (long) (t * SR), { 0, (uint8_t) (0x90 | ch), (uint8_t) n, (uint8_t) vel } });
        score.insert ({ (long) ((t + dur) * SR), { 0, (uint8_t) (0x80 | ch), (uint8_t) n, 0 } });
    }
    void cc (double t, int b0, int b1, int b2) { score.insert ({ (long) (t * SR), { 0, (uint8_t) b0, (uint8_t) b1, (uint8_t) b2 } }); }
};

struct Mix
{
    std::vector<float> L, R; double bpm = 96;
    void render (std::vector<Inst*> insts, double seconds)
    {
        const long total = (long) (seconds * SR);
        L.assign ((size_t) total, 0.0f); R.assign ((size_t) total, 0.0f);
        double ppq = 0;
        for (long pos = 0; pos < total; pos += BL)
        {
            const int n = (int) std::min<long> (BL, total - pos);
            for (auto* in : insts)
            {
                in->in.clear(); in->out.clear();
                for (auto it = in->score.lower_bound (pos); it != in->score.end() && it->first < pos + n; ++it)
                { MidiMsg m = it->second; m.offset = (int) (it->first - pos); in->in.push_back (m); }
                if (in->automate) in->automate (in->e, pos / SR);
                in->e.setTransport (bpm, ppq, true);
                in->e.process (in->L.data(), in->R.data(), n, in->in, in->out);
                for (int i = 0; i < n; ++i) { L[(size_t) (pos + i)] += (float) (in->L[(size_t) i] * in->gain); R[(size_t) (pos + i)] += (float) (in->R[(size_t) i] * in->gain); }
            }
            ppq += n / SR * bpm / 60.0;
        }
    }
    // gain only downwards to keep peaks at -1 dBFS (no limiter, no compression), 2 s fade-out
    void finish (const std::string& path, const std::string& title)
    {
        double pk = 0; for (size_t i = 0; i < L.size(); ++i) pk = std::max (pk, (double) std::max (std::fabs (L[i]), std::fabs (R[i])));
        const double g = pk > 0.891 ? 0.891 / pk : (pk < 0.5 ? 0.6 / pk : 1.0);
        const size_t fade = (size_t) (2.0 * SR);
        double maxStep = 0, sumL = 0, sumR = 0, corr = 0; bool finite = true;
        for (size_t i = 0; i < L.size(); ++i)
        {
            double f = g; if (i + fade > L.size()) f *= (double) (L.size() - i) / fade;
            L[i] = (float) (L[i] * f); R[i] = (float) (R[i] * f);
            if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) finite = false;
            if (i) maxStep = std::max (maxStep, (double) std::fabs (L[i] - L[i - 1]));
            sumL += (double) L[i] * L[i]; sumR += (double) R[i] * R[i]; corr += (double) L[i] * R[i];
        }
        double outPk = 0; for (size_t i = 0; i < L.size(); ++i) outPk = std::max (outPk, (double) std::max (std::fabs (L[i]), std::fabs (R[i])));
        writeWav24 (path, L, R, (int) SR);
        std::printf ("%-48s %5.1f s  peak %5.1f dBFS  rms %5.1f dBFS  L/R corr %.2f  gain %+.1f dB  %s\n", title.c_str(), L.size() / SR,
                     20 * std::log10 (outPk), 10 * std::log10 ((sumL + sumR) / (2.0 * L.size()) + 1e-20), corr / std::sqrt (sumL * sumR + 1e-20),
                     20 * std::log10 (g), finite ? "finite" : "NaN!");
    }
};

static int find (const char* name) { for (int i = 0; i < numFactoryPresets(); ++i) if (std::string (factoryPresetInfo (i).name) == name) return i; return 0; }

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";
    std::printf ("DRENAZHA demos (engine-rendered, 24-bit / 48 kHz)\n");

    // ---------------------------------------------------------------- DEMO 1: pure synthesizer (no master effects)
    {
        // three factory sounds in turn: AMBER warm pad, COBALT sub drone, JADE flageolet strings (pressure)
        Inst pad (0), drone (61), flag (142);
        const int chords[4][4] = { { 48, 55, 60, 64 }, { 45, 52, 57, 60 }, { 41, 48, 53, 57 }, { 43, 50, 55, 59 } };
        for (int c = 0; c < 4; ++c) for (int n : chords[c]) pad.note (c * 4.0, n, 4.2, 92);
        drone.note (16.5, 36, 11.0, 100); drone.note (17.5, 43, 10.0, 90);
        drone.automate = [] (SynthEngine& e, double t) { e.params[F_CUT] = (float) (180 + 260 * std::sin (std::min (1.0, (t - 16.5) / 10.0) * 3.14159)); };
        flag.note (29.0, 52, 12.0, 100); flag.note (29.0, 59, 12.0, 90);
        // pressure: rising and falling, so the flageolets step through the harmonics (channel aftertouch)
        for (int k = 0; k < 60; ++k) { const double t = 31.0 + k * 0.15; const int p = (int) (127 * std::pow (std::sin (k / 59.0 * 3.14159), 1.2)); flag.cc (t, 0xD0, p, 0); }
        Mix m; m.render ({ &pad, &drone, &flag }, 45.0);
        m.finish (dir + "/DRENAZHA_demo1_pure_synth.wav", "Demo 1 - pure synthesizer");
    }
    // ---------------------------------------------------------------- DEMO 2: CHESTITKA! (granular delay / pitch shifter)
    {
        Inst lead (31);          // AMBER warm lead
        const int mel[] = { 64, 67, 69, 67, 64, 62, 60, 62, 64, 64, 67, 72, 71, 67, 64, 62 };
        for (int r = 0; r < 4; ++r) for (int i = 0; i < 16; ++i) lead.note (r * 13.0 + i * 0.75, mel[i] - 12, 0.6, 96);
        // section 1: Density (granular echo), 2: Reverse, 3: Pitch Density +12 (shimmer), 4: Random Pitch quantised
        lead.automate = [] (SynthEngine& e, double t)
        {
            e.params[CH_ON] = 1; e.params[CH_BLEND] = 0.42f; e.params[CH_SYNC] = 1; e.params[CH_STEREO] = 1; e.params[CH_SPREAD] = 0.8f;
            if (t < 13)      { e.params[CH_MODE] = 1; e.params[CH_DIV] = 7; e.params[CH_FB] = 0.45f; e.params[CH_PITCH] = 0; e.params[CH_GRAIN] = 90; }
            else if (t < 26) { e.params[CH_MODE] = 4; e.params[CH_DIV] = 10; e.params[CH_FB] = 0.4f; e.params[CH_GRAIN] = 220; e.params[CH_DENS] = 10; }
            else if (t < 39) { e.params[CH_MODE] = 6; e.params[CH_PITCH] = 12; e.params[CH_QUANT] = 2; e.params[CH_FB] = 0.55f; e.params[CH_GRAIN] = 160; e.params[CH_DENS] = 18; }
            else             { e.params[CH_MODE] = 3; e.params[CH_PITCH] = 7; e.params[CH_QUANT] = 5; e.params[CH_MOD] = 0.6f; e.params[CH_FB] = 0.5f; }
        };
        Mix m; m.render ({ &lead }, 57.0);
        m.finish (dir + "/DRENAZHA_demo2_chestitka.wav", "Demo 2 - CHESTITKA! granular delay / pitch");
    }
    // ---------------------------------------------------------------- DEMO 3: chorus OFF then ON
    {
        auto phrase = [] (Inst& in, double t0)
        {
            const int ch[3][4] = { { 50, 57, 62, 65 }, { 46, 53, 58, 62 }, { 48, 55, 60, 64 } };
            for (int c = 0; c < 3; ++c) for (int n : ch[c]) in.note (t0 + c * 3.0, n, 3.1, 90);
        };
        Inst pad (212);          // VIOLET wide detuned
        phrase (pad, 0.0); phrase (pad, 11.0);
        pad.automate = [] (SynthEngine& e, double t)
        {
            e.params[CO_ON] = t >= 10.5 ? 1.0f : 0.0f;              // 0-10 s OFF, 11-21 s ON
            e.params[CO_RATE] = 0.5f; e.params[CO_DEPTH] = 0.55f; e.params[CO_MIX] = 0.5f; e.params[CO_FB] = 0.25f; e.params[CO_WIDTH] = 1.0f;
        };
        Mix m; m.render ({ &pad }, 23.0);
        m.finish (dir + "/DRENAZHA_demo3_chorus_off_on.wav", "Demo 3 - chorus OFF (0-10 s) / ON (11-21 s)");
    }
    // ---------------------------------------------------------------- DEMO 4: experimental sound design
    {
        Inst em (85), mem (225), org (154), ribbon (171);
        em.note (0.0, 36, 30.0, 100);                                       // COBALT EM-field drone
        mem.note (4.0, 55, 9.0, 90); mem.note (4.0, 62, 9.0, 80);          // VIOLET floating memory
        mem.note (14.0, 53, 8.0, 90); mem.note (14.0, 60, 8.0, 80);
        mem.automate = [] (SynthEngine& e, double t) { e.params[MEM_FREEZE] = t > 22.0 ? 1.0f : 0.0f; };   // freeze the memory, grains keep playing
        org.note (10.0, 43, 14.0, 100);                                     // JADE modulated organism
        org.automate = [] (SynthEngine& e, double t) { e.params[O3_LFORATE] = (float) (0.4 + 5.0 * std::max (0.0, (t - 10.0) / 14.0)); };
        // ribbon (pressure-less glissandi): sample-as-oscillator sound played from the ribbon in bend mode
        ribbon.note (18.0, 60, 12.0, 90);
        ribbon.automate = [] (SynthEngine& e, double t) { e.params[RB_MODE] = 1; e.params[RB_RANGE] = 12; e.params[RB_POS] = (float) (0.5 + 0.45 * std::sin ((t - 18.0) * 0.9)); };
        Mix m; m.render ({ &em, &mem, &org, &ribbon }, 34.0);
        m.finish (dir + "/DRENAZHA_demo4_experimental.wav", "Demo 4 - experimental textures");
    }
    // ---------------------------------------------------------------- DEMO 5: complete master effects (CHESTITKA! + chorus)
    {
        Mix m; m.bpm = 96;
        Inst arp (55), pad (3), bass (104);
        // arp latched with HOLD, chord changes every 2 bars (96 BPM → 5 s)
        arp.e.params[HOLD] = 1;
        const int ch[4][3] = { { 57, 60, 64 }, { 53, 57, 60 }, { 55, 59, 62 }, { 52, 55, 59 } };
        for (int rep = 0; rep < 2; ++rep) for (int c = 0; c < 4; ++c) for (int n : ch[c]) arp.note (rep * 20.0 + c * 5.0, n, 0.3, 96);
        arp.automate = [] (SynthEngine& e, double)
        {
            e.params[CH_ON] = 1; e.params[CH_MODE] = 1; e.params[CH_SYNC] = 1; e.params[CH_DIV] = 7; e.params[CH_FB] = 0.4f; e.params[CH_BLEND] = 0.35f;
            e.params[CO_ON] = 1; e.params[CO_RATE] = 0.35f; e.params[CO_DEPTH] = 0.45f; e.params[CO_MIX] = 0.4f; e.params[CO_FB] = 0.15f; e.params[CO_WIDTH] = 0.9f;
        };
        for (int rep = 0; rep < 2; ++rep) for (int c = 0; c < 4; ++c) for (int n : ch[c]) pad.note (rep * 20.0 + c * 5.0, n - 12, 5.0, 80);
        pad.automate = [] (SynthEngine& e, double) { e.params[CO_ON] = 1; e.params[CO_MIX] = 0.45f; e.params[CO_WIDTH] = 1.0f; e.params[CH_ON] = 1; e.params[CH_MODE] = 6; e.params[CH_PITCH] = 12; e.params[CH_QUANT] = 2; e.params[CH_BLEND] = 0.25f; e.params[CH_FB] = 0.5f; };
        const int roots[4] = { 45, 41, 43, 40 };
        for (int rep = 0; rep < 2; ++rep) for (int c = 0; c < 4; ++c) for (int b = 0; b < 4; ++b) bass.note (rep * 20.0 + c * 5.0 + b * 1.25, roots[c] - 12 + (b == 3 ? 7 : 0), 0.9, 100);
        pad.gain = 0.7; bass.gain = 0.85;
        m.render ({ &arp, &pad, &bass }, 44.0);
        m.finish (dir + "/DRENAZHA_demo5_master_effects.wav", "Demo 5 - full master effects (CHESTITKA! + chorus)");
    }
    // ---------------------------------------------------------------- DEMO 6: arpeggiator + HOLD (host tempo 120)
    {
        Mix m; m.bpm = 120;
        Inst arp (273);                                                   // CRIMSON sequenced arp
        arp.e.params[HOLD] = 1;
        for (int n : { 48, 51, 55 }) arp.note (0.0, n, 0.2, 100);
        for (int n : { 46, 50, 53 }) arp.note (8.0, n, 0.2, 100);          // new chord replaces the latched one
        arp.automate = [] (SynthEngine& e, double t) { e.params[AR_MODE] = t < 4 ? 0.0f : (t < 8 ? 2.0f : (t < 12 ? 1.0f : 3.0f)); e.params[AR_OCT] = t < 8 ? 2.0f : 3.0f; e.params[HOLD] = t < 15.5 ? 1.0f : 0.0f; };
        m.render ({ &arp }, 18.0);
        m.finish (dir + "/DRENAZHA_demo6_arp_hold.wav", "Demo 6 - arpeggiator UP, UP/DOWN, DOWN, RANDOM + HOLD");
    }
    return 0;
}

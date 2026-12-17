// DRENAZHA – every parameter changes the sound (or the MIDI / voice behaviour it is meant to).
// For each parameter: a context patch that switches its module on, then two renders with the
// parameter at two different values and identical everything else (the engine is deterministic).
// "changed" = RMS of the difference relative to the louder render (or the MIDI / voice check).
#include "common.h"
#include <functional>
#include <map>
using namespace tool;

struct Ctx
{
    std::function<void (SynthEngine&)> setup;
    std::function<void (Rig&)> play;
};

static void chordPlay (Rig& r) { for (int n : { 48, 55, 64 }) r.msg (0, 0x90, n, 100); r.run (1.2); for (int n : { 48, 55, 64 }) r.msg (0, 0x80, n, 0); r.run (1.0); }

int main()
{
    using P = std::function<void (SynthEngine&)>;
    auto base = [] (SynthEngine& e) { e.params[MEM_MIX] = 0; e.params[CH_ON] = 0; e.params[CO_ON] = 0; e.params[AR_ON] = 0; };
    std::map<std::string, P> extra;
    // module contexts (prefix → what has to be on for the parameter to be audible)
    auto ctxFor = [&] (const std::string& id) -> Ctx
    {
        Ctx c; c.play = chordPlay;
        c.setup = [id] (SynthEngine& e)
        {
            auto& p = e.params;
            p[MEM_MIX] = 0; p[CH_ON] = 0; p[CO_ON] = 0; p[AR_ON] = 0; p[HOLD] = 0; p[RV_MIX] = 0.2f; p[FG_ON] = 0;
            p[MX_O1] = 0.8f; p[MX_O2] = 0.5f; p[MX_O3] = 0.4f; p[MX_SMON] = 0; p[MX_NZON] = 0;
            p[F_CUT] = 2500; p[F_ENV] = 0.3f; p[O3_LFO] = 0;
            auto pre = [&] (const char* s) { return id.rfind (s, 0) == 0; };
            if (pre ("nz_") || id == "mx_nz" || id == "mx_nzon") { p[MX_NZON] = 1; p[MX_NZ] = 1; p[MX_O1] = p[MX_O2] = p[MX_O3] = 0.1f; }
            if (pre ("sm_") || id == "mx_sm" || id == "mx_smon") { p[MX_SMON] = 1; p[MX_SM] = 1; p[MX_O1] = p[MX_O2] = p[MX_O3] = 0; }
            if (id == "sm_scan" || id == "sm_start") { p[O1_WAVE] = W_SAMPLE; p[MX_O1] = 0.8f; }
            if (pre ("ch_")) { p[CH_ON] = 1; p[CH_BLEND] = 0.6f; }
            if (pre ("co_")) { p[CO_ON] = 1; }
            if (pre ("mem_")) { p[MEM_MIX] = 0.7f; }
            if (pre ("ar_")) { p[AR_ON] = 1; p[AR_SYNC] = 1; }
            if (id == "ar_rate") p[AR_SYNC] = 0;
            if (pre ("fg_")) p[FG_ON] = 1;
            if (pre ("o3_lforate") || id == "mod_osc" || id == "mod_flt" || id == "mod_mix" || id == "mod_whl") { p[O3_LFO] = 1; p[MOD_OSC] = 0.4f; p[MOD_FLT] = 0.5f; p[MOD_WHL] = 0; }
            if (id == "mod_whl") p[MOD_WHL] = 1;
            if (id == "o3_wave") p[O3_LFO] = 0;
            if (id == "gl_range" || id == "gl_mode") p[GL_TIME] = 0.5f;
            if (pre ("f_") && id != "f_cut") { p[F_CUT] = 600; p[F_RES] = 0.5f; }
            if (id == "f_r" || id == "f_a" || id == "f_d" || id == "f_s") p[F_ENV] = 0.8f;
            if (id == "rb_range" || id == "rb_mode") p[RB_POS] = 0.85f;
            if (id == "rv_size") p[RV_MIX] = 0.6f;
            if (id == "nz_sync" || id == "nz_bpm" || id == "nz_div") { p[NZ_SRC] = 0; if (id == "nz_bpm") p[NZ_SYNC] = 0; }
            if (pre ("a_")) { p[A_A] = 0.01f; p[A_D] = 0.3f; p[A_S] = 0.5f; p[A_R] = 0.5f; }
            if (id == "ch_div") p[CH_SYNC] = 1;
            if (id == "ch_quant") { p[CH_MODE] = 3; p[CH_PITCH] = 7; p[CH_MOD] = 1; }
            if (id == "mpe_bend") p[MPE_ON] = 1;
        };
        auto pre = [&] (const char* s) { return id.rfind (s, 0) == 0; };
        if (pre ("fg_") || id == "mpe_bend" || id == "mpe_on")
            c.play = [id] (Rig& r)
            {
                const bool mpe = id == "mpe_bend" || id == "mpe_on";
                const int ch = mpe ? 1 : 0;
                r.msg (0, 0x90 | ch, 48, 100); r.run (0.3);
                if (mpe) { r.msg (0, 0xE0 | ch, 0x00, 0x50); r.msg (0, 0xD0 | ch, 110, 0); } else r.msg (0, 0xD0, 110, 0);
                r.run (1.2); r.msg (0, 0x80 | ch, 48, 0); r.run (0.6);
            };
        if (id == "bend_up" || id == "bend_dn")
            c.play = [id] (Rig& r) { r.msg (0, 0x90, 57, 100); r.run (0.2); if (id == "bend_up") r.msg (0, 0xE0, 0x7F, 0x7F); else r.msg (0, 0xE0, 0, 0); r.run (1.0); r.msg (0, 0x80, 57, 0); r.run (0.5); };
        if (id == "mod_whl")
            c.play = [] (Rig& r) { r.msg (0, 0xB0, 1, 20); chordPlay (r); };
        if (id == "gl_time" || id == "gl_range" || id == "gl_mode")
            c.play = [] (Rig& r) { r.msg (0, 0x90, 48, 100); r.run (0.4); r.msg (0, 0x90, 60, 100); r.run (0.8); r.msg (0, 0x80, 48, 0); r.msg (0, 0x80, 60, 0); r.run (0.5); };
        if (pre ("ar_"))
            c.play = [] (Rig& r) { r.playing = true; r.msg (0, 0x90, 48, 100); r.msg (0, 0x90, 55, 100); r.msg (0, 0x90, 64, 100); r.run (2.0); r.msg (0, 0x80, 48, 0); r.msg (0, 0x80, 55, 0); r.msg (0, 0x80, 64, 0); r.run (0.5); };
        if (id == "nz_sync" || id == "nz_div" || id == "nz_bpm")
            c.play = [] (Rig& r) { r.playing = true; r.bpm = 100; chordPlay (r); };
        if (id == "ch_sync" || id == "ch_div")
            c.play = [] (Rig& r) { r.bpm = 97; chordPlay (r); };
        if (id == "rb_pos" || id == "rb_range" || id == "rb_mode")
            c.play = [] (Rig& r) { r.e.setRibbonTouch (true); chordPlay (r); r.e.setRibbonTouch (false); r.run (0.3); };
        if (pre ("mem_"))
            c.play = [] (Rig& r) { for (int n : { 48, 55, 64 }) r.msg (0, 0x90, n, 100); r.run (3.0); for (int n : { 48, 55, 64 }) r.msg (0, 0x80, n, 0); r.run (1.0); };
        if (id == "a_vel")
            c.play = [] (Rig& r) { r.msg (0, 0x90, 48, 30); r.run (1.0); r.msg (0, 0x80, 48, 0); r.run (0.5); };
        return c;
    };

    int pass = 0, fail = 0;
    std::printf ("DRENAZHA parameter -> sound test\n%-12s %-26s %-14s %-14s %s\n", "id", "name", "value A", "value B", "result");
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const ParamDef& d = paramDefs()[i];
        const std::string id = d.id;
        // MIDI-routing parameters are checked on the MIDI they produce / accept
        if (id == "midi_ch" || id == "midi_out" || id == "hold")
        {
            bool ok = false; std::string detail;
            if (id == "midi_ch")
            {
                Rig a; a.prep(); a.e.params[MIDI_CH] = 2; a.msg (0, 0x90, 60, 100); a.run (0.2, false);          // note on channel 1 → ignored
                const int ignored = a.e.activeVoices();
                a.msg (0, 0x91, 60, 100); a.run (0.2, false);                                                      // channel 2 → plays
                ok = ignored == 0 && a.e.activeVoices() == 1; detail = "ch1 ignored, ch2 plays";
            }
            else if (id == "midi_out")
            {
                auto count = [] (int mode) { Rig r; r.prep(); r.e.params[MIDI_OUT] = (float) mode; r.e.params[AR_ON] = 1; r.e.params[AR_SYNC] = 0;
                    r.msg (0, 0x90, 60, 100); r.msg (0, 0xB0, 7, 100); auto o = r.run (0.5, false); return (int) o.size(); };
                const int off = count (0), arp = count (1), thru = count (2);
                ok = off == 0 && arp > 0 && thru > arp; detail = "out msgs Off " + std::to_string (off) + ", Arp " + std::to_string (arp) + ", Thru+Arp " + std::to_string (thru);
            }
            else
            {
                Rig r; r.prep(); r.e.params[HOLD] = 1; r.run (0.01, false); r.msg (0, 0x90, 60, 100); r.run (0.1, false); r.msg (0, 0x80, 60, 0); r.run (1.0, false);
                const int held = r.e.activeVoices(); r.e.params[HOLD] = 0; r.run (15.0, false);
                ok = held == 1 && r.e.activeVoices() == 0; detail = "held after key up, released when HOLD off";
            }
            std::printf ("%-12s %-26s %-29s %s  %s\n", id.c_str(), d.name, "", ok ? "PASS" : "FAIL", detail.c_str());
            ok ? ++pass : ++fail;
            continue;
        }
        const Ctx c = ctxFor (id);
        auto render = [&] (float v, Rig& r)
        {
            r.prep(); r.e.setDefaults(); c.setup (r.e); r.e.params[i] = v; c.play (r);
        };
        float vA = d.def;
        if (id == "f_cut" || id == "ch_tone") vA = 2500;
        if (d.type == 3 || (d.type == 2 && d.max == 1)) vA = d.def;
        float vB;
        if (d.type == 2 || d.type == 3 || d.type == 1)
        {
            vB = (vA + 1 <= d.max) ? vA + 1 : vA - 1;
            if (id == "o1_oct" || id == "o2_oct" || id == "o3_oct" || id == "ar_oct") vB = vA + 1 <= d.max ? vA + 1 : vA - 1;
            if (id == "gl_range") vB = 12;
            if (id == "fg_max") vB = 3;
            if (id == "sm_root") vB = 48;
            if (id == "mpe_bend") vB = 12;
        }
        else vB = (vA - d.min) / (d.max - d.min) > 0.5f ? d.min + 0.15f * (d.max - d.min) : d.min + 0.85f * (d.max - d.min);
        if (id == "mpe_on") { vA = 0; vB = 1; }
        if (id == "mx_nzon" || id == "mx_smon") { vA = 1; vB = 0; }
        Rig ra, rb; render (vA, ra); render (vB, rb);
        const size_t n = std::min (ra.recL.size(), rb.recL.size());
        double sd = 0, sa = 0, sb = 0;
        for (size_t k = 0; k < n; ++k)
        {
            sd += std::pow (ra.recL[k] - rb.recL[k], 2) + std::pow (ra.recR[k] - rb.recR[k], 2);
            sa += ra.recL[k] * ra.recL[k] + ra.recR[k] * ra.recR[k]; sb += rb.recL[k] * rb.recL[k] + rb.recR[k] * rb.recR[k];
        }
        const double rel = std::sqrt (sd / std::max (1e-12, std::max (sa, sb)));
        bool ok = rel > 0.02 && ra.finite() && rb.finite();
        std::string detail = "diff " + std::to_string (rel).substr (0, 6);
        if (id == "mem_freeze")     // freeze is about recording, check the memory fill instead
        {
            Rig r; r.prep(); r.e.params[MEM_MIX] = 0.5f; r.e.params[MEM_FREEZE] = 1; r.msg (0, 0x90, 60, 100); r.run (1.0, false);
            ok = r.e.memoryFill() < 1e-6f; detail = "nothing recorded while frozen";
        }
        if (id == "tb_heat")          // TOPLINA works over tens of seconds: compare the lamp temperature after 8 s of playing
        {
            auto temp = [] (float h) { Rig r; r.prep(); r.e.params[TB_HEAT] = h; for (int n2 : { 48, 55, 64 }) r.msg (0, 0x90, n2, 100); r.run (8.0, false); return r.e.tubeTemperature(); };
            const float t0 = temp (0.1f), t1 = temp (0.9f);
            ok = t1 > t0 * 3 && t1 > 0.05f; detail = "lamp temperature after 8 s: " + std::to_string (t0).substr (0, 5) + " vs " + std::to_string (t1).substr (0, 5);
        }
        auto txt = [&] (float v) { char b[32]; std::snprintf (b, sizeof b, "%.4g", v); return std::string (b); };
        std::printf ("%-12s %-26s %-14s %-14s %s  %s\n", id.c_str(), d.name, txt (vA).c_str(), txt (vB).c_str(), ok ? "PASS" : "FAIL", detail.c_str());
        ok ? ++pass : ++fail;
    }
    std::printf ("\n%d / %d parameters change the sound or behaviour they control (%d failed)\n", pass, pass + fail, fail);
    return fail;
}

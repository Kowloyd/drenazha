// DRENAZHA – second demo set: seven pieces chosen to sound as different from each other as possible.
// Same engine and the same Inst / Mix helpers as render_demos.cpp.
#define main render_demos_main
#include "render_demos.cpp"
#undef main

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";

    // 1 · COBALT "Duboki Bunar": sub drone, one note at a time, cutoff opening over a minute
    {
        Inst d (60);
        d.note (0.0, 31, 26.0, 110); d.note (8.0, 38, 22.0, 90); d.note (20.0, 43, 20.0, 80); d.note (34.0, 29, 18.0, 110);
        d.automate = [] (SynthEngine& e, double t) { e.params[F_CUT] = (float) (180.0 + 900.0 * std::pow (std::sin (std::min (t, 50.0) / 50.0 * 3.14159), 2.0)); e.params[TB_HEAT] = 1.0f; };
        Mix m; m.render ({ &d }, 60.0);
        m.finish (dir + "/DRENAZHA_A1_bunar_sub_dron.wav", "A1 COBALT Duboki Bunar - sub drone");
    }
    // 2 · VIOLET "Eterski Sjaj": breath sample, memory, reverse shimmer, then the memory frozen
    {
        Inst s (220);
        for (int k = 0; k < 3; ++k) { s.note (k * 9.0, 62, 8.5, 80); s.note (k * 9.0 + 1.5, 69, 7.0, 70); s.note (k * 9.0 + 3.0, 74 + (k == 1 ? -2 : 0), 5.5, 60); }
        s.automate = [] (SynthEngine& e, double t)
        {
            e.params[CH_ON] = 1; e.params[CH_MODE] = 4; e.params[CH_PITCH] = 12; e.params[CH_QUANT] = 2; e.params[CH_BLEND] = 0.45f;
            e.params[CH_FB] = 0.6f; e.params[CH_GRAIN] = 300; e.params[CH_DENS] = 8; e.params[CH_STEREO] = 1; e.params[CH_SPREAD] = 1.0f;
            e.params[MEM_FREEZE] = t > 27.5 ? 1.0f : 0.0f;
        };
        Mix m; m.render ({ &s }, 46.0);
        m.finish (dir + "/DRENAZHA_A2_sjaj_dah_i_zamrznuto_sjecanje.wav", "A2 VIOLET Eterski Sjaj - breath, reverse shimmer, frozen memory");
    }
    // 3 · JADE "Mahovinasti Glas": sample-cycle waves through the formant filter, a slow vocal line, pressure lifts flageolets
    {
        Inst v (170);
        const int line[] = { 57, 60, 62, 64, 62, 60, 57, 55 };
        for (int i = 0; i < 8; ++i) v.note (i * 3.2, line[i], 3.4, 95);
        v.note (0.0, 45, 26.0, 80);
        for (int k = 0; k < 160; ++k) { const double t = k * 0.16; v.cc (t, 0xD0, (int) (64 + 63 * std::sin (t * 0.9)), 0); }
        v.automate = [] (SynthEngine& e, double t) { e.params[F_CUT] = (float) (900.0 + 2400.0 * (0.5 + 0.5 * std::sin (t * 0.45))); };
        Mix m; m.render ({ &v }, 30.0);
        m.finish (dir + "/DRENAZHA_A3_glas_formant.wav", "A3 JADE Mahovinasti Glas - formant voice + flageolets");
    }
    // 4 · CRIMSON "Zarjali Zupcanik": pulse-noise machine rhythm, diode filter, hot tube, chord stabs at 110 BPM
    {
        Mix m; m.bpm = 110;
        Inst z (250);
        const double beat = 60.0 / 110.0;
        const int st[4][3] = { { 40, 47, 52 }, { 40, 46, 51 }, { 38, 45, 50 }, { 43, 50, 55 } };
        for (int bar = 0; bar < 8; ++bar)
            for (int s16 = 0; s16 < 16; ++s16)
                if (s16 == 0 || s16 == 3 || s16 == 6 || s16 == 10 || s16 == 12 || (bar % 2 == 1 && s16 == 14))
                    for (int n : st[(bar / 2) % 4]) z.note (bar * 4 * beat + s16 * beat / 4, n, beat * 0.22, s16 == 0 ? 120 : 95);
        z.automate = [beat] (SynthEngine& e, double t) { e.params[F_CUT] = (float) (500.0 + 2500.0 * std::fmod (t / (8 * beat), 1.0)); };
        m.render ({ &z }, 8 * 4 * beat + 3.0);
        m.finish (dir + "/DRENAZHA_A4_zupcanik_industrijski_ritam.wav", "A4 CRIMSON Zarjali Zupcanik - industrial rhythm");
    }
    // 5 · JADE "Mahovinasti Zrno": glass-flute sampler arpeggio, random 3 octaves, CHESTITKA random pentatonic grains
    {
        Mix m; m.bpm = 84;
        Inst a (160);
        a.e.params[HOLD] = 1;
        for (int n : { 64, 67, 71, 74 }) a.note (0.0, n, 0.3, 90);
        for (int n : { 62, 65, 69, 72 }) a.note (11.4, n, 0.3, 90);
        a.automate = [] (SynthEngine& e, double t)
        {
            e.params[AR_ON] = 1; e.params[AR_MODE] = 3; e.params[AR_OCT] = 3; e.params[AR_SYNC] = 1;
            e.params[CH_ON] = 1; e.params[CH_MODE] = 3; e.params[CH_PITCH] = 12; e.params[CH_QUANT] = 5; e.params[CH_MOD] = 0.7f;
            e.params[CH_BLEND] = 0.5f; e.params[CH_FB] = 0.5f; e.params[CH_SYNC] = 1; e.params[CH_DIV] = 7; e.params[CH_STEREO] = 1;
            e.params[HOLD] = t < 22.5 ? 1.0f : 0.0f;
        };
        m.render ({ &a }, 28.0);
        m.finish (dir + "/DRENAZHA_A5_zrno_stakleni_arp.wav", "A5 JADE Mahovinasti Zrno - glass arp + random grains");
    }
    // 6 · COBALT "Duboki Okean": bell sample through the comb filter, sparse clusters ringing into deep space
    {
        Inst b (90);
        const double at[] = { 0.0, 2.7, 6.1, 9.0, 13.5, 15.2, 19.8, 24.0 };
        const int nn[][3] = { { 48, 55, 62 }, { 51, 58, 0 }, { 43, 50, 57 }, { 60, 67, 0 }, { 46, 53, 63 }, { 58, 0, 0 }, { 41, 48, 56 }, { 36, 43, 0 } };
        for (int i = 0; i < 8; ++i) for (int n : nn[i]) if (n) b.note (at[i], n, 1.5, 100);
        b.automate = [] (SynthEngine& e, double t) { e.params[F_RES] = (float) (0.55 + 0.35 * (0.5 + 0.5 * std::sin (t * 0.3))); };
        Mix m; m.render ({ &b }, 34.0);
        m.finish (dir + "/DRENAZHA_A6_okean_zvona_cesalj.wav", "A6 COBALT Duboki Okean - comb-filtered bells");
    }
    // 7 · CRIMSON "Zarjali Motor": narrow-pulse bass line with legato glide and pitch-bend dives, tube at full heat
    {
        Mix m; m.bpm = 124;
        Inst b (240);
        const double s16 = 60.0 / 124.0 / 4.0;
        const int seq[16] = { 33, 33, 45, 33, 36, 33, 43, 33, 31, 31, 43, 31, 34, 38, 40, 45 };
        for (int bar = 0; bar < 8; ++bar)
            for (int i = 0; i < 16; ++i)
                if (i % 4 != 1 || bar % 2) b.note ((bar * 16 + i) * s16, seq[i] + (bar >= 4 ? 5 : 0), s16 * (i % 3 == 0 ? 1.4 : 0.7), i % 4 == 0 ? 120 : 90);
        for (int k = 0; k < 40; ++k)   // bend dive at the end of bar 4 and bar 8
        {
            const double f = k / 39.0; const int v = (int) (8192 - 8191 * std::sin (f * 3.14159));
            b.cc (3.5 * 16 * s16 + 0.5 * 16 * s16 * f, 0xE0, v & 127, v >> 7);
            b.cc (7.5 * 16 * s16 + 0.5 * 16 * s16 * f, 0xE0, v & 127, v >> 7);
        }
        b.automate = [s16] (SynthEngine& e, double t)
        {
            e.params[GL_MODE] = 1; e.params[GL_TIME] = 0.06f; e.params[TB_HEAT] = 1.0f; e.params[BEND_DN] = 12;
            e.params[F_CUT] = (float) (250.0 + 1800.0 * std::pow (0.5 + 0.5 * std::sin (t / (16 * 16 * s16) * 6.2832 - 1.57), 2.0));
            e.params[F_RES] = 0.7f;
        };
        m.render ({ &b }, 8 * 16 * s16 + 2.5);
        m.finish (dir + "/DRENAZHA_A7_motor_bas_glide.wav", "A7 CRIMSON Zarjali Motor - pulse bass, glide, bend dives");
    }
    return 0;
}

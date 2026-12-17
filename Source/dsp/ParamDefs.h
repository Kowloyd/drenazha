// DRENAZHA – parameter table: the single source of truth for DSP, GUI, presets, host automation,
// MIDI Learn and state.  Every control on the panel is one row here.
// X(enum, "id", "Label", min, max, default, skewCentre (0 = linear), type, "choices")
// type: 0 = continuous, 1 = integer, 2 = choice (named steps), 3 = switch (Off|On)
#pragma once

#define DRZ_WAVES "Sinus|Trougao|Trougao-pila|Pila|Kvadrat|Sirok puls|Uzak puls|Sample"
#define DRZ_DIVS  "4/1|2/1|1/1|1/2|1/4.|1/4|1/4T|1/8|1/8T|1/16|1/16T|1/32"

#define DRZ_PARAMS(X) \
    /* ---------------- OSC 1-3 ---------------- */ \
    X(O1_WAVE, "o1_wave", "OSC 1 Talas",   0, 7, 3, 0, 2, DRZ_WAVES) \
    X(O1_OCT,  "o1_oct",  "OSC 1 Oktava", -2, 2, 0, 0, 1, "") \
    X(O1_SEMI, "o1_semi", "OSC 1 Polutoni",-12,12,0, 0, 1, "") \
    X(O1_FINE, "o1_fine", "OSC 1 Fino",  -100,100,0, 0, 0, "") \
    X(O2_WAVE, "o2_wave", "OSC 2 Talas",   0, 7, 1, 0, 2, DRZ_WAVES) \
    X(O2_OCT,  "o2_oct",  "OSC 2 Oktava", -2, 2, 1, 0, 1, "") \
    X(O2_SEMI, "o2_semi", "OSC 2 Polutoni",-12,12,0, 0, 1, "") \
    X(O2_FINE, "o2_fine", "OSC 2 Fino",  -100,100,7, 0, 0, "") \
    X(O3_WAVE, "o3_wave", "OSC 3 Talas",   0, 7, 4, 0, 2, DRZ_WAVES) \
    X(O3_OCT,  "o3_oct",  "OSC 3 Oktava", -2, 2, 0, 0, 1, "") \
    X(O3_SEMI, "o3_semi", "OSC 3 Polutoni",-12,12,0, 0, 1, "") \
    X(O3_FINE, "o3_fine", "OSC 3 Fino",  -100,100,-5,0, 0, "") \
    X(O3_LFO,  "o3_lfo",  "OSC 3 Mod",     0, 1, 0, 0, 2, "Audio|LFO") \
    X(O3_LFORATE,"o3_lforate","OSC 3 LFO brzina",0.02f,20,0.3f,1.0f,0,"") \
    /* ---------------- OSC 4 · NOISE ---------------- */ \
    X(NZ_SRC,  "nz_src",  "Noise izvor",   0, 4, 2, 0, 2, "Puls|Glitch|Bijeli|Rozi|EM polje") \
    X(NZ_A,    "nz_a",    "Noise A",       0, 1, 0.5f, 0, 0, "") \
    X(NZ_B,    "nz_b",    "Noise B",       0, 1, 0.5f, 0, 0, "") \
    X(NZ_C,    "nz_c",    "Noise C",       0, 1, 0.3f, 0, 0, "") \
    X(NZ_SYNC, "nz_sync", "Noise sync",    0, 1, 1, 0, 2, "Slobodno|DAW") \
    X(NZ_BPM,  "nz_bpm",  "Noise BPM",    40, 240, 120, 0, 0, "") \
    X(NZ_DIV,  "nz_div",  "Noise podjela", 0, 11, 7, 0, 2, DRZ_DIVS) \
    /* ---------------- SAMPLER ---------------- */ \
    X(SM_SRC,  "sm_src",  "Sample izvor",  0, 4, 0, 0, 2, "Staklena flauta|Gudalo|Zvono|Dah|Korisnicki") \
    X(SM_ROOT, "sm_root", "Sample osnovna nota", 24, 96, 60, 0, 1, "") \
    X(SM_START,"sm_start","Sample start",  0, 1, 0.1f, 0, 0, "") \
    X(SM_LOOP, "sm_loop", "Sample petlja", 0.02f, 1, 0.6f, 0, 0, "") \
    X(SM_XFADE,"sm_xfade","Sample pretapanje", 0, 0.5f, 0.15f, 0, 0, "") \
    X(SM_SCAN, "sm_scan", "Sample sken",   0, 1, 0, 0, 0, "") \
    /* ---------------- MIKSER ---------------- */ \
    X(MX_O1,   "mx_o1",   "Mikser OSC 1",  0, 1, 0.8f, 0, 0, "") \
    X(MX_O2,   "mx_o2",   "Mikser OSC 2",  0, 1, 0.6f, 0, 0, "") \
    X(MX_O3,   "mx_o3",   "Mikser OSC 3",  0, 1, 0.3f, 0, 0, "") \
    X(MX_NZ,   "mx_nz",   "Mikser NOISE",  0, 1, 0.0f, 0, 0, "") \
    X(MX_SM,   "mx_sm",   "Mikser SAMPLER",0, 1, 0.4f, 0, 0, "") \
    X(MX_O1ON, "mx_o1on", "OSC 1 ukljucen",0, 1, 1, 0, 3, "Off|On") \
    X(MX_O2ON, "mx_o2on", "OSC 2 ukljucen",0, 1, 1, 0, 3, "Off|On") \
    X(MX_O3ON, "mx_o3on", "OSC 3 ukljucen",0, 1, 1, 0, 3, "Off|On") \
    X(MX_NZON, "mx_nzon", "NOISE ukljucen",0, 1, 0, 0, 3, "Off|On") \
    X(MX_SMON, "mx_smon", "SAMPLER ukljucen",0,1, 1, 0, 3, "Off|On") \
    /* ---------------- KONTROLE (modulation) ---------------- */ \
    X(MOD_MIX, "mod_mix", "Mod izvor OSC3/Noise", 0, 1, 0, 0, 0, "") \
    X(MOD_OSC, "mod_osc", "Mod -> visina", 0, 1, 0, 0, 0, "") \
    X(MOD_FLT, "mod_flt", "Mod -> filter", 0, 1, 0, 0, 0, "") \
    X(MOD_WHL, "mod_whl", "Mod tockic dubina", 0, 1, 1, 0, 3, "Off|On") \
    /* ---------------- GLIDE (oscillators + sampler, not noise) ---------------- */ \
    X(GL_TIME, "gl_time", "Glide vrijeme", 0, 5, 0, 0.4f, 0, "") \
    X(GL_RANGE,"gl_range","Glide range",  -24, 24, 0, 0, 1, "") \
    X(GL_MODE, "gl_mode", "Glide mod",     0, 1, 0, 0, 2, "Uvijek|Legato") \
    /* ---------------- FILTER ---------------- */ \
    X(F_TYPE,  "f_type",  "Filter tip",    0, 4, 0, 0, 2, "Lestvica 24|Diodni 12|SVF 12|Cesalj|Formant") \
    X(F_CUT,   "f_cut",   "Filter cutoff", 20, 20000, 1200, 1000, 0, "") \
    X(F_RES,   "f_res",   "Filter rezonanca", 0, 1, 0.2f, 0, 0, "") \
    X(F_ENV,   "f_env",   "Filter kontura", -1, 1, 0.3f, 0, 0, "") \
    X(F_KEY,   "f_key",   "Filter tastatura", 0, 1, 0.5f, 0, 0, "") \
    X(F_DRIVE, "f_drive", "Filter drive",  0, 1, 0.25f, 0, 0, "") \
    X(F_A,     "f_a",     "Filter napad",  0.001f, 10, 0.5f, 0.5f, 0, "") \
    X(F_D,     "f_d",     "Filter opadanje",0.001f,10, 2.0f, 0.6f, 0, "") \
    X(F_S,     "f_s",     "Filter zadrzavanje",0, 1, 0.5f, 0, 0, "") \
    X(F_R,     "f_r",     "Filter pustanje",0.001f,15, 3.0f, 0.8f, 0, "") \
    /* ---------------- JACINA · KONTURA ---------------- */ \
    X(A_A,     "a_a",     "Napad",         0.001f, 15, 1.5f, 0.6f, 0, "") \
    X(A_D,     "a_d",     "Opadanje",      0.001f, 10, 2.0f, 0.6f, 0, "") \
    X(A_S,     "a_s",     "Zadrzavanje",   0, 1, 0.85f, 0, 0, "") \
    X(A_R,     "a_r",     "Pustanje",      0.005f, 20, 5.0f, 1.0f, 0, "") \
    X(A_VEL,   "a_vel",   "Velocity",      0, 1, 0.4f, 0, 0, "") \
    /* ---------------- FLAZOLETI (pressure) ---------------- */ \
    X(FG_ON,   "fg_on",   "Flazoleti",     0, 1, 1, 0, 3, "Off|On") \
    X(FG_SCALE,"fg_scale","Flazoleti skala",0, 4, 0, 0, 2, "Prirodni|Oktave|Kvinte|Gitara|Neparni") \
    X(FG_THR,  "fg_thr",  "Flazoleti prag", 0, 0.9f, 0.2f, 0, 0, "") \
    X(FG_SENS, "fg_sens", "Flazoleti osjetljivost", 0, 1, 0.7f, 0, 0, "") \
    X(FG_MAX,  "fg_max",  "Flazoleti najvisi", 2, 12, 8, 0, 1, "") \
    X(FG_BOW,  "fg_bow",  "Flazoleti dah", 0, 1, 0.35f, 0, 0, "") \
    X(FG_GLIDE,"fg_glide","Flazoleti prelaz", 0, 1, 0, 0, 2, "Skok|Klizanje") \
    /* ---------------- SJECANJE (granular memory) ---------------- */ \
    X(MEM_MIX, "mem_mix", "Sjecanje",      0, 1, 0.3f, 0, 0, "") \
    X(MEM_DENS,"mem_dens","Sjecanje gustina", 1, 40, 10, 0, 0, "") \
    X(MEM_GRAIN,"mem_grain","Sjecanje zrno", 0.03f, 1.5f, 0.35f, 0.4f, 0, "") \
    X(MEM_FREEZE,"mem_freeze","Sjecanje zamrzni", 0, 1, 0, 0, 3, "Off|On") \
    /* ---------------- LAMPA · PROSTOR ---------------- */ \
    X(TB_DRIVE,"tb_drive","Lampa",         0, 1, 0.45f, 0, 0, "") \
    X(TB_HEAT, "tb_heat", "Toplina",       0, 1, 0.5f, 0, 0, "") \
    X(RV_MIX,  "rv_mix",  "Prostor",       0, 1, 0.3f, 0, 0, "") \
    X(RV_SIZE, "rv_size", "Prostor velicina", 0, 1, 0.6f, 0, 0, "") \
    X(ST_WIDTH,"st_width","Sirina",        0, 1, 0.7f, 0, 0, "") \
    /* ---------------- MASTER EFFECTS: CHESTITKA! ---------------- */ \
    X(CH_ON,   "ch_on",   "CHESTITKA! ukljucena", 0, 1, 0, 0, 3, "Off|On") \
    X(CH_MODE, "ch_mode", "CHESTITKA! mod", 0, 7, 1, 0, 2, "Random|Density|LFO|Random Pitch|Reverse|Detune|Pitch Density|Pitch LFO") \
    X(CH_DELAY,"ch_delay","CHESTITKA! delay", 1, 2500, 450, 300, 0, "") \
    X(CH_SYNC, "ch_sync", "CHESTITKA! sync", 0, 1, 0, 0, 2, "Free|Sync") \
    X(CH_DIV,  "ch_div",  "CHESTITKA! podjela", 0, 13, 8, 0, 2, "1/32|1/16T|1/16|1/8T|1/16.|1/8|1/4T|1/8.|1/4|1/2T|1/4.|1/2|1/2.|1/1") \
    X(CH_GRAIN,"ch_grain","CHESTITKA! grain", 5, 500, 100, 80, 0, "") \
    X(CH_DENS, "ch_dens", "CHESTITKA! density", 0.5f, 80, 14, 10, 0, "") \
    X(CH_PITCH,"ch_pitch","CHESTITKA! pitch", -12, 12, 0, 0, 0, "") \
    X(CH_MOD,  "ch_mod",  "CHESTITKA! mod dubina", 0, 1, 0.5f, 0, 0, "") \
    X(CH_QUANT,"ch_quant","CHESTITKA! quantize", 0, 6, 1, 0, 2, "Free|Semitones|Octaves|Oct + 5th|Major|Minor Pent.|Intervals") \
    X(CH_FB,   "ch_fb",   "CHESTITKA! feedback", 0, 1, 0.35f, 0, 0, "") \
    X(CH_TONE, "ch_tone", "CHESTITKA! tone", 300, 20000, 7000, 2500, 0, "") \
    X(CH_FBTYPE,"ch_fbtype","CHESTITKA! feedback tip", 0, 3, 0, 0, 2, "Reprocess|Post|Ping-Pong|Grain Repeat") \
    X(CH_LOCUT,"ch_locut","CHESTITKA! lo cut", 20, 1000, 20, 150, 0, "") \
    X(CH_HICUT,"ch_hicut","CHESTITKA! hi cut", 1000, 20000, 20000, 5000, 0, "") \
    X(CH_BLEND,"ch_blend","CHESTITKA! blend", 0, 1, 0.35f, 0, 0, "") \
    X(CH_SPREAD,"ch_spread","CHESTITKA! spread", 0, 1, 0.5f, 0, 0, "") \
    X(CH_STEREO,"ch_stereo","CHESTITKA! stereo", 0, 1, 1, 0, 2, "Mono|Stereo") \
    X(CH_FREEZE,"ch_freeze","CHESTITKA! freeze", 0, 1, 0, 0, 3, "Off|On") \
    /* ---------------- MASTER EFFECTS: CHORUS ---------------- */ \
    X(CO_ON,   "co_on",   "Chorus ukljucen", 0, 1, 0, 0, 3, "Off|On") \
    X(CO_RATE, "co_rate", "Chorus rate",   0.03f, 8, 0.45f, 1.0f, 0, "") \
    X(CO_DEPTH,"co_depth","Chorus depth",  0, 1, 0.45f, 0, 0, "") \
    X(CO_MIX,  "co_mix",  "Chorus mix",    0, 1, 0.45f, 0, 0, "") \
    X(CO_FB,   "co_fb",   "Chorus feedback", 0, 0.7f, 0.1f, 0, 0, "") \
    X(CO_WIDTH,"co_width","Chorus width",  0, 1, 0.8f, 0, 0, "") \
    /* ---------------- ARPEGGIATOR ---------------- */ \
    X(AR_ON,   "ar_on",   "Arp",           0, 1, 0, 0, 3, "Off|On") \
    X(AR_MODE, "ar_mode", "Arp mod",       0, 3, 0, 0, 2, "Up|Down|Up/Down|Random") \
    X(AR_OCT,  "ar_oct",  "Arp oktave",    1, 4, 1, 0, 1, "") \
    X(AR_SYNC, "ar_sync", "Arp tempo sync",0, 1, 1, 0, 2, "Free|Sync") \
    X(AR_DIV,  "ar_div",  "Arp rate (sync)",0, 11, 9, 0, 2, DRZ_DIVS) \
    X(AR_RATE, "ar_rate", "Arp rate (free)",0.5f, 30, 6, 4, 0, "") \
    X(AR_GATE, "ar_gate", "Arp gate",      0.05f, 1, 0.5f, 0, 0, "") \
    /* ---------------- PERFORMANCE ---------------- */ \
    X(HOLD,    "hold",    "Hold",          0, 1, 0, 0, 3, "Off|On") \
    X(BEND_UP, "bend_up", "Pitch bend gore", 0, 24, 2, 0, 1, "") \
    X(BEND_DN, "bend_dn", "Pitch bend dolje", 0, 24, 2, 0, 1, "") \
    X(MPE_ON,  "mpe_on",  "MPE",           0, 1, 0, 0, 3, "Off|On") \
    X(MPE_BEND,"mpe_bend","MPE bend opseg", 1, 96, 48, 0, 1, "") \
    X(RB_MODE, "rb_mode", "Ribbon mod",    0, 2, 1, 0, 2, "Sviranje|Bend|Mod") \
    X(RB_POS,  "rb_pos",  "Ribbon",        0, 1, 0.5f, 0, 0, "") \
    X(RB_RANGE,"rb_range","Ribbon opseg",  1, 48, 12, 0, 1, "") \
    X(TUNE,    "tune",    "Tune",       -100, 100, 0, 0, 0, "") \
    X(ANALOG,  "analog",  "Analog",        0, 1, 0.35f, 0, 0, "") \
    /* ---------------- OUTPUT / MIDI ---------------- */ \
    X(PATCH_LVL,"patch_lvl","Patch nivo",  0, 4, 1, 1, 0, "") \
    X(MASTER,  "master",  "Master",        0, 2, 1, 0.5f, 0, "") \
    X(MIDI_CH, "midi_ch", "MIDI kanal",    0, 16, 0, 0, 2, "Omni|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16") \
    X(MIDI_OUT,"midi_out","MIDI izlaz",    0, 2, 2, 0, 2, "Off|Arp|Thru+Arp")

namespace drz
{
enum ParamId
{
#define DRZ_ENUM(e, id, name, mn, mx, df, sk, ty, ch) e,
    DRZ_PARAMS(DRZ_ENUM)
#undef DRZ_ENUM
    NUM_PARAMS
};

struct ParamDef
{
    const char* id; const char* name;
    float min, max, def, skewCentre; int type; const char* choices;
};

inline const ParamDef* paramDefs()
{
    static const ParamDef defs[] = {
#define DRZ_DEF(e, id, name, mn, mx, df, sk, ty, ch) { id, name, (float) (mn), (float) (mx), (float) (df), (float) (sk), ty, ch },
        DRZ_PARAMS(DRZ_DEF)
#undef DRZ_DEF
    };
    return defs;
}

// global settings that a preset never changes (performance / routing / output)
inline bool isGlobalParam (int i)
{
    return i == MASTER || i == MIDI_CH || i == MIDI_OUT || i == MPE_ON || i == MPE_BEND || i == HOLD || i == RB_POS;
}
} // namespace drz

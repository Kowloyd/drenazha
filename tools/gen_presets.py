#!/usr/bin/env python3
"""Generates Source/Presets.cpp – 300 DRENAZHA factory presets.

Five colour categories x 60.  Every category has six sound families (10 presets each) and each
preset is built from a family recipe plus deliberate variation of waveforms, octaves, filter type,
envelopes, noise / sampler sources, flageolets, memory, lamp, space and the master effects – so
the 60 sounds of a category cover different territory instead of being copies with new names.

Patch levels come from tools/calibrate_presets.cpp (tools/trims.json): every preset is rendered
and its PATCH level set so a typical chord peaks around -6 dBFS.
  python3 tools/gen_presets.py            -> writes Source/Presets.cpp
"""
import json, os, random

HERE = os.path.dirname(os.path.abspath(__file__))
SINE, TRI, TRISAW, SAW, SQUARE, WIDE, NARROW, SAMPLE = range(8)
LADDER, DIODE, SVF, COMB, FORMANT = range(5)
PULS, GLITCH, WHITE, PINK, EM = range(5)
FLAUTA, GUDALO, ZVONO, DAH = range(4)
# divisions: 4/1 2/1 1/1 1/2 1/4. 1/4 1/4T 1/8 1/8T 1/16 1/16T 1/32
D_14, D_18, D_18T, D_116, D_116T, D_132 = 5, 7, 8, 9, 10, 11

def base():
    """a neutral, fully specified starting patch (every sound parameter set)"""
    return dict(
        o1_wave=SAW, o1_oct=0, o1_semi=0, o1_fine=0, o2_wave=TRI, o2_oct=1, o2_semi=0, o2_fine=7,
        o3_wave=SQUARE, o3_oct=0, o3_semi=0, o3_fine=-5, o3_lfo=0, o3_lforate=0.3,
        nz_src=WHITE, nz_a=0.5, nz_b=0.5, nz_c=0.3, nz_sync=1, nz_bpm=120, nz_div=D_18,
        sm_src=FLAUTA, sm_root=60, sm_start=0.1, sm_loop=0.6, sm_xfade=0.15, sm_scan=0,
        mx_o1=0.8, mx_o2=0.5, mx_o3=0.0, mx_nz=0.0, mx_sm=0.0, mx_o1on=1, mx_o2on=1, mx_o3on=1, mx_nzon=0, mx_smon=1,
        mod_mix=0, mod_osc=0, mod_flt=0, mod_whl=1,
        gl_time=0, gl_range=0, gl_mode=0,
        f_type=LADDER, f_cut=1200, f_res=0.2, f_env=0.3, f_key=0.5, f_drive=0.25, f_a=0.5, f_d=2.0, f_s=0.5, f_r=3.0,
        a_a=1.5, a_d=2.0, a_s=0.85, a_r=5.0, a_vel=0.4,
        fg_on=1, fg_scale=0, fg_thr=0.2, fg_sens=0.7, fg_max=8, fg_bow=0.35, fg_glide=0,
        mem_mix=0.25, mem_dens=10, mem_grain=0.35, mem_freeze=0,
        tb_drive=0.45, tb_heat=0.5, rv_mix=0.3, rv_size=0.6, st_width=0.7,
        ch_on=0, ch_mode=1, ch_delay=450, ch_sync=0, ch_div=8, ch_grain=100, ch_dens=14, ch_pitch=0, ch_mod=0.5,
        ch_quant=1, ch_fb=0.35, ch_tone=7000, ch_fbtype=0, ch_locut=20, ch_hicut=20000, ch_blend=0.35, ch_spread=0.5,
        ch_stereo=1, ch_freeze=0,
        co_on=0, co_rate=0.45, co_depth=0.45, co_mix=0.45, co_fb=0.1, co_width=0.8,
        ar_on=0, ar_mode=0, ar_oct=1, ar_sync=1, ar_div=D_116, ar_rate=6, ar_gate=0.5,
        bend_up=2, bend_dn=2, rb_mode=1, rb_range=12, tune=0, analog=0.35, patch_lvl=1.0)

P = []
def add(name, cat, d): P.append((name, cat, d))

def pick(rng, seq): return seq[rng.randrange(len(seq))]
def j(rng, v, amt): return v * (1 + rng.uniform(-amt, amt))

def env(d, pre, a, dec, s, r):
    d[pre + "_a"], d[pre + "_d"], d[pre + "_s"], d[pre + "_r"] = a, dec, s, r

def chest(d, **kw):
    d["ch_on"] = 1
    for k, v in kw.items(): d["ch_" + k] = v

def chorus(d, rate=0.45, depth=0.45, mix=0.45, fb=0.1, width=0.8):
    d.update(co_on=1, co_rate=rate, co_depth=depth, co_mix=mix, co_fb=fb, co_width=width)

def names(words_a, words_b):
    out = []
    for i in range(60):
        out.append(f"{words_a[i % len(words_a)]} {words_b[(i * 7 + i // len(words_a)) % len(words_b)]}")
    assert len(set(out)) == 60, "names must be unique"
    return out

# ====================================================================================== AMBER
def amber():
    rng = random.Random(101)
    nm = names(["Topla", "Jantarna", "Medena", "Lampaska", "Hrastova", "Zlatna", "Smolasta", "Sumrakna", "Bakarna", "Ilovaca"],
               ["Lampa", "Struna", "Plima", "Orgulja", "Dolina", "Svila", "Kosnica", "Vatra", "Zora", "Polja", "Peca", "Rijeka", "Krosnja"])
    out = []
    for i in range(60):
        fam = i // 10; k = i % 10
        d = base()
        d.update(analog=j(rng, 0.45, 0.4), tb_drive=j(rng, 0.55, 0.3), tb_heat=j(rng, 0.65, 0.3), rv_mix=j(rng, 0.32, 0.3))
        if fam == 0:   # warm analog pad
            d.update(o1_wave=pick(rng, [SAW, TRISAW]), o2_wave=pick(rng, [SAW, TRI, WIDE]), o2_oct=pick(rng, [0, 1]), o2_fine=rng.uniform(5, 14),
                     mx_o2=0.6, f_type=LADDER, f_cut=rng.uniform(600, 1600), f_res=rng.uniform(0.1, 0.35), f_env=rng.uniform(0.15, 0.4))
            env(d, "a", rng.uniform(1.2, 3.5), 2.5, 0.85, rng.uniform(3, 7)); env(d, "f", rng.uniform(1, 3), 3, 0.5, 4)
            if k % 3 == 0: chorus(d, rate=0.3, mix=0.35)
        elif fam == 1:  # tube drone (long)
            d.update(o1_wave=SAW, o1_oct=-1, o2_wave=pick(rng, [TRI, TRISAW]), o2_oct=0, o2_fine=rng.uniform(3, 9), o3_wave=SQUARE, o3_lfo=1,
                     o3_lforate=rng.uniform(0.05, 0.3), mod_flt=rng.uniform(0.15, 0.4), mod_whl=0, f_cut=rng.uniform(350, 900), f_res=0.3,
                     tb_drive=rng.uniform(0.6, 0.9), tb_heat=0.8, mem_mix=rng.uniform(0.25, 0.45))
            env(d, "a", rng.uniform(2, 5), 3, 0.9, rng.uniform(6, 12))
        elif fam == 2:  # bowed: sampler gudalo + flageolets
            d.update(o1_wave=TRISAW, mx_o1=0.5, o2_wave=SINE, mx_o2=0.3, mx_sm=0.75, sm_src=GUDALO, sm_start=rng.uniform(0.15, 0.4),
                     sm_loop=rng.uniform(0.3, 0.6), f_type=pick(rng, [LADDER, SVF]), f_cut=rng.uniform(1500, 3500), f_env=0.15,
                     fg_scale=pick(rng, [0, 3]), fg_glide=k % 2, fg_bow=rng.uniform(0.35, 0.6), gl_time=pick(rng, [0, 0.15, 0.3]))
            env(d, "a", rng.uniform(0.4, 1.2), 2, 0.9, rng.uniform(2, 5))
        elif fam == 3:  # warm lead / mono-feel with glide
            d.update(o1_wave=pick(rng, [SAW, SQUARE, TRISAW]), o2_wave=SAW, o2_oct=0, o2_fine=rng.uniform(-12, -4), mx_o2=0.7,
                     f_cut=rng.uniform(900, 2500), f_res=rng.uniform(0.25, 0.5), f_env=rng.uniform(0.3, 0.55), gl_time=rng.uniform(0.08, 0.35),
                     gl_mode=1, gl_range=0, tb_drive=rng.uniform(0.55, 0.8), mem_mix=0.1)
            env(d, "a", 0.01, 1.2, 0.8, 0.6); env(d, "f", 0.01, rng.uniform(0.4, 1.2), 0.3, 0.8)
            if k % 2: chest(d, mode=1, delay=rng.choice([350, 420, 520]), blend=0.25, fb=0.35, grain=120, dens=12)
        elif fam == 4:  # evolving organ (stacked octaves)
            d.update(o1_wave=SINE, o1_oct=-1, o2_wave=SINE, o2_oct=1, o2_fine=2, mx_o2=0.6, o3_wave=TRI, o3_oct=0, mx_o3=0.5,
                     f_type=SVF, f_cut=rng.uniform(2500, 6000), f_res=0.1, f_env=0.05, mem_mix=rng.uniform(0.3, 0.55), mem_grain=0.6,
                     rv_mix=rng.uniform(0.35, 0.55), rv_size=0.75)
            env(d, "a", rng.uniform(0.3, 1.5), 1, 1, rng.uniform(2, 4))
            if k % 2 == 0: chorus(d, rate=0.6, depth=0.3, mix=0.4)
        else:           # warm arp / pluck
            d.update(ar_on=1, ar_mode=pick(rng, [0, 1, 2]), ar_oct=pick(rng, [1, 2]), ar_div=pick(rng, [D_18, D_116, D_18T]),
                     ar_gate=rng.uniform(0.35, 0.7), o1_wave=pick(rng, [SAW, TRISAW, WIDE]), o2_wave=SQUARE, o2_oct=0, mx_o2=0.4,
                     f_cut=rng.uniform(500, 1200), f_res=rng.uniform(0.2, 0.45), f_env=rng.uniform(0.4, 0.7), mem_mix=0.1, rv_mix=0.25)
            env(d, "a", 0.003, rng.uniform(0.25, 0.6), 0.2, 0.4); env(d, "f", 0.002, rng.uniform(0.15, 0.4), 0.0, 0.3)
            if k % 3 == 1: chest(d, mode=1, sync=1, div=5, blend=0.3, fb=0.4)
        out.append((nm[i], "AMBER", d))
    return out

# ====================================================================================== COBALT
def cobalt():
    rng = random.Random(202)
    nm = names(["Duboki", "Tamni", "Ponocni", "Hladni", "Olovni", "Nijemi", "Daleki", "Okeanski", "Zimski", "Sumorni"],
               ["Bunar", "Rov", "Tunel", "Horizont", "Grad", "Okean", "Svod", "Ponor", "Signal", "Sjenka", "Zvonik", "Hangar", "Led"])
    out = []
    for i in range(60):
        fam = i // 10; k = i % 10
        d = base()
        d.update(analog=j(rng, 0.3, 0.4), rv_mix=j(rng, 0.5, 0.3), rv_size=j(rng, 0.8, 0.2), tb_drive=j(rng, 0.35, 0.4), tb_heat=0.4)
        if fam == 0:   # sub drone
            d.update(o1_wave=pick(rng, [SINE, TRI]), o1_oct=-2, o2_wave=SAW, o2_oct=-1, o2_fine=rng.uniform(3, 8), mx_o2=0.45, o3_wave=SQUARE,
                     o3_oct=-1, mx_o3=0.3, f_cut=rng.uniform(180, 420), f_res=rng.uniform(0.2, 0.45), f_env=0.1, mem_mix=0.2)
            env(d, "a", rng.uniform(2, 6), 3, 0.95, rng.uniform(8, 15))
        elif fam == 1: # cinematic dark pad with slow filter LFO
            d.update(o1_wave=SAW, o2_wave=SAW, o2_oct=0, o2_fine=rng.uniform(-14, -6), mx_o2=0.7, o3_lfo=1, o3_wave=TRI,
                     o3_lforate=rng.uniform(0.03, 0.12), mod_flt=rng.uniform(0.3, 0.6), mod_whl=0, f_type=pick(rng, [LADDER, SVF]),
                     f_cut=rng.uniform(300, 700), f_res=0.3, mem_mix=rng.uniform(0.3, 0.5), st_width=0.9)
            env(d, "a", rng.uniform(3, 8), 4, 0.9, rng.uniform(8, 16))
            if k % 2: chest(d, mode=5, blend=0.3, fb=0.5, grain=200, dens=8, mod=0.4, tone=3500)
        elif fam == 2: # EM-field / mains hum drones
            d.update(o1_wave=SINE, o1_oct=-1, mx_o1=0.5, o2_wave=TRI, o2_oct=0, mx_o2=0.3, mx_nzon=1, mx_nz=rng.uniform(0.2, 0.45),
                     nz_src=EM, nz_a=rng.uniform(0.2, 0.7), nz_b=rng.uniform(0.15, 0.5), nz_c=rng.uniform(0.2, 0.7),
                     f_type=SVF, f_cut=rng.uniform(800, 2200), f_res=0.2, mem_mix=0.35)
            env(d, "a", rng.uniform(1, 4), 3, 0.9, 8)
        elif fam == 3: # deep bells in the dark (sampler zvono through comb)
            d.update(o1_wave=SINE, mx_o1=0.3, o2_wave=SINE, o2_oct=2, o2_fine=3, mx_o2=0.15, mx_sm=0.8, sm_src=ZVONO, sm_start=0.0,
                     sm_loop=rng.uniform(0.4, 0.9), sm_xfade=0.0, f_type=pick(rng, [COMB, SVF]), f_cut=rng.uniform(150, 600),
                     f_res=rng.uniform(0.4, 0.7), f_env=0.0, f_key=1.0, rv_mix=0.6)
            env(d, "a", 0.005, 3, 0.6, rng.uniform(5, 10))
            chest(d, mode=pick(rng, [0, 4]), blend=0.35, fb=0.55, delay=rng.choice([800, 1200, 1600]), pitch=-12 if k % 2 else 0, quant=2)
        elif fam == 4: # low pulse bass, slow
            d.update(o1_wave=pick(rng, [WIDE, SQUARE, SAW]), o1_oct=-1, o2_wave=SINE, o2_oct=-2, mx_o2=0.6, f_cut=rng.uniform(150, 450),
                     f_res=0.35, f_env=rng.uniform(0.3, 0.5), f_drive=0.5, tb_drive=0.6, rv_mix=0.2, mem_mix=0.05,
                     gl_time=pick(rng, [0, 0.2, 0.5]), gl_range=pick(rng, [0, -12, 12]))
            env(d, "a", 0.01, 1.5, 0.7, 1.5); env(d, "f", 0.01, 0.8, 0.2, 1)
        else:          # frozen cinematic memory textures
            d.update(o1_wave=TRISAW, o2_wave=SINE, o2_oct=1, mx_o2=0.4, mx_sm=0.5, sm_src=pick(rng, [DAH, GUDALO]), f_cut=rng.uniform(600, 1500),
                     mem_mix=rng.uniform(0.55, 0.8), mem_dens=rng.uniform(6, 16), mem_grain=rng.uniform(0.5, 1.2), rv_mix=0.6)
            env(d, "a", rng.uniform(2, 5), 3, 0.85, 10)
            chest(d, mode=pick(rng, [6, 5, 0]), pitch=pick(rng, [-12, -7, -5]), quant=1, blend=0.35, fb=0.45, grain=250, dens=10)
        out.append((nm[i], "COBALT", d))
    return out

# ====================================================================================== JADE
def jade():
    rng = random.Random(303)
    nm = names(["Mahovinasti", "Zivi", "Mokri", "Kameni", "Sumski", "Travnati", "Pjeskoviti", "Korijenski", "Liscani", "Vodeni"],
               ["Dah", "Insekt", "Potok", "Kamencic", "Glas", "Organizam", "Spora", "Korijen", "Pukotina", "Krilo", "Ljuska", "Zrno", "Puz"])
    out = []
    for i in range(60):
        fam = i // 10; k = i % 10
        d = base()
        d.update(analog=j(rng, 0.5, 0.4), rv_mix=j(rng, 0.3, 0.4), mem_mix=j(rng, 0.3, 0.5))
        if fam == 0:   # breath sampler + formant
            d.update(o1_wave=TRI, mx_o1=0.35, o2_wave=SINE, o2_oct=1, mx_o2=0.2, mx_sm=0.85, sm_src=DAH, sm_loop=rng.uniform(0.3, 0.7),
                     f_type=FORMANT, f_cut=rng.uniform(300, 2000), f_res=rng.uniform(0.3, 0.6), o3_lfo=1, o3_wave=SINE,
                     o3_lforate=rng.uniform(0.1, 0.6), mod_flt=rng.uniform(0.2, 0.5), mod_whl=0)
            env(d, "a", rng.uniform(0.3, 1.5), 2, 0.8, 3)
        elif fam == 1: # rhythmic pink-noise pulses through comb (tempo synced)
            d.update(o1_wave=SINE, mx_o1=0.25, mx_o2=0.0, mx_nzon=1, mx_nz=0.75, nz_src=PULS, nz_sync=1, nz_div=pick(rng, [D_18, D_116, D_18T]),
                     nz_a=rng.uniform(0.2, 0.6), nz_b=rng.uniform(0, 0.4), nz_c=rng.uniform(0.15, 0.5), f_type=COMB, f_cut=rng.uniform(200, 900),
                     f_res=rng.uniform(0.6, 0.85), f_key=1.0, f_env=0, rv_mix=0.25)
            env(d, "a", 0.5, 2, 0.9, 2)
        elif fam == 2: # flageolet strings (pressure playing)
            d.update(o1_wave=TRISAW, o2_wave=SAW, o2_oct=0, o2_fine=-6, mx_o2=0.4, mx_sm=0.4, sm_src=GUDALO, fg_scale=pick(rng, [0, 2, 3, 4]),
                     fg_max=pick(rng, [5, 8, 12]), fg_glide=1 if k % 2 else 0, fg_thr=rng.uniform(0.1, 0.35), fg_bow=rng.uniform(0.3, 0.7),
                     f_type=SVF, f_cut=rng.uniform(1500, 4000), f_env=0.15)
            env(d, "a", rng.uniform(0.2, 0.8), 2, 0.9, 3)
        elif fam == 3: # modulated organism: osc3 + noise S&H wobble
            d.update(o1_wave=pick(rng, [SQUARE, WIDE, NARROW]), o2_wave=TRI, o2_oct=pick(rng, [0, 1]), mx_o2=0.5, o3_lfo=1, o3_wave=pick(rng, [SAW, SQUARE, TRI]),
                     o3_lforate=rng.uniform(0.5, 6), mod_mix=rng.uniform(0.3, 0.9), mod_osc=rng.uniform(0.08, 0.25), mod_flt=rng.uniform(0.2, 0.5),
                     mod_whl=0, f_type=pick(rng, [DIODE, SVF]), f_cut=rng.uniform(500, 1800), f_res=rng.uniform(0.3, 0.6))
            env(d, "a", rng.uniform(0.05, 0.8), 1.5, 0.7, 2)
        elif fam == 4: # random arp textures with sampler and grains
            d.update(ar_on=1, ar_mode=3, ar_oct=pick(rng, [2, 3]), ar_sync=1, ar_div=pick(rng, [D_116, D_116T, D_18T]), ar_gate=rng.uniform(0.2, 0.5),
                     o1_wave=SINE, mx_o1=0.5, mx_sm=0.6, sm_src=pick(rng, [ZVONO, FLAUTA]), sm_start=0.0, sm_xfade=0.0,
                     f_type=SVF, f_cut=rng.uniform(2000, 6000), rv_mix=0.35)
            env(d, "a", 0.002, rng.uniform(0.2, 0.6), 0.1, 0.6)
            chest(d, mode=pick(rng, [0, 3, 4]), blend=0.4, fb=0.4, quant=pick(rng, [2, 4, 5]), spread=0.8)
        else:          # sample-as-oscillator textures (W_SAMPLE) with scan
            d.update(o1_wave=SAMPLE, o2_wave=SAMPLE, o2_oct=pick(rng, [0, 1]), o2_fine=rng.uniform(4, 12), mx_o2=0.6, sm_src=pick(rng, [FLAUTA, GUDALO, DAH, ZVONO]),
                     sm_start=rng.uniform(0.05, 0.5), sm_scan=rng.uniform(0, 0.4), mx_sm=0.2, f_type=pick(rng, [LADDER, SVF, FORMANT]),
                     f_cut=rng.uniform(1200, 4000), f_res=0.25, mem_mix=0.35)
            env(d, "a", rng.uniform(0.1, 1.0), 2, 0.8, 3)
            if k % 2: chorus(d, rate=1.2, depth=0.3, mix=0.35)
        out.append((nm[i], "JADE", d))
    return out

# ====================================================================================== VIOLET
def violet():
    rng = random.Random(404)
    nm = names(["Eterski", "Prozirni", "Lebdeci", "Spektralni", "Svjetlosni", "Bestezinski", "Staklasti", "Mjesecev", "Daleki", "Kristalni"],
               ["Oreol", "Prizma", "Eho", "Ogledalo", "Svemir", "Mozaik", "Talas", "Halo", "Zvjezdan", "Prah", "Hor", "Sjaj", "Lebdenje"])
    out = []
    for i in range(60):
        fam = i // 10; k = i % 10
        d = base()
        d.update(analog=j(rng, 0.25, 0.4), rv_mix=j(rng, 0.6, 0.25), rv_size=j(rng, 0.9, 0.1), st_width=0.95, tb_drive=j(rng, 0.25, 0.5), tb_heat=0.3)
        if fam == 0:   # shimmer pad (CHESTITKA pitch +12)
            d.update(o1_wave=pick(rng, [TRI, SINE]), o2_wave=SINE, o2_oct=1, o2_fine=rng.uniform(2, 6), mx_o2=0.5, f_type=SVF, f_cut=rng.uniform(3000, 8000),
                     f_res=0.1, mem_mix=0.3)
            env(d, "a", rng.uniform(1.5, 4), 3, 0.9, rng.uniform(6, 12))
            chest(d, mode=6, pitch=12, quant=2, blend=rng.uniform(0.3, 0.45), fb=rng.uniform(0.45, 0.65), grain=180, dens=18, tone=9000)
            chorus(d, rate=0.25, depth=0.5, mix=0.35)
        elif fam == 1: # glass harmonics: flageolets, natural series, bright
            d.update(o1_wave=SINE, o2_wave=SINE, o2_oct=2, mx_o2=0.25, o3_wave=TRI, o3_oct=1, mx_o3=0.2, fg_scale=0, fg_max=12, fg_glide=1,
                     fg_thr=0.05, fg_sens=0.9, fg_bow=0.15, f_type=SVF, f_cut=8000, mem_mix=0.4, mx_sm=0.3, sm_src=ZVONO)
            env(d, "a", rng.uniform(0.5, 2), 2, 0.9, 8)
            chorus(d, rate=0.18, depth=0.6, mix=0.4, width=1.0)
        elif fam == 2: # spectral comb clouds
            d.update(o1_wave=SAW, o2_wave=SAW, o2_fine=rng.uniform(-20, -8), mx_o2=0.6, mx_nzon=1, mx_nz=0.3, nz_src=PINK, f_type=COMB,
                     f_cut=rng.uniform(300, 1500), f_res=rng.uniform(0.7, 0.9), f_key=1.0, mem_mix=0.5, mem_grain=0.8)
            env(d, "a", rng.uniform(2, 5), 3, 0.85, 10)
            chest(d, mode=pick(rng, [5, 2]), blend=0.3, fb=0.5, mod=0.6)
        elif fam == 3: # wide detuned spaces with chorus feedback
            d.update(o1_wave=pick(rng, [TRISAW, SAW, WIDE]), o2_wave=SAW, o2_oct=0, o2_fine=rng.uniform(8, 22), mx_o2=0.7, o3_wave=TRI, o3_oct=1,
                     mx_o3=0.3, f_cut=rng.uniform(1500, 4500), f_res=0.15)
            env(d, "a", rng.uniform(1, 3), 3, 0.9, 7)
            chorus(d, rate=rng.uniform(0.15, 0.9), depth=rng.uniform(0.4, 0.8), mix=0.5, fb=rng.uniform(0.2, 0.5), width=1.0)
        elif fam == 4: # floating memory (frozen-like, reverse grains)
            d.update(o1_wave=SINE, o2_wave=TRI, o2_oct=1, mx_o2=0.4, mx_sm=0.6, sm_src=pick(rng, [FLAUTA, DAH]), mem_mix=rng.uniform(0.6, 0.9),
                     mem_dens=rng.uniform(4, 12), mem_grain=rng.uniform(0.6, 1.4), f_type=SVF, f_cut=5000)
            env(d, "a", rng.uniform(2, 6), 3, 0.9, 14)
            chest(d, mode=4, blend=0.35, fb=0.5, grain=300, dens=6, spread=1.0)
        else:          # ethereal arpeggios (slow, wide, up/down)
            d.update(ar_on=1, ar_mode=pick(rng, [2, 0, 1]), ar_oct=pick(rng, [2, 3, 4]), ar_div=pick(rng, [D_18, D_18T, D_14]), ar_gate=0.8,
                     o1_wave=SINE, o2_wave=TRI, o2_oct=1, mx_o2=0.5, f_type=SVF, f_cut=6000, gl_time=pick(rng, [0, 0.05]))
            env(d, "a", 0.01, 0.8, 0.5, 2.5)
            chest(d, mode=pick(rng, [1, 6]), sync=1, div=pick(rng, [5, 7, 8]), pitch=pick(rng, [0, 12]), quant=2, blend=0.35, fb=0.45)
            chorus(d, rate=0.3, depth=0.5, mix=0.35)
        out.append((nm[i], "VIOLET", d))
    return out

# ====================================================================================== CRIMSON
def crimson():
    rng = random.Random(505)
    nm = names(["Zarjali", "Pokvareni", "Celicni", "Fabricki", "Rdjavi", "Bijesni", "Iskrivljeni", "Elektricni", "Gvozdeni", "Usijani"],
               ["Motor", "Valjak", "Strujni", "Cekic", "Presa", "Klip", "Zupcanik", "Kabl", "Kotao", "Lanac", "Ventil", "Bager", "Pila"])
    out = []
    for i in range(60):
        fam = i // 10; k = i % 10
        d = base()
        d.update(analog=j(rng, 0.4, 0.4), tb_drive=j(rng, 0.8, 0.2), tb_heat=j(rng, 0.6, 0.3), rv_mix=j(rng, 0.15, 0.5), mem_mix=0.05,
                 fg_on=0, f_drive=j(rng, 0.6, 0.3))
        if fam == 0:   # distorted bass / riff
            d.update(o1_wave=pick(rng, [SAW, SQUARE, NARROW]), o1_oct=-1, o2_wave=SAW, o2_oct=-1, o2_fine=rng.uniform(-15, -5), mx_o2=0.7,
                     f_type=DIODE, f_cut=rng.uniform(250, 700), f_res=rng.uniform(0.5, 0.8), f_env=rng.uniform(0.4, 0.7))
            env(d, "a", 0.002, 0.6, 0.6, 0.25); env(d, "f", 0.002, rng.uniform(0.15, 0.4), 0.1, 0.2)
        elif fam == 1: # synced noise-pulse machinery
            d.update(o1_wave=SQUARE, o1_oct=-1, mx_o1=0.6, mx_o2=0.0, mx_nzon=1, mx_nz=0.8, nz_src=PULS, nz_sync=1, nz_div=pick(rng, [D_116, D_132, D_116T]),
                     nz_a=rng.uniform(0.2, 0.5), nz_b=rng.uniform(0, 0.3), nz_c=rng.uniform(0.05, 0.3), f_type=DIODE, f_cut=rng.uniform(600, 2000), f_res=0.5)
            env(d, "a", 0.01, 1, 0.9, 0.4)
        elif fam == 2: # glitch industrial
            d.update(o1_wave=NARROW, mx_o1=0.5, o2_wave=SQUARE, o2_oct=1, o2_semi=pick(rng, [0, 7, 6]), mx_o2=0.4, mx_nzon=1, mx_nz=0.7, nz_src=GLITCH,
                     nz_a=rng.uniform(0.3, 0.8), nz_b=rng.uniform(0.3, 0.9), nz_c=rng.uniform(0.2, 0.7), f_type=pick(rng, [DIODE, COMB]),
                     f_cut=rng.uniform(800, 3000), f_res=rng.uniform(0.4, 0.75))
            env(d, "a", 0.003, 1, 0.8, 0.5)
            chest(d, mode=pick(rng, [3, 0]), fbtype=3, blend=0.35, fb=0.5, grain=40, dens=30, quant=pick(rng, [1, 6]))
        elif fam == 3: # sequenced arps, hard
            d.update(ar_on=1, ar_sync=1, ar_mode=pick(rng, [0, 1, 2, 3]), ar_oct=pick(rng, [1, 2]), ar_div=pick(rng, [D_116, D_132]), ar_gate=rng.uniform(0.25, 0.5),
                     o1_wave=pick(rng, [SAW, SQUARE]), o2_wave=SAW, o2_oct=0, o2_fine=-9, mx_o2=0.6, f_type=pick(rng, [DIODE, LADDER]),
                     f_cut=rng.uniform(400, 1200), f_res=rng.uniform(0.5, 0.8), f_env=rng.uniform(0.5, 0.8))
            env(d, "a", 0.001, 0.25, 0.1, 0.15); env(d, "f", 0.001, rng.uniform(0.08, 0.2), 0, 0.1)
            if k % 2: chest(d, mode=1, sync=1, div=pick(rng, [2, 5]), fbtype=2, blend=0.3, fb=0.45)
        elif fam == 4: # screaming lead with glide range
            d.update(o1_wave=SAW, o2_wave=SQUARE, o2_oct=0, o2_fine=rng.uniform(5, 15), mx_o2=0.7, f_type=DIODE, f_cut=rng.uniform(1200, 3500),
                     f_res=rng.uniform(0.55, 0.85), f_env=0.3, gl_time=rng.uniform(0.06, 0.25), gl_mode=1, gl_range=pick(rng, [0, -12, 7, 12]),
                     tb_drive=0.95)
            env(d, "a", 0.003, 0.8, 0.8, 0.4)
            chest(d, mode=1, delay=pick(rng, [180, 250, 333]), fbtype=2, blend=0.25, fb=0.35)
        else:          # EM electrical drones, harsh
            d.update(o1_wave=pick(rng, [NARROW, SQUARE]), o1_oct=-1, mx_o1=0.5, mx_nzon=1, mx_nz=0.6, nz_src=EM, nz_a=rng.uniform(0.6, 1.0),
                     nz_b=rng.uniform(0.5, 0.9), nz_c=rng.uniform(0.4, 0.9), f_type=pick(rng, [DIODE, LADDER]), f_cut=rng.uniform(400, 1500), f_res=0.6,
                     o3_lfo=1, o3_wave=SQUARE, o3_lforate=rng.uniform(2, 9), mod_flt=rng.uniform(0.2, 0.5), mod_whl=0)
            env(d, "a", 0.5, 2, 0.9, 2)
        out.append((nm[i], "CRIMSON", d))
    return out

def main():
    allp = amber() + cobalt() + jade() + violet() + crimson()
    assert len(allp) == 300
    trims = {}
    tp = os.path.join(HERE, "trims.json")
    if os.path.exists(tp):
        trims = json.load(open(tp))
    lines = ["// Generated by tools/gen_presets.py – do not edit by hand", "#include \"Presets.h\"", "#include <cstring>", "",
             "namespace drz {", "namespace {", "struct Ov { const char* id; float v; };"]
    for i, (name, cat, d) in enumerate(allp):
        d = dict(d)
        d["patch_lvl"] = round(trims.get(str(i), 1.0), 4)
        items = ", ".join(f"{{\"{k}\", {round(float(v), 6)!r}f}}" for k, v in d.items())
        lines.append(f"const Ov p{i}[] = {{ {items}, {{nullptr, 0}} }};")
    lines.append("const Ov* const tables[] = { " + ", ".join(f"p{i}" for i in range(300)) + " };")
    lines.append("const PresetInfo infos[] = {")
    for name, cat, d in allp:
        lines.append(f"    {{ \"{name}\", \"{cat}\" }},")
    lines.append("};")
    lines.append("} // namespace")
    lines += ["int numFactoryPresets() { return 300; }",
              "const PresetInfo& factoryPresetInfo (int i) { return infos[i < 0 ? 0 : (i > 299 ? 299 : i)]; }",
              "void applyFactoryPreset (int index, float* params)",
              "{",
              "    const ParamDef* defs = paramDefs();",
              "    for (int i = 0; i < NUM_PARAMS; ++i) params[i] = defs[i].def;",
              "    if (index < 0 || index > 299) return;",
              "    for (const Ov* o = tables[index]; o->id != nullptr; ++o)",
              "        for (int i = 0; i < NUM_PARAMS; ++i) if (std::strcmp (defs[i].id, o->id) == 0) { params[i] = o->v; break; }",
              "}",
              "} // namespace drz", ""]
    open(os.path.join(HERE, "..", "Source", "Presets.cpp"), "w").write("\n".join(lines))
    print("wrote 300 presets;", len(trims), "trims applied")

if __name__ == "__main__":
    main()

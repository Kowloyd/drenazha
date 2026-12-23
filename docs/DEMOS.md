# DRENAZHA – demo snimci

MP3 kopije (256 kbps) svih 13 snimaka su u `docs/demos/`. Originalni 24-bit WAV-ovi se renderuju ponovo komandama `drenazha_render_demos` i `render_demos2`.

Svi snimci su **24-bit / 48 kHz stereo WAV** i nastali su iz DSP jezgra DRENAZHE (`Source/dsp/SynthEngine.h`),
dakle iz istog koda koji se kompajlira u VST3 / AU / Standalone. Renderuje ih `tools/render_demos.cpp`
offline (brže od realnog vremena), sa fabričkim presetima i MIDI-jem zapisanim u tom fajlu, pa se svaki
snimak može ponoviti bit-identično. Nijesu snimljeni kroz DAW. Gdje se čuju dva ili više zvuka, to su
odvojene instance (kao dvije trake u DAW-u) sabrane bez ikakve obrade.

Završna obrada: samo pojačanje (nikad kompresija ili limiter) tako da vrh bude najviše −1 dBFS, plus 2 s fade-out
i TPDF dither na 24 bita. Izmjereni nivoi su u `levels.txt`.

| # | Fajl | Trajanje | Vrh | RMS |
|---|---|---|---|---|
| 1 | DRENAZHA_demo1_pure_synth.wav | 45 s | −2.7 dBFS | −20.1 dBFS |
| 2 | DRENAZHA_demo2_chestitka.wav | 57 s | −4.4 dBFS | −22.9 dBFS |
| 3 | DRENAZHA_demo3_chorus_off_on.wav | 23 s | −1.2 dBFS | −17.2 dBFS |
| 4 | DRENAZHA_demo4_experimental.wav | 34 s | −4.4 dBFS | −21.6 dBFS |
| 5 | DRENAZHA_demo5_master_effects.wav | 44 s | −4.3 dBFS | −20.0 dBFS |
| 6 | DRENAZHA_demo6_arp_hold.wav | 18 s | −4.4 dBFS | −23.1 dBFS |

## 1 · Čist sintisajzer (MASTER EFFECTS isključeni)

CHESTITKA! i Chorus su OFF u cijelom snimku; čuje se samo sintisajzer (oscilatori, filter, flažoleti, SJECANJE, lampa, prostor).

- **0–16 s – AMBER „Topla Lampa"**: akordi C – Am – F – G, po 4 s, velocity 92. Ljestvica 24 dB, cutoff 1.5 kHz, lampa 45 %.
- **16.5–28 s – COBALT „Tamni Ponor"**: dron C2 + G2. Cutoff se automatizuje 180 → 440 → 180 Hz (jedan luk preko 10 s).
- **29–41 s – JADE „Mokri Dah"**: kvinta E3 + B3. Channel pressure od 31 s raste do 127 i pada nazad, pa flažoleti prelaze preko harmonika (skala „Prirodni").

## 2 · CHESTITKA! (granularni delay / pitch)

Jedan zvuk, AMBER „Jantarna Krošnja", ista melodija od 16 nota ponovljena 4 puta, 96 BPM.
CHESTITKA! ON, Blend 42 %, Time SYNC, Stereo, Spread 80 %. Mijenja se samo mod:

| Vrijeme | Mod | Podjela | Grain | Density | Pitch / Quantize | Feedback |
|---|---|---|---|---|---|---|
| 0–13 s | Density | 1/8. | 90 ms | 14 /s | 0 | 45 % |
| 13–26 s | Reverse | 1/4. | 220 ms | 10 /s | 0 | 40 % |
| 26–39 s | Pitch Density | 1/4. | 160 ms | 18 /s | +12 st, Octaves (shimmer) | 55 % |
| 39–57 s | Random Pitch | 1/4. | 160 ms | 18 /s | +7 st, Minor Pent., Mod 60 % | 50 % |

## 3 · Chorus OFF pa ON

VIOLET „Lebdeći Talas", akordi Dm – B♭ – C dva puta zaredom.
**0–10 s Chorus OFF**, **11–21 s Chorus ON**: Rate 0.5 Hz, Depth 55 %, Mix 50 %, Feedback 25 %, Stereo Width 100 %.
Izmjereno: L/R korelacija pada sa 0.40 na 0.20, a odnos side/mid raste sa 0.65 na 0.82, što znači da se stereo slika jasno širi.

## 4 · Eksperimentalno

Četiri instance koje se preklapaju:
- **COBALT „Nijemi Signal"** – dron C2 cijelih 30 s (šum + SVF).
- **VIOLET „Bestežinski Halo"** – kvarte G3/D4 (4 s), pa F3/C4 (14 s). SJECANJE je na 82 %, a od 22 s je uključen **ZAMRZNI**, pa memorija nastavlja da svira zrna od onoga što je zapamtila.
- **JADE „Šumski Korijen"** – G2 od 10 s. Brzina OSC 3 LFO raste sa 0.4 na 5.4 Hz.
- **JADE „Živi Zrno"** – C4 od 18 s. Ribbon je u Bend modu, opseg ±12 st, i kreće se sinusno.

## 5 · Kompletni MASTER EFFECTS (CHESTITKA! + Chorus)

96 BPM, akordi Am – F – G – Em, po 2 takta, dva puta:
- **AMBER „Zlatna Lampa"** – arpeđator Up/Down, 2 oktave, sinhronizovan, sa **HOLD**. Akord se samo kratko pritisne, a HOLD ga drži.
  - CHESTITKA!: Density, 1/8., Feedback 40 %, Blend 35 %.
  - Chorus: 0.35 Hz, Depth 45 %, Mix 40 %, Feedback 15 %, Width 90 %.
- **AMBER „Lampaska Zora"** (pad, oktavu niže, 70 %):
  - CHESTITKA!: Pitch Density +12 st, Octaves, Blend 25 %, Feedback 50 %.
  - Chorus: Mix 45 %, Width 100 %.
- **COBALT „Olovni Bunar"** (bas, 85 %) – četvrtinke na korijenu, svaka četvrta je kvinta. Bez master efekata.

## 6 · Arpeđator + HOLD

CRIMSON „Fabrički Motor", 120 BPM, HOLD ON.
- **Akordi**: Cm se pritisne jednom u 0 s. Novi akord B♭ u 8 s zamjenjuje zaključani.
- **Smjer**: UP (0–4 s) → UP/DOWN (4–8 s) → DOWN (8–12 s) → RANDOM (12 s→).
- **Opseg**: 2 oktave do 8 s, zatim 3.
- **Kraj**: HOLD se gasi u 15.5 s i arpeđator staje.

---

# Drugi set: sedam najrazličitijih zvukova (`tools/render_demos2.cpp`)

Isti engine, isti način renderovanja i ista završna obrada (vrh najviše −1 dBFS, bez kompresije).

| # | Fajl | Preset | Šta se čuje |
|---|---|---|---|
| A1 | DRENAZHA_A1_bunar_sub_dron | COBALT „Duboki Bunar" | Minut sub drona: G1, D2, G2 i F1 jedan preko drugog. Cutoff se otvara 180 → 1080 Hz i vraća, lampa je na punoj toplini |
| A2 | DRENAZHA_A2_sjaj_dah_i_zamrznuto_sjecanje | VIOLET „Eterski Sjaj" | Sampler „Dah", tri akorda. CHESTITKA! Reverse, +12 st, Octaves, Feedback 60 %, Blend 45 %. Od 27.5 s je ZAMRZNI uključen |
| A3 | DRENAZHA_A3_glas_formant | JADE „Mahovinasti Glas" | Sample-talasi kroz formant filter. Spora linija A3–G3 preko A2. Channel pressure talasa 1–127 i diže flažolete, cutoff se kreće 0.9–3.3 kHz |
| A4 | DRENAZHA_A4_zupcanik_industrijski_ritam | CRIMSON „Žarjali Zupčanik" | 110 BPM, 8 taktova. Pulsni šum, diodni filter, lampa. Kratki akordi u sinkopiranom ritmu, cutoff 0.5 → 3 kHz u svakom taktu |
| A5 | DRENAZHA_A5_zrno_stakleni_arp | JADE „Mahovinasti Zrno" | 84 BPM. Arpeđator RANDOM, 3 oktave, HOLD (Em7 pa Dm7 u 11.4 s). CHESTITKA! Random Pitch +12, Minor Pent., Mod 70 %, 1/8. |
| A6 | DRENAZHA_A6_okean_zvona_cesalj | COBALT „Duboki Okean" | Sampler „Zvono" kroz češalj filter. Osam rijetkih akorda, rezonanca se kreće 0.55–0.90 |
| A7 | DRENAZHA_A7_motor_bas_glide | CRIMSON „Žarjali Motor" | 124 BPM, šesnaestine. Uski puls, Glide Legato 60 ms. Poniranje pitch bend-om od −12 st na kraju takta 4 i 8, cutoff sweep, rezonanca 0.7 |

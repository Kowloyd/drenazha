# DRENAZHA – DRON OSMOGLASNIK · tehnički izvještaj

Verzija 1.0.0 · fiftyONE³ · stanje na dan 23. 12. 2026.

**Oznake statusa** (koriste se dosljedno):
- ✅ = implementirano **i** provjereno automatskim testom u ovom okruženju (Linux x86-64, JUCE 8.0.4, GCC).
- 🟡 = implementirano, ali **nije testirano** u ciljnom okruženju (npr. macOS, Windows, određeni DAW).
- ⛔ = nije moguće uraditi ili provjeriti ovdje; uz svaku takvu stavku piše razlog.

U ovom izvještaju se ništa ne predstavlja kao testirano ako nije zaista pokrenuto. Logovi svih testova su u `docs/test-logs/`.

## 1. Sažetak rezultata

| Provjera | Rezultat |
|---|---|
| Build VST3 + Standalone (Linux, Release) | ✅ bez grešaka |
| Engine test (DSP, MIDI, HOLD, arp, MPE, glide, efekti, sample rate/blok, denormali, MIDI Learn) | ✅ 49 / 49 |
| Test parametara (svaki od 121 parametara mijenja zvuk ili ponašanje) | ✅ 121 / 121 |
| Fabrički preseti (300: nivo, NaN, razlikovanje) | ✅ 300 / 300, 0 duplikata |
| GUI miš → parametar (svaka kontrola, u samom pluginu) | ✅ 122 / 122 kontrole (HOLD postoji dvaput) |
| Parametri bez kontrole na GUI-ju | ✅ 0 |
| GUI zoom 50 / 75 / 100 / 125 / 150 % (veličina + hit-test) | ✅ 121 / 121 na svakom zoom-u |
| VST3 hostovan kao u DAW-u (`tools/validator`) | ✅ 165 / 165, dva uzastopna pokretanja |
| Fuzz test parametara (900 nasumičnih kombinacija svih 121 parametara, AddressSanitizer + UBSan) | ✅ 0 grešaka |
| GitHub CI – Windows (MSVC 2022): build, testovi, pluginval strictness 10 | ✅ |
| GitHub CI – Linux (Ubuntu 22.04): build, testovi, pluginval strictness 10 | ✅ (vidi §8 za jedan pad pri zatvaranju) |
| GitHub CI – macOS 15 Universal: build, testovi, pluginval, auval | ⛔ GitHub nije dodijelio Mac runner (kapacitet); posao je otkazan prije starta |
| Demo snimci (13 × 24-bit / 48 kHz, bez clippinga) | ✅ |
| macOS / AU / Logic, Windows, AAX | 🟡 / ⛔ – vidi §9 |

## 2. Arhitektura

- **Jedan izvorni kod, CMake + JUCE 8.0.4.**
  - Formati: VST3, AU, Standalone; AAX ako je zadat `DRENAZHA_AAX_SDK`.
  - macOS se po defaultu gradi kao Universal (arm64 + x86_64), minimum macOS 11.
- **DSP jezgro je u `Source/dsp`**, u namespace-u `drz`, bez ijednog JUCE zaglavlja. Isto jezgro koriste plugin, svi testovi i renderer demo snimaka.
- **Parametri su definisani u jednoj tabeli**, `ParamDefs.h` (121 parametar, X-makro). Iz nje nastaju APVTS layout, imena, opsezi, tekst vrijednosti i testovi, pa GUI, host i DSP ne mogu da se raziđu.
- **Audio nit ne alocira i ne zaključava.** Svi baferi se alociraju u `prepareToPlay`.
  - Parametri se čitaju preko atomika.
  - Korisnički sample i čišćenje memorije prelaze preko atomskih pokazivača (pending/retired), a oslobađaju se na message niti.
  - MIDI sa GUI-ja (točkovi) ulazi kroz `AbstractFifo`.
  - Pregled memorije za GUI uzima se sa `SpinLock::tryEnter`, pa se audio nit nikad ne blokira.
- **Interni rad**: glasovi, SJEĆANJE i lampa rade na 2× oversampling-u; decimacija je half-band. Host blokovi se obrađuju u komadima od najviše 1024 uzorka.
- **Lanac signala**: 8 glasova → SJEĆANJE (granularna memorija) → LAMPA (cijevna saturacija sa „zagrijavanjem") → ↓2 → PROSTOR (FDN reverb, 8 linija) → širina → **MASTER EFFECTS: CHESTITKA! → Chorus** → Patch nivo × MASTER → izlaz. Na izlazu su DC filter, metri i brojač overs-a.
- **CHESTITKA!** je originalni DSP iz projekta „Čestitka" (`Kowloyd/chestitka`): `GranularEngine.h` i `WetFilters.h` su kopirani bajt-identično. `ChestitkaFx.h` ponavlja ono što radi `CestitkaProcessor`:
  - sync podjele, equal-power blend, mono/stereo, Lo/Hi cut, svih 8 modova i 4 feedback tipa, FREEZE;
  - uključivanje i isključivanje bez klikova, sa očuvanim repovima;
  - detekciju tišine.
- **Chorus**: dvije modulisane linije sa Hermite interpolacijom i HP filterom u povratnoj petlji. Kontrole: Rate, Depth, Mix (equal-power), Feedback, Stereo Width, On/Off (glatko).

## 3. MIDI audit

| Funkcija | Status | Napomena |
|---|---|---|
| Note On/Off, velocity | ✅ | |
| Pitch bend, odvojeni opsezi BEND+ / BEND− (0–24 st) | ✅ | +2 i −24 st izmjereno tačno |
| Mod wheel (CC1) | ✅ | |
| Sustain (CC64) | ✅ | |
| Channel pressure i poly aftertouch → flažoleti | ✅ | |
| All Sound Off (CC120), Reset All (CC121), All Notes Off (CC123) | ✅ | |
| Program Change → fabrički preset 1–128 | ✅ | Bank Select se ne koristi, pa su preseti 129–300 dostupni samo iz browsera i hosta |
| MIDI kanal (Omni / 1–16) | ✅ | |
| **MPE** (lower zone, master = kanal 1) | ✅ | Prekidač ON/OFF. Po noti: bend (opseg MPE BEND do 48 st), pressure, CC74 |
| **MIDI Learn** | ✅ | Desni klik ili taster MIDI LEARN → kontrola → pomjeriti CC. Naučene kontrole imaju vidljiv prsten. Mapa se čuva u stanju projekta i vraća se. Moguće je ponovno dodjeljivanje i brisanje. CC74 na MPE kanalima se namjerno ne uči. |
| Ribbon preko MIDI Learn-a | ✅ | Ribbon se može dodijeliti bilo kom faderu ili knobu kontrolera |
| **HOLD** | ✅ | Pravi latch: drži note i nakon puštanja tipki. Novi akord, odsviran kad nijedna tipka nije pritisnuta, zamjenjuje zadržani. Gašenjem HOLD-a puštaju se samo note koje nisu fizički pritisnute. Radi i sa arpeđatorom. |
| **Arpeđator** | ✅ | ON/OFF, HOLD, UP, DOWN, UP/DOWN, RANDOM, OCTAVE 1–4, RATE (sync podjele ili slobodno u Hz), GATE, TEMPO SYNC. Na 1/16 sinhronizacija sa hostom ima 0 uzoraka greške. |
| **MIDI izlaz** | ✅ (VST3 host) | Mod Off / Arp / Thru+Arp. Svaki note-on ima note-off. CC se propušta. |
| MIDI izlaz u Logic Pro | ⛔ | Logic ne prima MIDI izlaz od instrument plugina; to je ograničenje Logic-a |
| MIDI izlaz u Ableton Live | ⛔ | Live ne prosljeđuje MIDI izlaz VST3 instrumenata |
| MIDI izlaz u Reaper, Bitwig, Cubase | 🟡 | Ovi hostovi podržavaju MIDI izlaz VST3 instrumenata, ali ovdje nisu testirani |

VST3 nema MIDI CC kao događaje. JUCE ih zato emulira preko skrivenih parametara (16 × 130), pa host prijavi ukupno 2 203 parametra. Vidljivih i automatizabilnih je 121. Ovo je potrebno da bi MIDI Learn i mod wheel radili u VST3.

## 4. Verifikacija kontrola

- **`param_test`** postavlja svaki parametar na drugu vrijednost u kontekstu u kojem taj parametar djeluje (npr. PODJELA pri uključenom PULS SYNC) i mjeri promjenu zvuka ili MIDI izlaza. Rezultat: 121 / 121.
- **GUI test** radi u samom pluginu, preko `DRENAZHA_SNAPSHOT_DIR`.
  - Za svaku kontrolu šalje stvarne mouse događaje (prevlačenje, klik na ćeliju, prebacivanje) i provjerava da se pomjerio njen parametar. Rezultat: 122 / 122.
  - Ribbon u Bend modu se vraća u sredinu kad se pusti; to je namjerno i test to provjerava.
  - Za svaki zoom provjerava da centar svake vidljive kontrole zaista pogađa tu kontrolu.
- Spisak po parametrima je u `docs/test-logs/param_test.log` i `gui_report.txt`.

## 5. Preseti

**Fabrički preseti**: 300 preseta, 60 po kategoriji.
- Kategorije: **AMBER** (topli dronovi/pad), **COBALT** (duboki, tamni), **JADE** (organski, flažoleti, sampler), **VIOLET** (lebdeći, memorija), **CRIMSON** (agresivni, arp, lampa).
- Svaka kategorija ima 6 porodica zvuka × 10 varijacija. Nastaju u `tools/gen_presets.py`.
- **Nivoi** su kalibrisani renderovanjem (`calibrate_presets`).
  - Kontrolni akord daje vrhove od −15.3 do −6.0 dBFS.
  - U VST3 hostu: 8 glasova, velocity 127, maksimum 0.884 (−1.1 dBFS).
  - Tri preseta (98, 176, 179 u numeraciji od 1) su namjerno tiša, jer su ambijentalni i ostaju tiši i sa maksimalnim trim-om ×4.
- **Razlikovanje**: otisak zvuka (spektar, envelope, stereo) za svaki par preseta.
  - Medijana udaljenosti do najbližeg je 0.227, minimum 0.052.
  - Nema parova ispod 0.05, tj. nema duplikata.

**Browser preseta**:
- kategorije, prev/next, pretraga;
- SAVE, SAVE AS, RENAME, DELETE, potvrda pri prepisivanju, RESTORE FACTORY;
- oznaka da je preset izmijenjen.

**Korisnički preseti**: XML fajlovi u `Dokumenti/fiftyONE3/DRENAZHA/Presets/*.drenazha`.

**Stanje projekta** pamti:
- parametre i trenutni preset (ime, kategorija, user ili factory);
- MIDI Learn mapu, zoom i putanju korisničkog sample-a.

Host koji ponovo izabere isti program ne briše izmjene. ✅ provjereno u VST3 hostu.

## 6. GUI

- Osnovna veličina je 1900 × 1060. Zoom je 50 / 75 / 100 / 125 / 150 %, pamti se u projektu.
- Izgled: mat topli sivi metalni panel, orahovo kućište i četkani metal. Paleta je izmjerena sa referentne fotografije, vidi `PALETTE.md`.
- **Dugmad**: originalni crni fasetirani dizajn, bez asocijacija na postojeće instrumente.
- **Displeji**: toplo bijelo pozadinsko svjetlo. Prikazuju preset, sample (talasni oblik i marker petlje), ljestvicu harmonika flažoleta, prsten memorije i temperaturu lampe.
- **Zaglavlje**: logo i „DRENAZHA" (Montserrat ExtraBold, iste visine), ispod diskretno „DRON OSMOGLASNIK". Desno su dva prava VU metra L/R (0 VU = −14 dBFS RMS, VU balistika, clip LED) i MASTER.
- **Performance sekcija**: nema tastature na ekranu. Sekcija je u donjem redu lijevo:
  - pitch i mod točkovi sa „fiftyONE³" ispod;
  - BEND+/BEND−, ribbon (Sviranje / Bend / Mod), MPE, HOLD.
- **Arpeđator** je desno od performance sekcije.
- **MASTER EFFECTS**: CHESTITKA! i CHORUS su desno.
- Sample se učitava drag-and-drop-om ili tasterom UČITAJ (WAV, AIFF, FLAC, do 60 s).
- Snimci GUI-ja za svaki zoom: `docs/gui/`.

## 7. Performanse

**Procesor** (x86-64, jedno jezgro, 48 kHz, 8 glasova drže akord, `-O2`):

| Konfiguracija | Opterećenje |
|---|---|
| Preset 1 | 7.7 % |
| + CHESTITKA! + Chorus | 7.8 % |
| Sve uključeno (flažoleti, memorija 80 %, šum) | 8.2 % |

Apple M-serija bi trebalo da bude slično ili bolje, ali to ovdje nije izmjereno 🟡.

**Memorija**: DSP jezgro zauzima 17.3 MB po instanci (izmjereno, RSS), uglavnom 10 s granularne memorije na 96 kHz, delay baferi CHESTITKE i reverb. GUI dodaje uobičajeni JUCE iznos. Binarni VST3 (Linux) ima 9.7 MB.

**Robusnost**:
- radi na 44.1 / 48 / 96 kHz i sa blokovima od 32 do 4096;
- bez NaN-a, bez denormala posle 20 s repa;
- bez visećih nota;
- bypass ne ostavlja zvuk: po izlasku iz bypass-a nema starog repa.

## 8. Izmjene napravljene tokom testiranja

- **SJEĆANJE posle sviranja**: memorija je nastavljala da svira zrna i kad se ništa ne svira. Sada se izgubi za oko 4–5 s (−40 dB), osim kad je uključen ZAMRZNI.
- **Bypass**: plugin pušta sve note i tiho pušta repove da odzvone, pa izlazak iz bypass-a počinje čisto.
- **Nivoi preseta**: 24 preseta su se sa 8 glasova na velocity 127 približavala ili prelazila 0 dBFS. Spušteni su da ostane bar 1 dB rezerve.
- **Pad pri nasumičnim parametrima (pronašao pluginval na Linux CI-ju)**:
  - chorus, reverb i češalj filter su pri rijetkim kombinacijama parametara čitali jedan uzorak van bafera, jer zaokruživanje float vrijednosti može dati indeks tačno jednak dužini bafera;
  - ispravljeno: indeks se vraća u opseg i kašnjenje se ograničava;
  - provjereno fuzz testom sa AddressSanitizer-om (`tools/fuzz_test.cpp`, 900 kombinacija, 0 grešaka), zatim pluginval na Linuxu i Windowsu.
- **Pad pri zatvaranju pluginval-a (Linux, jednom)**: posle poruke SUCCESS, pluginval se jednom srušio pri izlasku. U naredna tri CI pokretanja i u 3 pokretanja lokalnog VST3 hosta nije se ponovio. Uzrok nije utvrđen. CI sada u tom slučaju ispisuje backtrace iz core dump-a (`tools/ci/pluginval_linux.sh`).
- **GUI**:
  - UTF-8 natpis „·" u nazivima sekcija se prikazivao pogrešno; ispravljeno;
  - oba RATE dugmeta arpeđatora su bila vidljiva do prvog osvježavanja; ispravljeno;
  - dugmad su prepravljena u potpuno crni originalni dizajn.

## 9. Kompatibilnost sa DAW-ovima i platformama

| Okruženje | Status | Šta je zaista urađeno |
|---|---|---|
| VST3 na Linuxu, JUCE host (`tools/validator`) | ✅ | Skeniranje, instanciranje, layout, 3 sample rate-a × 4 bloka, 300 programa, MIDI izlaz, automatizacija, tekst ↔ vrijednost, čuvanje i vraćanje stanja, duple instance, bypass, reset, editor na 5 zoom nivoa |
| Standalone na Linuxu (virtuelni ekran) | ✅ | Pokrenut, GUI testovi prolaze |
| pluginval (strictness 10) | ✅ Windows, Linux | Pokrenut u GitHub CI-ju. Na macOS-u nije pokrenut |
| macOS Apple Silicon / Universal, VST3 + AU | 🟡 | CMake i CI (macOS 15 runner, `auval -strict`, `lipo`) su spremni. Još nije kompajlirano: ovdje nema macOS-a, a GitHub nije dodijelio Mac runner |
| Logic Pro (AU) | ⛔ | Ovdje nema macOS-a ni Logic-a. Treba pokrenuti `auval -strict -v aumu Drnz FiO3` na Mac-u |
| Ableton Live, Cubase, Reaper, Bitwig, Studio One, FL Studio | 🟡 | Nije testirano ni u jednom komercijalnom DAW-u |
| Windows VST3 + Standalone | ✅ build i automatski testovi | Kompajlirano u GitHub CI-ju (MSVC 2022, x64). Prošli su ctest (engine, parametri, preseti) i pluginval strictness 10. U Windows DAW-u nije testirano 🟡 |
| AAX / Pro Tools | ⛔ | Treba Avid AAX SDK i PACE potpisivanje (licencirano). CMake opcija postoji |
| Potpisivanje i notarizacija (macOS) | ⛔ | Treba Apple Developer nalog |

**Preporučeni prvi korak na Mac mini-ju**:
1. Pokrenuti build iz README-ja.
2. Pokrenuti `auval -strict -v aumu Drnz FiO3`.
3. Pokrenuti `ctest`.
4. Otvoriti DRENAZHU u Logic-u: učitavanje, preseti, automatizacija, snimanje i ponovno otvaranje projekta.

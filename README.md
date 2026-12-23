# DRENAZHA – DRON OSMOGLASNIK

**fiftyONE³** · osmoglasni dron sintisajzer · VST3 / AU / Standalone (AAX opciono) · Windows / macOS Universal / Linux

Jedan izvorni kod za sve platforme (JUCE 8 + CMake). DSP jezgro (`Source/dsp`) ne zavisi od JUCE-a i
odvojeno je od GUI-ja, MIDI sloja i platformskog koda; isto jezgro pokreću plugin, testovi i renderer demo snimaka.

```
drenazha/
├─ CMakeLists.txt              plugin + testovi (JUCE iz JUCE_DIR ili automatski preuzet 8.0.4)
├─ Source/
│  ├─ PluginProcessor.*        APVTS parametri, MIDI in/out, MIDI Learn, preseti, stanje, metri
│  ├─ PluginEditor.*           industrijski GUI (zoom 50–150 %), kontrole, browser preseta, VU metri
│  ├─ MidiLearn.h              lock-free MIDI Learn (CC → parametar, snimanje u stanje)
│  ├─ Presets.h / .cpp         300 fabričkih preseta (generisano iz tools/gen_presets.py)
│  └─ dsp/                     jezgro bez JUCE-a
│     ├─ ParamDefs.h           tabela svih 121 parametara (jedini izvor istine)
│     ├─ SynthEngine.h         glasovi, HOLD, arpeđator, MPE, lanac efekata, metri
│     ├─ Voice.h Oscillators.h Noise.h Sampler.h Filters.h Modulators.h
│     ├─ Memory.h (SJECANJE)   Effects.h (lampa, prostor, širina, chorus)
│     ├─ ChestitkaFx.h         adapter za CHESTITKA! DSP
│     └─ chestitka/            originalni CHESTITKA! fajlovi (GranularEngine.h, WetFilters.h) – bajt-identični
├─ Resources/                  Montserrat (OFL)
├─ tools/                      testovi, kalibracija, generator preseta, renderer demo snimaka, VST3 validator
├─ docs/                       TECHNICAL_REPORT.md, DEMOS.md, PALETTE.md, slike GUI-ja
└─ .github/workflows/build.yml CI: Windows, macOS Universal (Apple Silicon runner), Linux
```

## Preuzimanje gotovih verzija

Gotove verzije su na stranici **Releases** ovog repozitorijuma (`DRENAZHA-windows-v….zip`, `DRENAZHA-linux-v….zip`, a kad GitHub dodijeli Mac runner i `DRENAZHA-macos-universal-v….zip`). Svaku pravi CI kad se na repozitorijum postavi tag `v*`.

- **Windows**: `VST3/DRENAZHA.vst3` kopirati u `C:\Program Files\Common Files\VST3\`. `Standalone/DRENAZHA.exe` radi bez DAW-a. Verzija nije potpisana, pa Windows SmartScreen može da pita za potvrdu.
- **Linux**: `VST3/DRENAZHA.vst3` kopirati u `~/.vst3/`.

Demo snimci (MP3) su u `docs/demos/`, a njihov opis u [docs/DEMOS.md](docs/DEMOS.md).

## Build

Potrebno: CMake ≥ 3.22, C++17 kompajler, internet pri prvom konfigurisanju (CMake preuzima JUCE 8.0.4)
ili lokalni JUCE preko `-DJUCE_DIR=/putanja/do/JUCE`.

### macOS (Mac mini Apple Silicon)

```bash
xcode-select --install                     # jednom: Xcode Command Line Tools
brew install cmake ninja                   # ili CMake.app
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release          # podrazumijevano arm64 + x86_64 (Universal)
cmake --build build
# instalacija:
cp -R build/DRENAZHA_artefacts/Release/VST3/DRENAZHA.vst3       ~/Library/Audio/Plug-Ins/VST3/
cp -R build/DRENAZHA_artefacts/Release/AU/DRENAZHA.component    ~/Library/Audio/Plug-Ins/Components/
killall -9 AudioComponentRegistrar; auval -v aumu Drnz FiO3     # provjera AU
```
Samo za Apple Silicon (brži build): `-DCMAKE_OSX_ARCHITECTURES=arm64`. Za Xcode projekat: `-G Xcode`.
Za distribuciju plugin treba potpisati i notarizovati (`codesign`, `notarytool`) – to zahtijeva Apple Developer nalog.

### Windows (Visual Studio 2022)

```bat
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
:: VST3 → C:\Program Files\Common Files\VST3\
```

### Linux (Ubuntu 22.04+)

```bash
sudo apt install build-essential cmake ninja-build libasound2-dev libjack-jackd2-dev libfreetype-dev \
  libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev \
  libxrandr-dev libxrender-dev libgl1-mesa-dev
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build                        # VST3 se kopira u ~/.vst3
```
Bez ALSA/JACK/X11-ekstenzija (headless CI kontejner): `-DDRENAZHA_MINIMAL_LINUX_DEPS=ON`.

### AAX (opciono)

AAX zahtijeva Avid AAX SDK i Avid PACE potpisivanje (licencirano, nije uključeno):
`cmake -B build -DDRENAZHA_AAX_SDK=/putanja/do/aax-sdk`.

## Testovi i alati

```bash
ctest --test-dir build --output-on-failure        # engine (49), parametri (121), preseti (300)
build/drenazha_render_demos docs/demos            # demo WAV-ovi iz samog engine-a (24-bit / 48 kHz)
build/drenazha_calibrate_presets                  # ponovna kalibracija nivoa preseta → tools/trims.json
python3 tools/gen_presets.py                      # regeneriše Source/Presets.cpp
# validator: učitava gotov DRENAZHA.vst3 kao DAW (skeniranje, automatizacija, stanje, GUI na svim zoom-ovima)
cmake -S tools/validator -B build-val -DJUCE_DIR=<JUCE> && cmake --build build-val
build-val/drenazha_validator_artefacts/Release/drenazha_validator ~/.vst3/DRENAZHA.vst3 /tmp/drz-shots
```

Rezultati i otvorene stavke: [docs/TECHNICAL_REPORT.md](docs/TECHNICAL_REPORT.md).

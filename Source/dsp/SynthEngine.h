// DRENAZHA – the complete engine (framework independent: used by the plugin, the tests and the
// offline demo renderer, so the demos are the plugin's own audio).
//
//  MIDI ─► HOLD / ARP ─► 8 voices (2x oversampled) ─► + SJECANJE ─► LAMPA ─► ↓2 ─► PROSTOR
//        ─► SIRINA ─► MASTER EFFECTS: CHESTITKA! ─► CHORUS ─► patch level × MASTER ─► out
#pragma once
#include "Voice.h"
#include "Noise.h"
#include "Memory.h"
#include "Effects.h"
#include "ChestitkaFx.h"
#include "Decimator.h"
#include "Arpeggiator.h"
#include <vector>
#include <atomic>
#include <memory>

namespace drz
{
struct MidiMsg { int offset; uint8_t b0, b1, b2; };

class SynthEngine
{
public:
    static constexpr int kVoices = 8, kOS = 2;
    float params[NUM_PARAMS];

    SynthEngine() { setDefaults(); for (int k = 0; k < 4; ++k) builtins[k] = std::make_unique<SampleData> (builtin::make (k, 48000.0f)); }
    ~SynthEngine()
    {
        delete userSample;
        delete pendingUser.exchange (nullptr);
        delete retiredUser.exchange (nullptr);
    }

    void setDefaults() { const ParamDef* d = paramDefs(); for (int i = 0; i < NUM_PARAMS; ++i) params[i] = d[i].def; }

    void prepare (double hostRate, int maxBlock)
    {
        fsHost = (float) hostRate; fsInt = fsHost * kOS; maxChunk = maxBlock;
        for (int i = 0; i < kVoices; ++i) voices[i].init (i, fsInt);
        noise.setSampleRate (fsInt);
        memory.prepare (fsInt);
        tube.setSampleRate (fsInt);
        decL.reset(); decR.reset();
        reverb.setSampleRate (fsHost);
        chorus.setSampleRate (fsHost);
        chestitka.prepare (hostRate, maxBlock);
        arp.setSampleRate (hostRate);
        const size_t ni = (size_t) maxBlock * kOS + 64;
        bufL.assign (ni, 0.0f); bufR.assign (ni, 0.0f); mono.assign (ni, 0.0f); noiseBuf.assign (ni, 0.0f);
        hostL.assign ((size_t) maxBlock + 8, 0.0f); hostR.assign ((size_t) maxBlock + 8, 0.0f);
        dcL.setCutoff (6.0f, fsHost); dcR.setCutoff (6.0f, fsHost);
        vol = params[MASTER] * params[PATCH_LVL];
        events.reserve (2048); arpEvents.reserve (512); sustained.reserve (128); physical.reserve (128); holdNotes.reserve (128);
        modRng.seed (0xA5A5u);
        allNotesOff (true);
    }

    void setTransport (double bpm_, double ppq_, bool playing_) { bpm = bpm_ > 0 ? bpm_ : 120.0; hostPpq = ppq_; playing = playing_; }

    // ---------------------------------------------------------------- sampler / memory requests
    // message thread: hand over a new user sample (ownership passes to the engine)
    void setUserSample (SampleData* s) { delete pendingUser.exchange (s); }
    // message thread: delete what the audio thread has retired
    void collectGarbage() { delete retiredUser.exchange (nullptr); }
    bool hasUserSample() const { return userSampleLoaded.load(); }
    void requestMemoryClear() { memClearReq = true; }
    void requestMemoryPlant() { memPlantReq = true; }
    void setRibbonTouch (bool t) { ribbonTouch = t; }

    // ---------------------------------------------------------------- main entry
    void process (float* outL, float* outR, int n, const std::vector<MidiMsg>& midiIn, std::vector<MidiMsg>& midiOut)
    {
        // pick up a new user sample (lock-free hand-over)
        if (SampleData* s = pendingUser.exchange (nullptr))
        {
            SampleData* old = userSample; userSample = s; userSampleLoaded = true;
            if (old) { delete retiredUser.exchange (old); }
        }
        if (memClearReq.exchange (false)) memory.clear();
        if (memPlantReq.exchange (false)) if (const SampleData* sd = currentSample()) memory.plant (*sd);

        const bool arpOn = params[AR_ON] > 0.5f;
        const bool hold = params[HOLD] > 0.5f;
        const int  chSel = (int) params[MIDI_CH];
        const int  outMode = (int) params[MIDI_OUT];
        mpe = params[MPE_ON] > 0.5f;
        arp.syncLatch (hold && arpOn);
        events.clear(); arpEvents.clear();

        if (arpOn != arpWasOn)
        {
            arp.releaseAll (0, arpEvents); arp.clear();
            allNotesOff (false);
            if (arpOn) for (int nt : physical) arp.keyDown (nt, 100, hold);
            arpWasOn = arpOn;
        }
        if (hold != holdWasOn)
        {
            if (! hold) releaseHeldNotPhysical();
            holdWasOn = hold;
        }

        int arpStart = -1;
        for (auto& m : midiIn)
        {
            const uint8_t st = m.b0 & 0xF0;
            const bool channelMsg = st >= 0x80 && st <= 0xE0;
            const bool forUs = ! channelMsg || mpe || chSel == 0 || (m.b0 & 0x0F) == chSel - 1;
            const bool isOn = st == 0x90 && m.b2 > 0, isOff = st == 0x80 || (st == 0x90 && m.b2 == 0);
            const bool isNote = isOn || isOff;
            if (outMode == 2 && ! (isNote && arpOn)) midiOut.push_back (m);
            if (! forUs) continue;
            if (isNote && arpOn)
            {
                if (isOn) { if (! arp.hasNotes() && arpStart < 0) arpStart = m.offset; arp.keyDown (m.b1, m.b2, hold); physicalAdd (m.b1); }
                else { arp.keyUp (m.b1, hold); physicalRemove (m.b1); }
                continue;
            }
            if (st == 0xB0 && (m.b1 == 120 || m.b1 == 123) && arpOn) { arp.releaseAll (m.offset, arpEvents); arp.clear(); }
            events.push_back (m);
        }
        if (arpOn)
        {
            static const int modeMap[4] = { 0, 1, 2, 5 };
            const bool sync = params[AR_SYNC] > 0.5f;
            const double stepBeats = sync ? divisionToBeats ((int) params[AR_DIV]) : 2.0 / std::max (0.1f, params[AR_RATE]);
            arp.process (n, sync ? bpm : 120.0, hostPpq, sync && playing, modeMap[(int) clampf (params[AR_MODE], 0, 3)],
                         (int) params[AR_OCT], stepBeats, params[AR_GATE], 0.0f, arpEvents, std::max (0, arpStart));
        }
        for (auto& e : arpEvents)
        {
            MidiMsg m { std::min (std::max (e.offset, 0), n - 1), (uint8_t) (e.on ? 0x90 : 0x80), (uint8_t) e.note,
                        (uint8_t) (e.on ? std::max (1, e.vel) : 0) };
            events.push_back (m);
            if (outMode >= 1) midiOut.push_back (m);
        }
        std::stable_sort (events.begin(), events.end(), [] (const MidiMsg& a, const MidiMsg& b) { return a.offset < b.offset; });
        std::stable_sort (midiOut.begin(), midiOut.end(), [] (const MidiMsg& a, const MidiMsg& b) { return a.offset < b.offset; });

        meterPeakL = meterPeakR = 0; meterSumL = meterSumR = 0; meterN = n; overCount = 0;
        int pos = 0; size_t ei = 0;
        while (pos < n)
        {
            while (ei < events.size() && events[ei].offset <= pos) handleMidi (events[ei++], arpOn);
            int end = n;
            if (ei < events.size()) end = std::min (n, std::max (pos + 1, events[ei].offset));
            renderChunk (outL + pos, outR + pos, end - pos);
            pos = end;
        }
        while (ei < events.size()) handleMidi (events[ei++], arpOn);
    }

    void panic (std::vector<MidiMsg>* midiOut = nullptr)
    {
        arpEvents.clear(); arp.releaseAll (0, arpEvents); arp.clear();
        if (midiOut && (int) params[MIDI_OUT] >= 1)
            for (auto& e : arpEvents) if (! e.on) midiOut->push_back ({ 0, 0x80, (uint8_t) e.note, 0 });
        allNotesOff (false);
        physical.clear(); holdNotes.clear();
        bend = 0; chanPressure = 0; cc74 = 0;
        for (int c = 0; c < 16; ++c) { ctx.chBend[c] = ctx.chPressure[c] = ctx.chTimbre[c] = 0; }
    }

    void allNotesOff (bool hard)
    {
        for (auto& v : voices) { if (hard) v.kill(); else v.noteOff(); }
        sustained.clear(); sustain = false; ribbonOn = false;
    }

    // ---------------------------------------------------------------- state for GUI / tests
    int   activeVoices() const { int c = 0; for (auto& v : voices) c += v.isActive(); return c; }
    float voiceLevel (int i) const { return voices[i].meterLevel(); }
    float voiceHarmonic (int i) const { return voices[i].flageoletHarmonic(); }
    float tubeTemperature() const { return tube.temperature(); }
    float memoryFill() const { return memory.fillLevel(); }
    float memoryWritePos() const { return memory.writePos(); }
    void  memoryOverview (float* out, int bins) const { memory.overview (out, bins); }
    uint32_t chestitkaGrains() const { return chestitka.grainCount(); }
    bool  holdActive() const { return params[HOLD] > 0.5f; }
    int   heldNoteCount() const { return (int) holdNotes.size(); }

    float meterPeakL = 0, meterPeakR = 0; double meterSumL = 0, meterSumR = 0; int meterN = 0; long overCount = 0;

private:
    Voice voices[kVoices];
    VoiceContext ctx;
    NoiseOsc noise; GrainMemory memory; Tube tube; Decimator2x decL, decR; FdnReverb reverb;
    StereoChorus chorus; ChestitkaFx chestitka; Arpeggiator arp; OnePoleHP dcL, dcR;
    std::unique_ptr<SampleData> builtins[4];
    SampleData* userSample = nullptr;
    std::atomic<SampleData*> pendingUser { nullptr }, retiredUser { nullptr };
    std::atomic<bool> userSampleLoaded { false }, memClearReq { false }, memPlantReq { false }, ribbonTouch { false };
    std::vector<float> bufL, bufR, mono, noiseBuf, hostL, hostR;
    std::vector<MidiMsg> events; std::vector<NoteEvent> arpEvents;
    std::vector<int> sustained, physical, holdNotes;
    float fsHost = 48000, fsInt = 96000, vol = 1.0f, lastChunkPeak = 0;
    double bpm = 120, hostPpq = 0, ppqChunk = 0; bool playing = false, arpWasOn = false, holdWasOn = false, sustain = false, mpe = false;
    int maxChunk = 512;
    uint64_t stamp = 1; float lastPitch = 60;
    float modWheel = 0, bend = 0, chanPressure = 0, cc74 = 0;
    bool ribbonOn = false;
    float o3Phase = 0, modSH = 0, modSHTarget = 0; Rng modRng;

    const SampleData* currentSample() const
    {
        const int src = (int) params[SM_SRC];
        if (src >= 4) return userSample ? userSample : builtins[0].get();
        return builtins[std::max (0, src)].get();
    }

    static float panFor (int i)
    {
        static const float pans[8] = { -0.6f, 0.6f, -0.25f, 0.25f, -0.45f, 0.45f, -0.1f, 0.1f };
        return pans[i & 7];
    }

    void physicalAdd (int n) { if (std::find (physical.begin(), physical.end(), n) == physical.end()) physical.push_back (n); }
    void physicalRemove (int n) { physical.erase (std::remove (physical.begin(), physical.end(), n), physical.end()); }

    // ---------------------------------------------------------------- MIDI
    void handleMidi (const MidiMsg& m, bool arpOn)
    {
        const uint8_t st = m.b0 & 0xF0; const int ch = m.b0 & 0x0F;
        const bool member = mpe && ch != 0;
        switch (st)
        {
            case 0x90: if (m.b2 > 0) { noteOn (m.b1, ch, m.b2 / 127.0f, arpOn); break; } [[fallthrough]];
            case 0x80: noteOff (m.b1, ch, arpOn); break;
            case 0xA0: for (auto& v : voices) if (v.isActive() && v.getNote() == m.b1) v.setPolyPressure (m.b2 / 127.0f); break;
            case 0xD0: if (member) ctx.chPressure[ch] = m.b1 / 127.0f; else chanPressure = m.b1 / 127.0f; break;
            case 0xE0:
            {
                const float v = (((m.b2 << 7) | m.b1) - 8192) / 8192.0f;
                if (member) ctx.chBend[ch] = v * params[MPE_BEND];
                else bend = v;
                break;
            }
            case 0xB0:
                switch (m.b1)
                {
                    case 1:  modWheel = m.b2 / 127.0f; break;
                    case 64: sustain = m.b2 >= 64; if (! sustain) releaseSustained(); break;
                    case 74: if (member) ctx.chTimbre[ch] = (m.b2 - 64) / 64.0f; else cc74 = (m.b2 - 64) / 64.0f; break;
                    case 120: allNotesOff (true); arp.clear(); physical.clear(); holdNotes.clear(); break;
                    case 123: allNotesOff (false); arp.clear(); physical.clear(); holdNotes.clear(); break;
                    case 121:
                        modWheel = 0; chanPressure = 0; bend = 0; cc74 = 0;
                        for (int c = 0; c < 16; ++c) ctx.chBend[c] = ctx.chPressure[c] = ctx.chTimbre[c] = 0;
                        break;
                    default: break;
                }
                break;
            default: break;
        }
    }

    int polyCount() const { return ribbonOn ? kVoices - 1 : kVoices; }

    Voice* findVoiceFor (int note, int ch)
    {
        const int poly = polyCount();
        for (int i = 0; i < poly; ++i) if (voices[i].isActive() && voices[i].getNote() == note && (! mpe || voices[i].getChannel() == ch)) return &voices[i];
        for (int i = 0; i < poly; ++i) if (! voices[i].isActive()) return &voices[i];
        Voice* best = nullptr;
        for (int i = 0; i < poly; ++i) if (voices[i].isReleasing() && (! best || voices[i].getAge() < best->getAge())) best = &voices[i];
        if (best) return best;
        for (int i = 0; i < poly; ++i) if (! best || voices[i].getAge() < best->getAge()) best = &voices[i];
        return best;
    }

    void fillCtx()
    {
        ctx.p = params; ctx.fs = fsInt; ctx.mpe = mpe;
        ctx.voiceGain = 0.25f;                                   // 0.5 * sqrt (2 / 8): eight voices of headroom
        const float b = bend;
        ctx.bendSemis = b >= 0 ? b * params[BEND_UP] : b * params[BEND_DN];
        ctx.chanPressure = chanPressure; ctx.cc74 = cc74;
        const int rbMode = (int) params[RB_MODE];
        const float rb = params[RB_POS];
        ctx.ribbonSemis = rbMode == 1 ? (rb - 0.5f) * 2.0f * params[RB_RANGE] : 0.0f;
        ctx.modWheel = rbMode == 2 ? std::max (modWheel, rb) : modWheel;
        ctx.sample = currentSample();
    }

    void noteOn (int note, int ch, float vel, bool fromArp)
    {
        fillCtx();
        const bool hold = params[HOLD] > 0.5f;
        if (! fromArp)
        {
            // HOLD: a new chord (pressed with no key down) replaces the held one
            if (hold && physical.empty() && ! holdNotes.empty())
            {
                for (int h : holdNotes) releaseNote (h, -1);
                holdNotes.clear();
            }
            physicalAdd (note);
        }
        sustained.erase (std::remove (sustained.begin(), sustained.end(), note), sustained.end());
        holdNotes.erase (std::remove (holdNotes.begin(), holdNotes.end(), note), holdNotes.end());

        // glide: Uvijek = every note, Legato = only while another key is held. RANGE ≠ 0 starts
        // that many semitones away, RANGE = 0 starts from the previous note.
        const bool glideOn = params[GL_TIME] > 0.002f;
        const bool legatoOk = params[GL_MODE] < 0.5f || physical.size() > 1 || anyGate();
        const int range = (int) params[GL_RANGE];
        const float start = range != 0 ? (float) (note + range) : lastPitch;
        Voice* v = findVoiceFor (note, ch);
        v->noteOn (note, ch, vel, start, glideOn && legatoOk, panFor ((int) (v - voices)) * params[ST_WIDTH], stamp++, ctx);
        lastPitch = (float) note;
    }

    bool anyGate() const { for (auto& v : voices) if (v.isGateOn()) return true; return false; }

    void noteOff (int note, int ch, bool fromArp)
    {
        if (! fromArp) physicalRemove (note);
        if (params[HOLD] > 0.5f && ! fromArp)
        {
            if (std::find (holdNotes.begin(), holdNotes.end(), note) == holdNotes.end()) holdNotes.push_back (note);
            return;
        }
        if (sustain) { sustained.push_back (note); return; }
        releaseNote (note, mpe ? ch : -1);
    }

    void releaseNote (int note, int ch)
    {
        const int poly = polyCount();
        for (int i = 0; i < poly; ++i)
            if (voices[i].isGateOn() && voices[i].getNote() == note && (ch < 0 || voices[i].getChannel() == ch))
                voices[i].noteOff();
    }

    void releaseSustained() { for (int n : sustained) releaseNote (n, -1); sustained.clear(); }

    void releaseHeldNotPhysical()
    {
        for (int n : holdNotes)
            if (std::find (physical.begin(), physical.end(), n) == physical.end())
            {
                if (sustain) sustained.push_back (n); else releaseNote (n, -1);
            }
        holdNotes.clear();
    }

    // ribbon in "Sviranje" mode plays its own (last) voice with a continuous pitch
    void updateRibbonVoice()
    {
        const bool want = (int) params[RB_MODE] == 0 && ribbonTouch.load();
        const float pitch = 60.0f + (params[RB_POS] - 0.5f) * params[RB_RANGE];
        Voice& v = voices[kVoices - 1];
        if (want && ! ribbonOn)
        {
            fillCtx();
            v.noteOn ((int) std::lround (pitch), 0, 0.8f, pitch, false, 0.0f, stamp++, ctx);
            ribbonOn = true;
        }
        if (ribbonOn) v.setPitchDirect (pitch);
        if (! want && ribbonOn) { v.noteOff(); ribbonOn = false; }
    }

    // ---------------------------------------------------------------- audio
    void updateModSource (int len)
    {
        // OSC 3 in LFO mode (its waveform at OSC 3 LFO rate) mixed with smoothed random (noise S&H)
        float lfo = 0;
        if (params[O3_LFO] > 0.5f)
        {
            o3Phase += params[O3_LFORATE] * (float) len / fsInt; o3Phase -= std::floor (o3Phase);
            const float p = o3Phase;
            switch ((int) params[O3_WAVE])
            {
                case W_SINE: case W_SAMPLE: lfo = std::sin (kTwoPi * p); break;
                case W_TRI: lfo = p < 0.5f ? 4 * p - 1 : 3 - 4 * p; break;
                case W_TRISAW: lfo = 0.5f * (p < 0.5f ? 4 * p - 1 : 3 - 4 * p) + 0.5f * (2 * p - 1); break;
                case W_SAW: lfo = 2 * p - 1; break;
                case W_SQUARE: lfo = p < 0.5f ? 1.0f : -1.0f; break;
                case W_WIDE: lfo = p < 0.3f ? 1.0f : -1.0f; break;
                default: lfo = p < 0.1f ? 1.0f : -1.0f; break;
            }
        }
        const float shRate = 2.0f + params[O3_LFORATE] * 2.0f;
        if (modRng.uni() < shRate * (float) len / fsInt) modSHTarget = modRng.bi();
        modSH += (modSHTarget - modSH) * std::min (1.0f, 12.0f * (float) len / fsInt);
        const float mx = params[MOD_MIX];
        ctx.modSource = lfo * (1.0f - mx) + modSH * mx;
    }

    void renderChunk (float* outL, float* outR, int n)
    {
        fillCtx();
        updateRibbonVoice();
        const int ni = n * kOS;
        std::fill (bufL.begin(), bufL.begin() + ni, 0.0f);
        std::fill (bufR.begin(), bufR.begin() + ni, 0.0f);

        // OSC 4 (shared, not pitched)
        const bool noiseUsed = params[MX_NZON] > 0.5f && params[MX_NZ] > 0.0005f;
        if (noiseUsed)
            noise.render (noiseBuf.data(), ni, (int) params[NZ_SRC], params[NZ_A], params[NZ_B], params[NZ_C],
                          params[NZ_SYNC] > 0.5f, params[NZ_BPM], divisionToBeats ((int) params[NZ_DIV]), hostPpq, bpm, playing);
        ctx.noise = noiseUsed ? noiseBuf.data() : nullptr;

        int pos = 0; bool anyActive = false;
        while (pos < ni)
        {
            const int len = std::min (Voice::kCtrl, ni - pos);
            updateModSource (len);
            if (ctx.noise) ctx.noise = noiseBuf.data() + pos;
            for (auto& v : voices) { v.render (bufL.data() + pos, bufR.data() + pos, len, ctx); anyActive |= v.isActive(); }
            pos += len;
        }
        hostPpq += n / fsHost * bpm / 60.0;

        // SJECANJE: record what the voices play, add grains
        for (int i = 0; i < ni; ++i) mono[(size_t) i] = 0.5f * (bufL[(size_t) i] + bufR[(size_t) i]);
        memory.process (mono.data(), bufL.data(), bufR.data(), ni, anyActive && params[MEM_FREEZE] < 0.5f, params[MEM_FREEZE] >= 0.5f,
                        params[MEM_MIX], params[MEM_DENS], params[MEM_GRAIN]);

        // LAMPA (at the oversampled rate)
        tube.process (bufL.data(), bufR.data(), ni, params[TB_DRIVE], params[TB_HEAT]);

        // ↓2
        float* L = hostL.data(); float* R = hostR.data();
        for (int i = 0; i < n; ++i) { L[i] = decL.process (bufL[(size_t) (2 * i)], bufL[(size_t) (2 * i + 1)]); R[i] = decR.process (bufR[(size_t) (2 * i)], bufR[(size_t) (2 * i + 1)]); }

        // PROSTOR, SIRINA
        reverb.process (L, R, n, params[RV_MIX], params[RV_SIZE]);
        stereoWidth (L, R, n, params[ST_WIDTH]);

        // MASTER EFFECTS: CHESTITKA! → CHORUS
        ChestitkaFx::Params cp;
        cp.on = params[CH_ON] > 0.5f; cp.sync = params[CH_SYNC] > 0.5f; cp.stereo = params[CH_STEREO] > 0.5f;
        cp.freeze = params[CH_FREEZE] > 0.5f; cp.mode = (int) params[CH_MODE]; cp.quant = (int) params[CH_QUANT];
        cp.fbType = (int) params[CH_FBTYPE]; cp.division = (int) params[CH_DIV]; cp.delayMs = params[CH_DELAY];
        cp.grainMs = params[CH_GRAIN]; cp.density = params[CH_DENS]; cp.pitch = params[CH_PITCH]; cp.mod = params[CH_MOD];
        cp.feedback = params[CH_FB]; cp.toneHz = params[CH_TONE]; cp.loCut = params[CH_LOCUT]; cp.hiCut = params[CH_HICUT];
        cp.blend = params[CH_BLEND]; cp.spread = params[CH_SPREAD];
        chestitka.process (L, R, n, cp, bpm);
        chorus.process (L, R, n, params[CO_ON] > 0.5f, params[CO_RATE], params[CO_DEPTH], params[CO_MIX], params[CO_FB], params[CO_WIDTH]);

        // output: patch level × master, smoothed; no hidden limiter (overs are metered)
        const float volTarget = params[MASTER] * params[PATCH_LVL];
        const float ks = 1.0f - std::exp (-1.0f / (0.02f * fsHost));
        if (lastChunkPeak < 1.0e-4f) vol = volTarget;
        float chunkPeak = 0;
        for (int i = 0; i < n; ++i)
        {
            vol += ks * (volTarget - vol);
            const float l = dcL.process (L[i]) * vol, r = dcR.process (R[i]) * vol;
            outL[i] = l; outR[i] = r;
            const float al = std::fabs (l), ar = std::fabs (r);
            chunkPeak = std::max (chunkPeak, std::max (al, ar));
            meterPeakL = std::max (meterPeakL, al); meterPeakR = std::max (meterPeakR, ar);
            meterSumL += (double) l * l; meterSumR += (double) r * r;
            if (al > 1.0f || ar > 1.0f) ++overCount;
        }
        lastChunkPeak = chunkPeak;
    }
};
} // namespace drz

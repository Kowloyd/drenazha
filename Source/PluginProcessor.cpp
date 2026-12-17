#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace drz;

// ---------------------------------------------------------------------------------------------
juce::String DrenazhaProcessor::formatValue (int index, float v)
{
    const ParamDef& d = paramDefs()[index];
    const juce::String id (d.id);
    if (d.type == 2 || d.type == 3)
    {
        auto items = juce::StringArray::fromTokens (d.choices, "|", "");
        return items[juce::jlimit (0, items.size() - 1, (int) std::lround (v))];
    }
    if (id == "sm_root")
    {
        static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const int n = (int) std::lround (v);
        return juce::String (names[n % 12]) + juce::String (n / 12 - 1);
    }
    if (d.type == 1)
    {
        const int iv = (int) std::lround (v);
        if (id == "bend_dn") return juce::String (-iv) + " st";
        if (id == "bend_up" || id == "gl_range" || id == "mpe_bend" || id == "rb_range") return (iv > 0 && id != "mpe_bend" && id != "rb_range" ? "+" : "") + juce::String (iv) + " st";
        return (iv > 0 && (id.endsWith ("oct") || id.endsWith ("semi")) ? "+" : "") + juce::String (iv);
    }
    auto hz = [] (float f) { return f >= 1000 ? juce::String (f / 1000.0f, f >= 10000 ? 1 : 2) + " kHz" : juce::String ((int) std::lround (f)) + " Hz"; };
    if (id == "f_cut" || id == "ch_tone" || id == "ch_locut" || id == "ch_hicut") return hz (v);
    if (id == "o3_lforate" || id == "co_rate" || id == "ar_rate") return juce::String (v, v < 1 ? 2 : 1) + " Hz";
    if (id.endsWith ("fine") || id == "tune") return (v > 0 ? "+" : "") + juce::String ((int) std::lround (v)) + " ct";
    if (id == "ch_pitch") return (v > 0 ? "+" : "") + juce::String (v, 1) + " st";
    if (id == "ch_delay" || id == "ch_grain") return juce::String ((int) std::lround (v)) + " ms";
    if (id == "ch_dens" || id == "mem_dens") return juce::String (v, 1) + " /s";
    if (id == "nz_bpm") return juce::String ((int) std::lround (v)) + " BPM";
    const bool isTime = id == "gl_time" || id == "mem_grain" || id == "a_a" || id == "a_d" || id == "a_r" || id == "f_a" || id == "f_d" || id == "f_r";
    if (isTime) return v < 1.0f ? juce::String ((int) std::lround (v * 1000.0f)) + " ms" : juce::String (v, 2) + " s";
    if (id == "master" || id == "patch_lvl")
    {
        if (v < 0.001f) return "-inf dB";
        float db = juce::Decibels::gainToDecibels (v, -60.0f);
        if (std::abs (db) < 0.05f) db = 0.0f;
        return (db > 0 ? "+" : "") + juce::String (db, 1) + " dB";
    }
    if (d.min < 0) return (v > 0 ? "+" : "") + juce::String ((int) std::lround (v * 100.0f)) + " %";
    return juce::String ((int) std::lround ((v - d.min) / (d.max - d.min) * 100.0f)) + " %";
}

static float parseValue (int index, const juce::String& text)
{
    const ParamDef& d = paramDefs()[index];
    const juce::String id (d.id), t = text.trim().toLowerCase();
    float v = t.retainCharacters ("0123456789.-+").getFloatValue();
    if (id == "master" || id == "patch_lvl") return t.contains ("inf") ? 0.0f : juce::Decibels::decibelsToGain (v);
    if (t.endsWith ("khz") || t.endsWith ("k")) v *= 1000.0f;
    else if (t.endsWith ("ms") && (id.endsWith ("_a") || id.endsWith ("_d") || id.endsWith ("_r") || id == "gl_time" || id == "mem_grain")) v *= 0.001f;
    else if (t.endsWith ("%")) v = d.min + v * 0.01f * (d.max - d.min);
    return juce::jlimit (d.min, d.max, v);
}

juce::AudioProcessorValueTreeState::ParameterLayout DrenazhaProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const ParamDef* defs = paramDefs();
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const ParamDef& d = defs[i];
        const juce::ParameterID pid (d.id, 1);
        if (d.type == 2 || d.type == 3)
        {
            auto items = juce::StringArray::fromTokens (d.choices, "|", "");
            layout.add (std::make_unique<juce::AudioParameterChoice> (pid, d.name, items, (int) d.def));
        }
        else if (d.type == 1)
        {
            layout.add (std::make_unique<juce::AudioParameterInt> (pid, d.name, (int) d.min, (int) d.max, (int) d.def,
                juce::AudioParameterIntAttributes().withStringFromValueFunction ([i] (int v, int) { return formatValue (i, (float) v); })));
        }
        else
        {
            juce::NormalisableRange<float> r (d.min, d.max);
            if (d.skewCentre > 0) r.setSkewForCentre (d.skewCentre);
            layout.add (std::make_unique<juce::AudioParameterFloat> (pid, d.name, r, d.def,
                juce::AudioParameterFloatAttributes()
                    .withStringFromValueFunction ([i] (float v, int) { return formatValue (i, v); })
                    .withValueFromStringFunction ([i] (const juce::String& t) { return parseValue (i, t); })));
        }
    }
    return layout;
}

// ---------------------------------------------------------------------------------------------
DrenazhaProcessor::DrenazhaProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DRENAZHA", createLayout())
{
    const ParamDef* defs = paramDefs();
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        raw[(size_t) i] = apvts.getRawParameterValue (defs[i].id);
        paramPtrs[(size_t) i] = apvts.getParameter (defs[i].id);
        ccOverride[(size_t) i].store (-1.0f);
        jassert (raw[(size_t) i] != nullptr);
        paramPtrs[(size_t) i]->addListener (this);
    }
    for (auto& v : voiceLevels) v.store (0.0f);
    for (auto& v : voiceHarmonics) v.store (0.0f);
    overview.assign (180, 0.0f);
    midiIn.reserve (1024); midiOut.reserve (2048); learnedThru.reserve (256); learnChanges.reserve (NUM_PARAMS);
    rescanUserPresets();
    loadFactoryPreset (0);
    startTimerHz (30);
}

DrenazhaProcessor::~DrenazhaProcessor()
{
    stopTimer(); cancelPendingUpdate();
    for (auto* p : paramPtrs) if (p) p->removeListener (this);
}

bool DrenazhaProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void DrenazhaProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    maxChunk = juce::jmax (64, juce::jmin (samplesPerBlock, 1024));
    for (int i = 0; i < NUM_PARAMS; ++i) engine.params[i] = raw[(size_t) i]->load();
    engine.prepare (sampleRate, maxChunk);
    scratchR.assign ((size_t) juce::jmax (samplesPerBlock, 8192), 0.0f);
    chunkIn.reserve (1024); chunkOut.reserve (2048);
}

void DrenazhaProcessor::reset() { panicRequested = true; }

void DrenazhaProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // Release everything once, then let the engine run silently until its tails (release, reverb,
    // CHESTITKA! feedback) have died, so un-bypassing starts clean instead of resuming an old tail.
    if (! wasBypassed) { engine.panic(); wasBypassed = true; bypassTail = (int) (12.0 * getSampleRate()); }
    const int numSamples = buffer.getNumSamples();
    if (bypassTail > 0 && buffer.getNumChannels() >= 2)
    {
        float* L = buffer.getWritePointer (0); float* R = buffer.getWritePointer (1);
        for (int start = 0; start < numSamples; start += maxChunk)
        {
            const int n = juce::jmin (maxChunk, numSamples - start);
            chunkIn.clear(); chunkOut.clear();
            engine.process (L + start, R + start, n, chunkIn, chunkOut);
        }
        bypassTail -= numSamples;
    }
    buffer.clear();
    peakL = 0; peakR = 0; rmsL = 0; rmsR = 0; activeVoices = 0;
}

void DrenazhaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    if (wasBypassed && bypassTail > 0) engine.allNotesOff (true);   // un-bypassed before the release ended: start clean
    wasBypassed = false;

    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const float o = ccOverride[(size_t) i].load (std::memory_order_relaxed);
        engine.params[i] = o >= 0.0f ? paramPtrs[(size_t) i]->convertFrom0to1 (o) : raw[(size_t) i]->load (std::memory_order_relaxed);
    }

    double bpm = 120.0, ppq = 0.0; bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    hostBpm = (float) bpm; hostPlaying = playing;

    if (panicRequested.exchange (false)) engine.panic (&midiOut);

    juce::MidiBuffer passThroughLong;
    midiIn.clear(); learnedThru.clear();
    // performance controls touched on the GUI (pitch / mod wheel) enter like MIDI at the block start
    {
        const auto scope = guiFifo.read (guiFifo.getNumReady());
        for (int i = 0; i < scope.blockSize1; ++i) midiIn.push_back (guiMsgs[(size_t) (scope.startIndex1 + i)]);
        for (int i = 0; i < scope.blockSize2; ++i) midiIn.push_back (guiMsgs[(size_t) (scope.startIndex2 + i)]);
    }
    const int chSel = (int) engine.params[MIDI_CH];
    const bool mpe = engine.params[MPE_ON] > 0.5f;
    for (const auto meta : midi)
    {
        const auto& msg = meta.getMessage();
        const int off = juce::jlimit (0, numSamples - 1, meta.samplePosition);
        if (msg.isSysEx() || msg.getRawDataSize() > 3) { passThroughLong.addEvent (msg, off); continue; }
        const juce::uint8* d = msg.getRawData();
        const int sz = msg.getRawDataSize();
        MidiMsg m { off, d[0], (juce::uint8) (sz > 1 ? d[1] : 0), (juce::uint8) (sz > 2 ? d[2] : 0) };
        const bool chOk = mpe || chSel == 0 || ! (msg.getChannel() > 0) || msg.getChannel() == chSel;
        // MIDI Learn: learned CCs drive their parameter (not on MPE member channels, where CC74 is per-note timbre)
        if (msg.isController() && chOk && ! (mpe && msg.getChannel() > 1 && msg.getControllerNumber() == 74))
        {
            int p = -1; float norm = 0;
            if (midiLearn.handleCC (msg.getControllerNumber(), msg.getControllerValue(), p, norm))
            {
                if (p >= 0)
                {
                    ccOverride[(size_t) p].store (norm);
                    engine.params[p] = paramPtrs[(size_t) p]->convertFrom0to1 (norm);
                    if (p == RB_POS) engine.setRibbonTouch (msg.getControllerValue() > 0);
                }
                learnedThru.push_back (m);
                continue;
            }
        }
        midiIn.push_back (m);
        if (msg.isProgramChange() && chOk) { pendingProgram = msg.getProgramChangeNumber(); triggerAsyncUpdate(); }
        if (msg.isNoteOn()) midiActivity = 8;
    }

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (! R && (int) scratchR.size() < numSamples) scratchR.resize ((size_t) numSamples);
    float* outR = R ? R : scratchR.data();

    float pkL = 0, pkR = 0; double sumL = 0, sumR = 0; long ov = 0;
    size_t mi = 0;
    for (int start = 0; start < numSamples; start += maxChunk)
    {
        const int n = juce::jmin (maxChunk, numSamples - start);
        chunkIn.clear(); chunkOut.clear();
        while (mi < midiIn.size() && midiIn[mi].offset < start + n) { auto m = midiIn[mi++]; m.offset -= start; chunkIn.push_back (m); }
        engine.setTransport (bpm, ppq + start * bpm / 60.0 / getSampleRate(), playing);
        engine.process (L + start, outR + start, n, chunkIn, chunkOut);
        for (auto m : chunkOut) { m.offset += start; midiOut.push_back (m); }
        pkL = std::max (pkL, engine.meterPeakL); pkR = std::max (pkR, engine.meterPeakR);
        sumL += engine.meterSumL; sumR += engine.meterSumR; ov += engine.overCount;
    }
    if (! R) for (int i = 0; i < numSamples; ++i) L[i] = 0.5f * (L[i] + outR[i]);
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, numSamples);

    midi.clear();
    const int outMode = (int) engine.params[MIDI_OUT];
    if (outMode == 2) for (auto& m : learnedThru) midiOut.push_back (m);
    for (auto& m : midiOut)
    {
        const int len = juce::MidiMessage::getMessageLengthFromFirstByte (m.b0);
        juce::MidiMessage msg = len == 1 ? juce::MidiMessage (m.b0) : len == 2 ? juce::MidiMessage (m.b0, m.b1) : juce::MidiMessage (m.b0, m.b1, m.b2);
        midi.addEvent (msg, juce::jlimit (0, numSamples - 1, m.offset));
    }
    midiOut.clear();
    if (outMode == 2) midi.addEvents (passThroughLong, 0, numSamples, 0);

    // meters: peak hold until the GUI reads them; RMS of this block for the VU ballistics
    if (pkL > peakL.load()) peakL = pkL;
    if (pkR > peakR.load()) peakR = pkR;
    rmsL = (float) std::sqrt (sumL / juce::jmax (1, numSamples));
    rmsR = (float) std::sqrt (sumR / juce::jmax (1, numSamples));
    if (ov > 0) overs += (int) ov;
    for (int v = 0; v < SynthEngine::kVoices; ++v) { voiceLevels[(size_t) v] = engine.voiceLevel (v); voiceHarmonics[(size_t) v] = engine.voiceHarmonic (v); }
    activeVoices = engine.activeVoices();
    tubeTemp = engine.tubeTemperature(); memFill = engine.memoryFill(); memWrite = engine.memoryWritePos();
    chestitkaGrains = engine.chestitkaGrains();
    overviewCounter += numSamples;
    if (overviewCounter > (int) (getSampleRate() * 0.25))
    {
        overviewCounter = 0;
        if (overviewLock.tryEnter()) { engine.memoryOverview (overview.data(), (int) overview.size()); overviewLock.exit(); }
    }
}

void DrenazhaProcessor::sendGuiMidi (juce::uint8 b0, juce::uint8 b1, juce::uint8 b2)
{
    const auto scope = guiFifo.write (1);
    if (scope.blockSize1 > 0) guiMsgs[(size_t) scope.startIndex1] = { 0, b0, b1, b2 };
    else if (scope.blockSize2 > 0) guiMsgs[(size_t) scope.startIndex2] = { 0, b0, b1, b2 };
}

void DrenazhaProcessor::getMemoryOverview (float* out, int bins)
{
    const juce::SpinLock::ScopedLockType sl (overviewLock);
    for (int i = 0; i < bins; ++i) out[i] = overview[(size_t) juce::jmin ((int) overview.size() - 1, i * (int) overview.size() / bins)];
}

// ---------------------------------------------------------------------------------------------
void DrenazhaProcessor::timerCallback()
{
    learnChanges.clear();
    const bool mapChanged = midiLearn.poll (learnChanges);
    for (auto& c : learnChanges)
        if (auto* p = paramPtrs[(size_t) c.param])
        {
            p->beginChangeGesture(); p->setValueNotifyingHost (c.norm); p->endChangeGesture();
            ccOverride[(size_t) c.param].store (-1.0f);
        }
    if (mapChanged && onMidiMapChanged) onMidiMapChanged();
    engine.collectGarbage();
}

void DrenazhaProcessor::parameterValueChanged (int index, float)
{
    if (applying || index < 0 || index >= NUM_PARAMS || isGlobalParam (index)) return;
    edited = true;
}

void DrenazhaProcessor::applyValues (const float* vals)
{
    applying = true;
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        if (isGlobalParam (i)) continue;                  // master, MIDI, MPE, hold: performance settings
        if (auto* p = paramPtrs[(size_t) i])
        {
            const float norm = p->convertTo0to1 (vals[i]);
            if (std::abs (p->getValue() - norm) > 1.0e-6f)
            {
                p->beginChangeGesture(); p->setValueNotifyingHost (norm); p->endChangeGesture();
            }
        }
    }
    applying = false;
    edited = false;
}

void DrenazhaProcessor::setCurrent (const juce::String& name, const juce::String& cat, bool user, int factoryIndex)
{
    currentName = name; currentCategory = cat; currentIsUser = user;
    if (factoryIndex >= 0) currentProgram = factoryIndex;
    if (onPresetChanged) onPresetChanged();
}

void DrenazhaProcessor::loadFactoryPreset (int index)
{
    index = juce::jlimit (0, numFactoryPresets() - 1, index);
    float vals[NUM_PARAMS];
    applyFactoryPreset (index, vals);
    applyValues (vals);
    const auto& info = factoryPresetInfo (index);
    setCurrent (info.name, info.category, false, index);
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
}

void DrenazhaProcessor::setCurrentProgram (int index)
{
    if (stateRestored && index == currentProgram.load() && ! currentIsUser) return;   // hosts re-select after loading a project
    loadFactoryPreset (index);
}

const juce::String DrenazhaProcessor::getProgramName (int index)
{
    const auto& info = factoryPresetInfo (juce::jlimit (0, numFactoryPresets() - 1, index));
    return juce::String (info.category) + " - " + info.name;
}

void DrenazhaProcessor::handleAsyncUpdate()
{
    const int p = pendingProgram.exchange (-1);
    if (p >= 0) loadFactoryPreset (p);
}

// ---------------------------------------------------------------------------------------------- user presets
juce::File DrenazhaProcessor::getUserPresetFolder() const
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("fiftyONE3").getChildFile ("DRENAZHA").getChildFile ("Presets");
}

void DrenazhaProcessor::rescanUserPresets()
{
    userPresets.clear();
    auto dir = getUserPresetFolder();
    if (! dir.isDirectory()) return;
    auto files = dir.findChildFiles (juce::File::findFiles, false, "*.drenazha");
    files.sort();
    for (auto& f : files) userPresets.add ({ f.getFileNameWithoutExtension(), f });
}

static bool validName (const juce::String& n)
{
    return n.trim().isNotEmpty() && n.length() <= 64 && ! n.containsAnyOf ("/\\:*?\"<>|");
}

DrenazhaProcessor::SaveResult DrenazhaProcessor::saveUserPreset (const juce::String& nameIn, bool overwrite)
{
    const juce::String name = nameIn.trim();
    if (! validName (name)) return SaveResult::invalidName;
    auto dir = getUserPresetFolder();
    if (! dir.createDirectory()) return SaveResult::failed;
    auto f = dir.getChildFile (name + ".drenazha");
    if (f.existsAsFile() && ! overwrite) return SaveResult::exists;
    juce::XmlElement xml ("DRENAZHA_PRESET");
    xml.setAttribute ("name", name); xml.setAttribute ("version", "1.0.0");
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (! isGlobalParam (i)) xml.setAttribute (paramDefs()[i].id, (double) raw[(size_t) i]->load());
    if (! xml.writeTo (f)) return SaveResult::failed;
    rescanUserPresets();
    edited = false;
    setCurrent (name, "USER", true, -1);
    return SaveResult::ok;
}

bool DrenazhaProcessor::loadUserPreset (const juce::String& name)
{
    for (auto& u : userPresets)
        if (u.name == name)
        {
            auto xml = juce::XmlDocument::parse (u.file);
            if (xml == nullptr || ! xml->hasTagName ("DRENAZHA_PRESET")) return false;
            float vals[NUM_PARAMS];
            for (int i = 0; i < NUM_PARAMS; ++i)                    // unknown / missing ids fall back to defaults
                vals[i] = (float) xml->getDoubleAttribute (paramDefs()[i].id, paramDefs()[i].def);
            applyValues (vals);
            setCurrent (name, "USER", true, -1);
            return true;
        }
    return false;
}

bool DrenazhaProcessor::renameUserPreset (const juce::String& oldName, const juce::String& newNameIn)
{
    const juce::String newName = newNameIn.trim();
    if (! validName (newName)) return false;
    for (auto& u : userPresets)
        if (u.name == oldName)
        {
            auto target = u.file.getSiblingFile (newName + ".drenazha");
            if (target.exists()) return false;
            auto xml = juce::XmlDocument::parse (u.file);
            if (xml) { xml->setAttribute ("name", newName); xml->writeTo (u.file); }
            if (! u.file.moveFileTo (target)) return false;
            rescanUserPresets();
            if (currentIsUser && currentName == oldName) setCurrent (newName, "USER", true, -1);
            return true;
        }
    return false;
}

bool DrenazhaProcessor::deleteUserPreset (const juce::String& name)
{
    for (auto& u : userPresets)
        if (u.name == name)
        {
            const bool ok = u.file.deleteFile();
            rescanUserPresets();
            if (ok && currentIsUser && currentName == name) setCurrent (name + " (obrisan)", "USER", true, -1);
            return ok;
        }
    return false;
}

void DrenazhaProcessor::restoreFactoryPresets()
{
    // factory presets are compiled into the plugin and never modified; "restore" discards the
    // current edits and reloads the factory sound (the selected one, or the first if a user preset is active)
    loadFactoryPreset (currentIsUser ? 0 : currentProgram.load());
}

// ---------------------------------------------------------------------------------------------- user sample
bool DrenazhaProcessor::loadSampleFile (const juce::File& f)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (f));
    if (reader == nullptr || reader->lengthInSamples < 64) return false;
    const int maxLen = (int) juce::jmin<juce::int64> (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 60.0));   // up to 60 s
    juce::AudioBuffer<float> buf ((int) juce::jmin (2u, reader->numChannels), maxLen);
    reader->read (&buf, 0, maxLen, 0, true, buf.getNumChannels() > 1);
    auto* s = new SampleData();
    s->sampleRate = (float) reader->sampleRate;
    s->data.resize ((size_t) maxLen);
    float pk = 1.0e-6f;
    for (int i = 0; i < maxLen; ++i)
    {
        float v = 0; for (int c = 0; c < buf.getNumChannels(); ++c) v += buf.getSample (c, i);
        v /= (float) buf.getNumChannels(); s->data[(size_t) i] = v; pk = std::max (pk, std::fabs (v));
    }
    for (auto& v : s->data) v *= 0.5f / pk;                 // same -6 dBFS peak as the built-in sounds
    engine.setUserSample (s);
    userSampleFile = f;
    if (auto* p = paramPtrs[SM_SRC]) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (4.0f)); p->endChangeGesture(); }
    return true;
}

// ---------------------------------------------------------------------------------------------- state
void DrenazhaProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram.load(), nullptr);
    state.setProperty ("presetName", currentName, nullptr);
    state.setProperty ("presetCategory", currentCategory, nullptr);
    state.setProperty ("presetUser", currentIsUser, nullptr);
    state.setProperty ("midiMap", juce::String (midiLearn.serialise()), nullptr);
    state.setProperty ("uiScale", editorScale.load(), nullptr);
    state.setProperty ("userSample", userSampleFile.getFullPathName(), nullptr);
    state.setProperty ("version", "1.0.0", nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void DrenazhaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = (int) tree.getProperty ("program", 0);
            midiLearn.deserialise (tree.getProperty ("midiMap", "").toString().toStdString());
            editorScale = juce::jlimit (0.5f, 1.5f, (float) tree.getProperty ("uiScale", 1.0f));
            applying = true;
            apvts.replaceState (tree);
            applying = false;
            const juce::String samplePath = tree.getProperty ("userSample", "").toString();
            if (samplePath.isNotEmpty() && juce::File::isAbsolutePath (samplePath) && juce::File (samplePath).existsAsFile())
            {
                const float src = raw[SM_SRC]->load();
                applying = true; loadSampleFile (juce::File (samplePath)); applying = false;
                if (auto* p = paramPtrs[SM_SRC]) p->setValueNotifyingHost (p->convertTo0to1 (src));   // keep the saved source choice
            }
            stateRestored = true;
            setCurrent (tree.getProperty ("presetName", "").toString(), tree.getProperty ("presetCategory", "").toString(),
                        (bool) tree.getProperty ("presetUser", false), -1);
            if (onMidiMapChanged) onMidiMapChanged();
        }
}

juce::AudioProcessorEditor* DrenazhaProcessor::createEditor() { return new DrenazhaEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DrenazhaProcessor(); }

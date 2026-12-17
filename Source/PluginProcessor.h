// DRENAZHA – DRON OSMOGLASNIK · fiftyONE³
// JUCE wrapper: parameters (APVTS), MIDI in/out, MIDI Learn, factory + user presets,
// user samples, state save/restore, metering for the GUI.  All DSP lives in Source/dsp.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "dsp/SynthEngine.h"
#include "Presets.h"
#include "MidiLearn.h"

class DrenazhaProcessor : public juce::AudioProcessor,
                          private juce::AsyncUpdater,
                          private juce::Timer,
                          private juce::AudioProcessorParameter::Listener
{
public:
    DrenazhaProcessor();
    ~DrenazhaProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DRENAZHA"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 20.0; }

    // host program list = the 300 factory presets
    int getNumPrograms() override { return drz::numFactoryPresets(); }
    int getCurrentProgram() override { return juce::jmax (0, currentProgram.load()); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ------------------------------------------------------------------ presets (message thread)
    struct UserPreset { juce::String name; juce::File file; };
    void loadFactoryPreset (int index);
    bool loadUserPreset (const juce::String& name);
    enum class SaveResult { ok, exists, invalidName, failed };
    SaveResult saveUserPreset (const juce::String& name, bool overwrite);
    bool renameUserPreset (const juce::String& oldName, const juce::String& newName);
    bool deleteUserPreset (const juce::String& name);
    void restoreFactoryPresets();                         // discard edits, back to the factory sound
    const juce::Array<UserPreset>& getUserPresets() const { return userPresets; }
    void rescanUserPresets();
    juce::File getUserPresetFolder() const;
    juce::String getCurrentPresetName() const { return currentName; }
    juce::String getCurrentPresetCategory() const { return currentCategory; }
    bool isCurrentUser() const { return currentIsUser; }
    bool isEdited() const { return edited.load(); }
    std::function<void()> onPresetChanged;               // GUI refresh hook

    // ------------------------------------------------------------------ sampler / memory / ribbon
    bool loadSampleFile (const juce::File& f);           // message thread
    juce::String getUserSampleName() const { return userSampleFile.getFileName(); }
    void clearMemory() { engine.requestMemoryClear(); }
    void plantSampleInMemory() { engine.requestMemoryPlant(); }
    void setRibbonTouch (bool t) { engine.setRibbonTouch (t); }

    juce::AudioProcessorValueTreeState apvts;
    drz::MidiLearn midiLearn;

    // ------------------------------------------------------------------ metering for the GUI
    std::atomic<float> peakL { 0 }, peakR { 0 }, rmsL { 0 }, rmsR { 0 };
    std::atomic<int>   overs { 0 }, activeVoices { 0 }, midiActivity { 0 };
    std::array<std::atomic<float>, drz::SynthEngine::kVoices> voiceLevels {}, voiceHarmonics {};
    std::atomic<float> tubeTemp { 0 }, memFill { 0 }, memWrite { 0 }, hostBpm { 120.0f };
    std::atomic<bool>  hostPlaying { false };
    std::atomic<unsigned> chestitkaGrains { 0 };
    void getMemoryOverview (float* out, int bins);

    std::atomic<float> editorScale { 1.0f };
    std::function<void()> onMidiMapChanged;

    static juce::String formatValue (int paramIndex, float v);
    juce::RangedAudioParameter* getParam (int i) const { return paramPtrs[(size_t) i]; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void handleAsyncUpdate() override;
    void timerCallback() override;
    void parameterValueChanged (int, float) override;
    void parameterGestureChanged (int, bool) override {}
    void applyValues (const float* vals);
    void setCurrent (const juce::String& name, const juce::String& cat, bool user, int factoryIndex);

    drz::SynthEngine engine;
    std::array<std::atomic<float>*, drz::NUM_PARAMS> raw {};
    std::array<juce::RangedAudioParameter*, drz::NUM_PARAMS> paramPtrs {};
    std::array<std::atomic<float>, drz::NUM_PARAMS> ccOverride {};
    std::vector<drz::MidiMsg> midiIn, midiOut, chunkIn, chunkOut, learnedThru;
    std::vector<drz::MidiLearn::Change> learnChanges;
    std::vector<float> scratchR;
    int maxChunk = 512;
    std::atomic<int> currentProgram { 0 }, pendingProgram { -1 };
    std::atomic<bool> panicRequested { false }, edited { false };
    bool stateRestored = false, wasBypassed = false, applying = false;
    int bypassTail = 0;
    juce::String currentName, currentCategory; bool currentIsUser = false;
    juce::Array<UserPreset> userPresets;
    juce::File userSampleFile;
    juce::SpinLock overviewLock; std::vector<float> overview; int overviewCounter = 0;
    // GUI performance controls (pitch / mod wheel) → audio thread, lock-free
    juce::AbstractFifo guiFifo { 256 }; std::array<drz::MidiMsg, 256> guiMsgs {};
public:
    void sendGuiMidi (juce::uint8 b0, juce::uint8 b1, juce::uint8 b2);
private:

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrenazhaProcessor)
};

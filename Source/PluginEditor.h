// DRENAZHA – DRON OSMOGLASNIK · editor
//
// Visual identity: an instrument chassis of matte, finely brushed warm-grey metal in a layered
// walnut case (palette sampled from the reference photograph – see docs/PALETTE.md), black
// machined knobs with an aluminium cap, metal toggle switches, red LEDs and back-lit warm-white
// displays.  Everything is drawn in code (vector), so it is sharp at every zoom step (50-150 %).
// There is no on-screen keyboard; every control is bound to a parameter of the processor.
#pragma once
#include "PluginProcessor.h"

namespace drzui
{
const juce::Colour panel      { 0xff8b8880 };   // matte warm-grey metal (photo median)
const juce::Colour panelLight { 0xffa09f9b };   // lit metal
const juce::Colour panelDark  { 0xff74726c };
const juce::Colour ink        { 0xff1d1c1a };   // printed legends
const juce::Colour inkSoft    { 0xff3a3935 };
const juce::Colour knobBlack  { 0xff151515 };   // knobs (photo)
const juce::Colour buttonDark { 0xff2b2b2b };   // square buttons (photo)
const juce::Colour walnut     { 0xff683e2c };   // case (photo)
const juce::Colour walnutDark { 0xff3d1a0f };
const juce::Colour woodRed    { 0xff540909 };   // red layer in the case (photo)
const juce::Colour maple      { 0xffd3b797 };   // light edge of the case (photo)
const juce::Colour ledRed     { 0xffd2301f };
const juce::Colour ledOff     { 0xff4a1210 };
const juce::Colour display    { 0xfff6f1e4 };   // back-lit warm-white display
const juce::Colour displayGlow{ 0xfff3e3b8 };
const juce::Colour displayInk { 0xff23211d };
const juce::Colour vuFace     { 0xfff4dfa8 };   // warm yellow VU illumination
juce::Colour categoryColour (const juce::String& cat);
}

struct DrzAssets
{
    DrzAssets();
    juce::Typeface::Ptr extraBold, semiBold, regular;
    juce::Font font (juce::Typeface::Ptr tf, float h) const;
    juce::Image brushed;                     // procedural brushed-metal tile
};

class DrzLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DrzLookAndFeel();
    juce::Font getPopupMenuFont() override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::SharedResourcePointer<DrzAssets> assets;
};

// ------------------------------------------------------------------ base for every bound control
class DrzControl : public juce::Component
{
public:
    DrzControl (DrenazhaProcessor& p, int param);
    ~DrzControl() override;
    const int param;
    void setLearnState (bool mode, bool target, int cc) { learnMode = mode; learnTarget = target; mappedCC = cc; repaint(); }
    juce::String label;
protected:
    DrenazhaProcessor& proc;
    bool learnMode = false, learnTarget = false; int mappedCC = -1;
    float value = 0;                                   // real units
    std::unique_ptr<juce::ParameterAttachment> attachment;
    juce::SharedResourcePointer<DrzAssets> assets;
    bool handleLearnClick (const juce::MouseEvent&);   // true if the click was used for learn / menu
    void drawLearnRing (juce::Graphics&, juce::Rectangle<float>);
    void drawValueDisplay (juce::Graphics&, juce::Rectangle<float>, const juce::String&);
    void setValue (float realValue);
    float norm() const;
};

class DrzKnob : public DrzControl
{
public:
    DrzKnob (DrenazhaProcessor&, int param, const juce::String& label, bool large = false);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool showValue = true;
    std::function<juce::String()> dynamicLabel;
private:
    bool large; float dragStartNorm = 0; bool dragging = false;
};

class DrzSwitch : public DrzControl               // metal toggle: two states, labels left / right of the bat
{
public:
    DrzSwitch (DrenazhaProcessor&, int param, const juce::String& label, const juce::String& offText = "OFF", const juce::String& onText = "ON");
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    juce::String offText, onText;
};

class DrzSelector : public DrzControl             // row/column of square buttons with LEDs (choice parameters)
{
public:
    DrzSelector (DrenazhaProcessor&, int param, juce::StringArray items, bool vertical = false, bool waveIcons = false);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    int valueOffset = 0;                               // first item's real value (e.g. Arp octaves start at 1)
private:
    juce::StringArray items; bool vertical, icons;
    juce::Rectangle<float> cell (int i) const;
};

class DrzStepper : public DrzControl              // warm-white display with ◀ ▶ (long choice lists)
{
public:
    DrzStepper (DrenazhaProcessor&, int param, const juce::String& label);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
};

class DrzFader : public DrzControl
{
public:
    DrzFader (DrenazhaProcessor&, int param, const juce::String& label);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    juce::Rectangle<float> track() const;
    bool dragging = false;
};

class DrzRibbon : public DrzControl
{
public:
    explicit DrzRibbon (DrenazhaProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    bool touching = false; void setFromX (float x);
};

class DrzWheel : public juce::Component           // pitch (springs back) / mod wheel → MIDI into the engine
{
public:
    DrzWheel (DrenazhaProcessor&, bool isPitch);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    float position = 0;                                // pitch: -1..1, mod: 0..1
private:
    DrenazhaProcessor& proc; bool pitch; float startPos = 0;
    void send();
};

class DrzButton : public juce::Component          // momentary dark square button with LED / text
{
public:
    DrzButton (const juce::String& text, bool led = false);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void()> onClick;
    bool lit = false; juce::String text;
private:
    bool down = false, hasLed;
    juce::SharedResourcePointer<DrzAssets> assets;
};

class DrzVu : public juce::Component
{
public:
    explicit DrzVu (juce::String ch) : channel (std::move (ch)) {}
    void setLevel (float rmsLinear, float peakLinear, float dt);
    void paint (juce::Graphics&) override;
    bool clip = false;
private:
    juce::String channel; float vu = 0, needle = -30.0f, peakHold = 0;
    juce::SharedResourcePointer<DrzAssets> assets;
};

// ------------------------------------------------------------------ the instrument panel (fixed base size, zoomed by transform)
class DrzContent : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    explicit DrzContent (DrenazhaProcessor&);
    ~DrzContent() override;
    static constexpr int kW = 1900, kH = 1060;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void tick (float dt);
    void refreshLearnState();
    void refreshPreset();
    void selectLearnTarget (int param);
    void showControlMenu (int param);
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;
    juce::ComboBox zoomBox;
    std::function<void (float)> onZoom;
    std::vector<DrzControl*> controls() const;

private:
    DrenazhaProcessor& proc;
    struct Section { juce::String title; juce::Rectangle<int> r; bool master = false; };
    std::vector<Section> sections;
    std::vector<std::unique_ptr<DrzControl>> owned;
    std::vector<std::unique_ptr<juce::Component>> extras;
    DrzVu vuL { "L" }, vuR { "R" };
    DrzWheel pitchWheel, modWheel;
    DrzButton learnBtn { "MIDI LEARN", true }, prevBtn { "<" }, nextBtn { ">" }, saveBtn { "SAVE" }, saveAsBtn { "SAVE AS" },
              menuBtn { "MENU" }, loadBtn { "UCITAJ" }, plantBtn { "USADI" }, clearBtn { "ZABORAVI" };
    std::vector<std::unique_ptr<DrzButton>> catBtns;
    juce::TextEditor search;
    juce::String browseCat = "AMBER";
    juce::Rectangle<int> presetDisplay, sampleDisplay, memoryDisplay, harmDisplay, tempDisplay, statusArea, logoArea;
    float memOverview[180] {}; float lastPeakL = 0, lastPeakR = 0; int clipHold = 0, lastTarget = -2;
    juce::String flash; int flashTicks = 0;
    juce::SharedResourcePointer<DrzAssets> assets;

    template <typename T, typename... A> T* add (A&&... a)
    {
        auto c = std::make_unique<T> (proc, std::forward<A> (a)...);
        T* r = c.get(); addAndMakeVisible (*c); owned.push_back (std::move (c)); return r;
    }
    void build();
    void drawSection (juce::Graphics&, const Section&) const;
    void drawLogo (juce::Graphics&, juce::Rectangle<float>) const;
    void drawCase (juce::Graphics&) const;
    void drawDisplays (juce::Graphics&);
    void showPresetMenu();
    void showSearchResults();
    void stepPreset (int dir);
    void askName (const juce::String& title, const juce::String& initial, std::function<void (juce::String)> done);
    void doSave (const juce::String& name, bool askOverwrite);
    void say (const juce::String& s) { flash = s; flashTicks = 70; repaint (statusArea); }
};

class DrenazhaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DrenazhaEditor (DrenazhaProcessor&);
    ~DrenazhaEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void setZoom (float scale);
    void runSnapshotTest (const juce::File& dir);
private:
    void timerCallback() override;
    DrenazhaProcessor& proc;
    DrzLookAndFeel lnf;
    DrzContent content;
    double lastTime = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrenazhaEditor)
};

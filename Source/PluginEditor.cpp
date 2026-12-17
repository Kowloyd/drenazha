#include "PluginEditor.h"
#include "BinaryData.h"

using namespace drzui;
using namespace drz;

juce::Colour drzui::categoryColour (const juce::String& cat)
{
    if (cat == "AMBER")   return juce::Colour (0xffd9902b);
    if (cat == "COBALT")  return juce::Colour (0xff2e5aa8);
    if (cat == "JADE")    return juce::Colour (0xff3f8f6b);
    if (cat == "VIOLET")  return juce::Colour (0xff7a52a8);
    if (cat == "CRIMSON") return juce::Colour (0xffb3262e);
    return juce::Colour (0xff5a5955);                                     // USER
}

// ============================================================================================ assets
DrzAssets::DrzAssets()
{
    extraBold = juce::Typeface::createSystemTypefaceFor (BinaryData::MontserratExtraBold_ttf, BinaryData::MontserratExtraBold_ttfSize);
    semiBold  = juce::Typeface::createSystemTypefaceFor (BinaryData::MontserratSemiBold_ttf, BinaryData::MontserratSemiBold_ttfSize);
    regular   = juce::Typeface::createSystemTypefaceFor (BinaryData::MontserratRegular_ttf, BinaryData::MontserratRegular_ttfSize);

    // brushed metal: fine horizontal streaks of slightly lighter / darker grain (tileable horizontally)
    brushed = juce::Image (juce::Image::ARGB, 512, 256, true);
    juce::Random rnd (51);
    {
        juce::Image::BitmapData bd (brushed, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < 256; ++y)
        {
            float rowBase = rnd.nextFloat() * 2.0f - 1.0f;
            for (int x = 0; x < 512; ++x)
            {
                const float streak = rowBase * 0.6f + 0.4f * std::sin ((float) x * 0.012f + (float) y * 1.7f) * (rnd.nextFloat() * 0.5f + 0.5f);
                const float a = std::abs (streak) * 0.09f;
                bd.setPixelColour (x, y, (streak > 0 ? juce::Colours::white : juce::Colours::black).withAlpha (a));
            }
        }
    }
}

juce::Font DrzAssets::font (juce::Typeface::Ptr tf, float h) const { return juce::Font (juce::FontOptions (tf).withHeight (h)); }

DrzLookAndFeel::DrzLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff22211f));
    setColour (juce::PopupMenu::textColourId, display);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ledRed);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::PopupMenu::headerTextColourId, maple);
    setColour (juce::TextEditor::backgroundColourId, display);
    setColour (juce::TextEditor::textColourId, displayInk);
    setColour (juce::TextEditor::outlineColourId, ink.withAlpha (0.6f));
    setColour (juce::TextEditor::focusedOutlineColourId, ledRed);
    setColour (juce::CaretComponent::caretColourId, displayInk);
    setColour (juce::ComboBox::backgroundColourId, display);
    setColour (juce::ComboBox::textColourId, displayInk);
    setColour (juce::ComboBox::outlineColourId, ink);
    setColour (juce::ComboBox::arrowColourId, displayInk);
    setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff2b2a28));
    setColour (juce::AlertWindow::textColourId, display);
    setColour (juce::TextButton::buttonColourId, buttonDark);
    setColour (juce::TextButton::textColourOffId, display);
}
juce::Font DrzLookAndFeel::getPopupMenuFont() { return assets->font (assets->semiBold, 15.0f); }
juce::Font DrzLookAndFeel::getTextButtonFont (juce::TextButton&, int h) { return assets->font (assets->semiBold, juce::jmin (15.0f, h * 0.55f)); }
juce::Font DrzLookAndFeel::getComboBoxFont (juce::ComboBox&) { return assets->font (assets->semiBold, 13.0f); }
void DrzLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1);
    g.setColour (down ? juce::Colour (0xff1a1a1a) : (over ? juce::Colour (0xff363636) : buttonDark));
    g.fillRoundedRectangle (r, 3);
    g.setColour (juce::Colours::black); g.drawRoundedRectangle (r, 3, 1);
}
void DrzLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (display); g.fillRoundedRectangle (r, 3);
    g.setColour (ink); g.drawRoundedRectangle (r, 3, 1);
    juce::Path p; const float cx = (float) w - 10, cy = (float) h * 0.5f;
    p.addTriangle (cx - 4, cy - 2, cx + 4, cy - 2, cx, cy + 3);
    g.setColour (displayInk); g.fillPath (p);
}

// ============================================================================================ control base
DrzControl::DrzControl (DrenazhaProcessor& p, int prm) : param (prm), proc (p)
{
    auto* rp = proc.getParam (param);
    value = rp->convertFrom0to1 (rp->getValue());
    attachment = std::make_unique<juce::ParameterAttachment> (*rp, [this] (float v) { value = v; repaint(); }, nullptr);
    attachment->sendInitialUpdate();
    setRepaintsOnMouseActivity (false);
}
DrzControl::~DrzControl() = default;

float DrzControl::norm() const { return proc.getParam (param)->convertTo0to1 (value); }
void DrzControl::setValue (float v) { attachment->setValueAsPartOfGesture (v); }

bool DrzControl::handleLearnClick (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { if (auto* c = findParentComponentOfClass<DrzContent>()) c->showControlMenu (param); return true; }
    if (proc.midiLearn.isLearnMode()) { if (auto* c = findParentComponentOfClass<DrzContent>()) c->selectLearnTarget (param); return true; }
    return false;
}

void DrzControl::drawLearnRing (juce::Graphics& g, juce::Rectangle<float> r)
{
    if (! learnMode && mappedCC < 0) return;
    if (learnMode)
    {
        g.setColour (learnTarget ? ledRed : ledRed.withAlpha (0.35f));
        g.drawRoundedRectangle (r.reduced (1), 5, learnTarget ? 2.5f : 1.2f);
    }
    if (mappedCC >= 0)
    {
        g.setColour (ledRed);
        g.setFont (assets->font (assets->semiBold, 9.0f));
        g.drawText ("CC" + juce::String (mappedCC), r.removeFromTop (11).removeFromRight (30), juce::Justification::centredRight);
    }
}

void DrzControl::drawValueDisplay (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text)
{
    g.setColour (juce::Colour (0xff111110)); g.fillRoundedRectangle (r.expanded (1), 2.5f);
    juce::ColourGradient cg (display, r.getCentreX(), r.getCentreY(), displayGlow, r.getX(), r.getY(), true);
    g.setGradientFill (cg); g.fillRoundedRectangle (r, 2);
    g.setColour (displayInk);
    g.setFont (assets->font (assets->semiBold, juce::jmin (11.5f, r.getHeight() * 0.78f)));
    g.drawFittedText (text, r.toNearestInt().reduced (2, 0), juce::Justification::centred, 1, 0.8f);
}

static void drawLegend (juce::Graphics& g, const DrzAssets& a, juce::Rectangle<float> r, const juce::String& s, float size = 11.0f)
{
    g.setColour (ink);
    g.setFont (a.font (a.semiBold, size).withExtraKerningFactor (0.06f));
    g.drawFittedText (s, r.toNearestInt(), juce::Justification::centred, 1, 0.75f);
}

static void drawLed (juce::Graphics& g, juce::Point<float> c, float r, bool on, juce::Colour col = drzui::ledRed)
{
    if (on)
    {
        g.setColour (col.withAlpha (0.25f)); g.fillEllipse (c.x - r * 2.2f, c.y - r * 2.2f, r * 4.4f, r * 4.4f);
        g.setColour (col); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
        g.setColour (juce::Colours::white.withAlpha (0.6f)); g.fillEllipse (c.x - r * 0.4f, c.y - r * 0.6f, r * 0.6f, r * 0.5f);
    }
    else
    {
        g.setColour (drzui::ledOff); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 0.8f);
    }
}

// ============================================================================================ knob
DrzKnob::DrzKnob (DrenazhaProcessor& p, int prm, const juce::String& l, bool lg) : DrzControl (p, prm), large (lg)
{
    label = l;
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

void DrzKnob::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const juce::String lab = dynamicLabel ? dynamicLabel() : label;
    drawLegend (g, *assets, b.removeFromTop (13), lab, large ? 12.0f : 10.5f);
    auto valR = b.removeFromBottom (showValue ? 16.0f : 0.0f);
    const float d = juce::jmin (b.getWidth() - 12.0f, b.getHeight() - 4.0f);
    auto body = juce::Rectangle<float> (d, d).withCentre (b.getCentre());
    const float cx = body.getCentreX(), cy = body.getCentreY(), r = d * 0.5f;
    const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f;
    const float pos = norm();
    const float ang = a0 + pos * (a1 - a0);

    // printed scale: fine ink ticks, longer at the ends and the centre
    for (int i = 0; i <= 10; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 10.0f;
        const float r1 = r + 3.0f, r2 = r + ((i == 0 || i == 5 || i == 10) ? 8.0f : 6.0f);
        g.setColour (ink.withAlpha (0.85f));
        g.drawLine (cx + r1 * std::sin (a), cy - r1 * std::cos (a), cx + r2 * std::sin (a), cy - r2 * std::cos (a), i % 5 == 0 ? 1.4f : 1.0f);
    }
    // thin red position arc (like a lit scale)
    {
        const float pr = r + 4.5f;
        const float base = paramDefs()[param].min < 0 ? (a0 + a1) * 0.5f : a0;
        juce::Path arc; arc.addCentredArc (cx, cy, pr, pr, 0, std::min (base, ang), std::max (base, ang), true);
        g.setColour (ledRed.withAlpha (0.85f)); g.strokePath (arc, juce::PathStrokeType (1.6f));
    }
    // DRENAZHA knob: all-black, faceted.  A thin brushed-steel collar on the panel, a 12-sided black skirt,
    // and a domed satin-black top with one long white index line from the centre to the edge.
    const float twoPi = juce::MathConstants<float>::twoPi;
    auto poly = [&] (float rad, int sides, float rot)
    {
        juce::Path pth;
        for (int i = 0; i < sides; ++i)
        {
            const float a = rot + twoPi * (float) i / (float) sides;
            const juce::Point<float> pt (cx + rad * std::sin (a), cy - rad * std::cos (a));
            if (i == 0) pth.startNewSubPath (pt); else pth.lineTo (pt);
        }
        pth.closeSubPath(); return pth;
    };
    // steel collar
    g.setColour (juce::Colours::black.withAlpha (0.30f)); g.fillEllipse (body.expanded (1.0f).translated (1.2f, 2.2f));
    juce::ColourGradient steel (juce::Colour (0xffd2d0ca), cx - r, cy - r, juce::Colour (0xff6f6d68), cx + r, cy + r, false);
    g.setGradientFill (steel); g.fillEllipse (body.expanded (1.0f));
    // faceted skirt (rotates with the knob)
    const float sr = r * 0.93f;
    auto skirt = poly (sr, 12, ang);
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillPath (skirt, juce::AffineTransform::translation (0.8f, 1.6f));
    juce::ColourGradient sk (juce::Colour (0xff2c2c2c), cx - sr, cy - sr, juce::Colour (0xff050505), cx + sr, cy + sr, false);
    g.setGradientFill (sk); g.fillPath (skirt);
    for (int i = 0; i < 12; ++i)    // facet edges catch the light on the upper-left side only
    {
        const float a = ang + twoPi * (float) i / 12.0f;
        const float lit = 0.5f + 0.5f * std::cos (a + juce::MathConstants<float>::pi * 0.25f);
        g.setColour (juce::Colours::white.withAlpha (0.04f + 0.10f * lit));
        g.drawLine (cx + sr * 0.70f * std::sin (a), cy - sr * 0.70f * std::cos (a), cx + sr * std::sin (a), cy - sr * std::cos (a), 0.8f);
    }
    // domed satin-black top
    const float cr = r * 0.66f;
    auto cap = juce::Rectangle<float> (cr * 2, cr * 2).withCentre ({ cx, cy });
    g.setColour (juce::Colour (0xff000000)); g.fillEllipse (cap.expanded (1.2f));
    juce::ColourGradient dome (juce::Colour (0xff3a3a3a), cx - cr * 0.45f, cy - cr * 0.55f, juce::Colour (0xff0c0c0c), cx + cr * 0.7f, cy + cr * 0.8f, true);
    g.setGradientFill (dome); g.fillEllipse (cap);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawEllipse (cap.reduced (0.8f), 0.8f);
    // index: one long white line, centre dot to edge of the skirt
    g.setColour (juce::Colour (0xfff1ede2));
    g.drawLine (cx + cr * 0.12f * std::sin (ang), cy - cr * 0.12f * std::cos (ang), cx + (sr - 1.5f) * std::sin (ang), cy - (sr - 1.5f) * std::cos (ang), large ? 2.6f : 2.1f);

    if (showValue) drawValueDisplay (g, valR.reduced (2, 1), proc.getParam (param)->getCurrentValueAsText());
    drawLearnRing (g, getLocalBounds().toFloat());
}

void DrzKnob::mouseDown (const juce::MouseEvent& e)
{
    if (handleLearnClick (e)) return;
    dragStartNorm = norm(); dragging = true;
    attachment->beginGesture();
}
void DrzKnob::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    const float sens = e.mods.isShiftDown() ? 900.0f : 220.0f;
    const float n = juce::jlimit (0.0f, 1.0f, dragStartNorm - (float) e.getDistanceFromDragStartY() / sens);
    setValue (proc.getParam (param)->convertFrom0to1 (n));
}
void DrzKnob::mouseUp (const juce::MouseEvent&) { if (dragging) attachment->endGesture(); dragging = false; }
void DrzKnob::mouseDoubleClick (const juce::MouseEvent&)
{
    if (proc.midiLearn.isLearnMode()) return;
    attachment->setValueAsCompleteGesture (paramDefs()[param].def);
}
void DrzKnob::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const auto* rp = proc.getParam (param);
    const float step = paramDefs()[param].type == 1 ? 1.0f / (paramDefs()[param].max - paramDefs()[param].min) : 0.02f;
    const float n = juce::jlimit (0.0f, 1.0f, norm() + (w.deltaY > 0 ? step : -step));
    attachment->setValueAsCompleteGesture (rp->convertFrom0to1 (n));
}

// ============================================================================================ toggle switch
DrzSwitch::DrzSwitch (DrenazhaProcessor& p, int prm, const juce::String& l, const juce::String& off, const juce::String& on)
    : DrzControl (p, prm), offText (off), onText (on) { label = l; setMouseCursor (juce::MouseCursor::PointingHandCursor); }

void DrzSwitch::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    if (label.isNotEmpty()) drawLegend (g, *assets, b.removeFromTop (13), label, 10.5f);
    const bool on = value > 0.5f;
    auto texts = b;
    auto top = texts.removeFromTop (12), bottom = texts.removeFromBottom (12);
    g.setFont (assets->font (assets->semiBold, 9.5f));
    g.setColour (on ? ink : inkSoft.withAlpha (0.55f)); g.drawFittedText (onText, top.toNearestInt(), juce::Justification::centred, 1, 0.7f);
    g.setColour (! on ? ink : inkSoft.withAlpha (0.55f)); g.drawFittedText (offText, bottom.toNearestInt(), juce::Justification::centred, 1, 0.7f);
    const float cx = texts.getCentreX(), cy = texts.getCentreY();
    const float nr = juce::jmin (11.0f, texts.getHeight() * 0.32f);
    // mounting nut (hex) + chrome washer
    juce::Path hex;
    for (int i = 0; i < 6; ++i) { const float a = juce::MathConstants<float>::pi / 3.0f * (float) i; const float x = cx + nr * std::cos (a), y = cy + nr * std::sin (a); i == 0 ? hex.startNewSubPath (x, y) : hex.lineTo (x, y); }
    hex.closeSubPath();
    g.setColour (juce::Colours::black.withAlpha (0.3f)); g.fillPath (hex, juce::AffineTransform::translation (1, 2));
    juce::ColourGradient ng (juce::Colour (0xffe6e5e1), cx - nr, cy - nr, juce::Colour (0xff6d6c68), cx + nr, cy + nr, false);
    g.setGradientFill (ng); g.fillPath (hex);
    g.setColour (juce::Colour (0xff3a3a38)); g.strokePath (hex, juce::PathStrokeType (0.8f));
    g.setColour (juce::Colour (0xff2a2a2a)); g.fillEllipse (cx - nr * 0.45f, cy - nr * 0.45f, nr * 0.9f, nr * 0.9f);
    // bat handle (chrome), tilted toward the active label
    const float len = juce::jmin (texts.getHeight() * 0.48f, 22.0f), dir = on ? -1.0f : 1.0f;
    const float tx = cx, ty = cy + dir * len;
    juce::Path bat; bat.startNewSubPath (cx - 2.2f, cy); bat.lineTo (tx - 3.6f, ty); bat.lineTo (tx + 3.6f, ty); bat.lineTo (cx + 2.2f, cy); bat.closeSubPath();
    juce::ColourGradient bg (juce::Colour (0xffbdbcb8), cx - 4, cy, juce::Colour (0xfff7f6f2), cx + 1, cy, false);
    bg.addColour (0.8, juce::Colour (0xff8a8985));
    g.setGradientFill (bg); g.fillPath (bat);
    g.fillEllipse (tx - 4.2f, ty - 4.2f, 8.4f, 8.4f);
    g.setColour (juce::Colour (0xff4a4a48)); g.drawEllipse (tx - 4.2f, ty - 4.2f, 8.4f, 8.4f, 0.7f);
    drawLearnRing (g, getLocalBounds().toFloat());
}

void DrzSwitch::mouseDown (const juce::MouseEvent& e)
{
    if (handleLearnClick (e)) return;
    attachment->setValueAsCompleteGesture (value > 0.5f ? 0.0f : 1.0f);
}

// ============================================================================================ selector (buttons + LEDs)
DrzSelector::DrzSelector (DrenazhaProcessor& p, int prm, juce::StringArray it, bool vert, bool waveIcons)
    : DrzControl (p, prm), items (std::move (it)), vertical (vert), icons (waveIcons) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

juce::Rectangle<float> DrzSelector::cell (int i) const
{
    auto b = getLocalBounds().toFloat();
    if (label.isNotEmpty()) b.removeFromTop (13);
    const int n = items.size();
    if (icons)                                                       // 4 x 2 grid of waveform buttons
    {
        const float w = b.getWidth() / 4.0f, h = b.getHeight() / 2.0f;
        return { b.getX() + (float) (i % 4) * w, b.getY() + (float) (i / 4) * h, w, h };
    }
    if (vertical) { const float h = b.getHeight() / (float) n; return { b.getX(), b.getY() + h * (float) i, b.getWidth(), h }; }
    const float w = b.getWidth() / (float) n; return { b.getX() + w * (float) i, b.getY(), w, b.getHeight() };
}

static void drawWaveIcon (juce::Graphics& g, juce::Rectangle<float> r, int w, juce::Colour c)
{
    juce::Path p; const float x0 = r.getX(), x1 = r.getRight(), y0 = r.getY(), y1 = r.getBottom(), ym = r.getCentreY(), W = r.getWidth();
    switch (w)
    {
        case 0: for (int i = 0; i <= 24; ++i) { const float x = x0 + W * (float) i / 24.0f, y = ym - (y1 - ym) * std::sin (juce::MathConstants<float>::twoPi * (float) i / 24.0f); i == 0 ? p.startNewSubPath (x, y) : p.lineTo (x, y); } break;
        case 1: p.startNewSubPath (x0, ym); p.lineTo (x0 + W * 0.25f, y0); p.lineTo (x0 + W * 0.75f, y1); p.lineTo (x1, ym); break;
        case 2: p.startNewSubPath (x0, y1); p.lineTo (x0 + W * 0.35f, y0); p.lineTo (x0 + W * 0.5f, y1); p.lineTo (x0 + W * 0.85f, y0); p.lineTo (x1, y1); break;
        case 3: p.startNewSubPath (x0, y1); p.lineTo (x0 + W * 0.5f, y0); p.lineTo (x0 + W * 0.5f, y1); p.lineTo (x1, y0); break;
        case 4: p.startNewSubPath (x0, y1); p.lineTo (x0, y0); p.lineTo (x0 + W * 0.5f, y0); p.lineTo (x0 + W * 0.5f, y1); p.lineTo (x1, y1); p.lineTo (x1, y0); break;
        case 5: p.startNewSubPath (x0, y1); p.lineTo (x0, y0); p.lineTo (x0 + W * 0.3f, y0); p.lineTo (x0 + W * 0.3f, y1); p.lineTo (x0 + W * 0.5f, y1); p.lineTo (x0 + W * 0.5f, y0); p.lineTo (x0 + W * 0.8f, y0); p.lineTo (x0 + W * 0.8f, y1); p.lineTo (x1, y1); break;
        case 6: p.startNewSubPath (x0, y1); p.lineTo (x0, y0); p.lineTo (x0 + W * 0.1f, y0); p.lineTo (x0 + W * 0.1f, y1); p.lineTo (x0 + W * 0.5f, y1); p.lineTo (x0 + W * 0.5f, y0); p.lineTo (x0 + W * 0.6f, y0); p.lineTo (x0 + W * 0.6f, y1); p.lineTo (x1, y1); break;
        default: { juce::Random rr (7); p.startNewSubPath (x0, ym); for (int i = 1; i <= 14; ++i) p.lineTo (x0 + W * (float) i / 14.0f, ym + (rr.nextFloat() * 2 - 1) * (y1 - ym) * (0.4f + 0.6f * std::abs (std::sin ((float) i * 0.5f)))); }
    }
    g.setColour (c); g.strokePath (p, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved));
}

void DrzSelector::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    if (label.isNotEmpty()) drawLegend (g, *assets, b.removeFromTop (13), label, 10.5f);
    const int sel = (int) std::lround (value) - valueOffset;
    for (int i = 0; i < items.size(); ++i)
    {
        auto c = cell (i).reduced (2.0f, 1.5f);
        const bool on = i == sel;
        if (icons || vertical)
        {
            auto btn = c;
            auto ledArea = btn.removeFromLeft (icons ? 0.0f : 12.0f);
            g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (btn.translated (0.8f, 1.5f), 2.5f);
            g.setColour (on ? juce::Colour (0xff3b3b3b) : buttonDark); g.fillRoundedRectangle (btn, 2.5f);
            g.setColour (juce::Colours::white.withAlpha (0.07f)); g.drawLine (btn.getX() + 2, btn.getY() + 1, btn.getRight() - 2, btn.getY() + 1, 1);
            if (icons)
            {
                drawWaveIcon (g, btn.reduced (btn.getWidth() * 0.2f, btn.getHeight() * 0.28f).translated (0, 2.0f), i, on ? display : juce::Colour (0xffa8a7a2));
                drawLed (g, { btn.getRight() - 5.0f, btn.getY() + 5.0f }, 2.2f, on);
            }
            else
            {
                drawLed (g, ledArea.getCentre(), 3.0f, on);
                g.setColour (on ? display : juce::Colour (0xffb8b7b2));
                g.setFont (assets->font (assets->semiBold, juce::jmin (11.0f, btn.getHeight() * 0.62f)));
                g.drawFittedText (items[i], btn.toNearestInt().reduced (3, 0), juce::Justification::centred, 1, 0.7f);
            }
        }
        else
        {
            // LED on the panel above a dark square button with the legend under it
            auto ledArea = c.removeFromTop (10.0f), txt = c.removeFromBottom (12.0f);
            drawLed (g, ledArea.getCentre(), 3.0f, on);
            auto btn = c.reduced (juce::jmax (0.0f, (c.getWidth() - 30.0f) * 0.5f), 1.0f);
            g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (btn.translated (0.8f, 1.5f), 2.5f);
            g.setColour (on ? juce::Colour (0xff3b3b3b) : buttonDark); g.fillRoundedRectangle (btn, 2.5f);
            g.setColour (on ? ink : inkSoft);
            g.setFont (assets->font (assets->semiBold, 9.5f));
            g.drawFittedText (items[i], txt.toNearestInt(), juce::Justification::centred, 1, 0.6f);
        }
    }
    drawLearnRing (g, getLocalBounds().toFloat());
}

void DrzSelector::mouseDown (const juce::MouseEvent& e)
{
    if (handleLearnClick (e)) return;
    for (int i = 0; i < items.size(); ++i)
        if (cell (i).contains (e.position)) { attachment->setValueAsCompleteGesture ((float) (i + valueOffset)); return; }
}

// ============================================================================================ stepper
DrzStepper::DrzStepper (DrenazhaProcessor& p, int prm, const juce::String& l) : DrzControl (p, prm) { label = l; setMouseCursor (juce::MouseCursor::PointingHandCursor); }

void DrzStepper::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    if (label.isNotEmpty()) drawLegend (g, *assets, b.removeFromTop (13), label, 10.5f);
    auto d = b.reduced (1, 2);
    drawValueDisplay (g, d.reduced (14, 0), proc.getParam (param)->getCurrentValueAsText());
    g.setColour (ink);
    juce::Path l, r; const float cy = d.getCentreY();
    l.addTriangle (d.getX() + 3, cy, d.getX() + 10, cy - 5, d.getX() + 10, cy + 5);
    r.addTriangle (d.getRight() - 3, cy, d.getRight() - 10, cy - 5, d.getRight() - 10, cy + 5);
    g.fillPath (l); g.fillPath (r);
    drawLearnRing (g, getLocalBounds().toFloat());
}

void DrzStepper::mouseDown (const juce::MouseEvent& e)
{
    if (handleLearnClick (e)) return;
    const auto& d = paramDefs()[param];
    float v = std::round (value) + (e.position.x < (float) getWidth() * 0.5f ? -1.0f : 1.0f);
    if (v > d.max) v = d.min;
    if (v < d.min) v = d.max;
    attachment->setValueAsCompleteGesture (v);
}

// ============================================================================================ fader
DrzFader::DrzFader (DrenazhaProcessor& p, int prm, const juce::String& l) : DrzControl (p, prm) { label = l; setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }

juce::Rectangle<float> DrzFader::track() const
{
    auto b = getLocalBounds().toFloat(); b.removeFromTop (14); b.removeFromBottom (20);
    return b.withSizeKeepingCentre (6.0f, b.getHeight() - 16.0f);
}

void DrzFader::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    drawLegend (g, *assets, b.removeFromTop (13), label, 10.5f);
    drawValueDisplay (g, b.removeFromBottom (17).reduced (3, 1), proc.getParam (param)->getCurrentValueAsText());
    const auto t = track();
    // scale ticks
    g.setColour (ink.withAlpha (0.8f));
    for (int i = 0; i <= 10; ++i) { const float y = t.getBottom() - t.getHeight() * (float) i / 10.0f; const float w = i % 5 == 0 ? 9.0f : 5.0f; g.drawLine (t.getX() - 4 - w, y, t.getX() - 4, y, 1.0f); g.drawLine (t.getRight() + 4, y, t.getRight() + 4 + w, y, 1.0f); }
    g.setColour (juce::Colour (0xff0d0d0d)); g.fillRoundedRectangle (t, 3);
    g.setColour (juce::Colours::white.withAlpha (0.15f)); g.drawRoundedRectangle (t.expanded (0.5f), 3, 0.8f);
    const float y = t.getBottom() - t.getHeight() * norm();
    auto cap = juce::Rectangle<float> (34.0f, 20.0f).withCentre ({ t.getCentreX(), y });
    g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (cap.translated (1, 2), 3);
    juce::ColourGradient cg (juce::Colour (0xff2d2d2d), cap.getX(), cap.getY(), juce::Colour (0xff080808), cap.getX(), cap.getBottom(), false);
    g.setGradientFill (cg); g.fillRoundedRectangle (cap, 3);
    g.setColour (juce::Colour (0xff4a4a4a)); for (int i = 1; i < 4; ++i) g.drawLine (cap.getX() + 4, cap.getY() + 4.0f * (float) i + 1, cap.getRight() - 4, cap.getY() + 4.0f * (float) i + 1, 0.6f);
    g.setColour (juce::Colour (0xffeeeae0)); g.drawLine (cap.getX() + 2, cap.getCentreY(), cap.getRight() - 2, cap.getCentreY(), 1.8f);
    drawLearnRing (g, getLocalBounds().toFloat());
}

void DrzFader::mouseDown (const juce::MouseEvent& e)
{
    if (handleLearnClick (e)) return;
    dragging = true; attachment->beginGesture(); mouseDrag (e);
}
void DrzFader::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    const auto t = track();
    const float n = juce::jlimit (0.0f, 1.0f, (t.getBottom() - e.position.y) / t.getHeight());
    setValue (proc.getParam (param)->convertFrom0to1 (n));
}
void DrzFader::mouseUp (const juce::MouseEvent&) { if (dragging) attachment->endGesture(); dragging = false; }
void DrzFader::mouseDoubleClick (const juce::MouseEvent&) { attachment->setValueAsCompleteGesture (paramDefs()[param].def); }

// ============================================================================================ ribbon
DrzRibbon::DrzRibbon (DrenazhaProcessor& p) : DrzControl (p, RB_POS) { label = "RIBBON"; setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); }

void DrzRibbon::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    auto strip = b.reduced (2, 4);
    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (strip.translated (1, 2), 4);
    g.setColour (juce::Colour (0xff121212)); g.fillRoundedRectangle (strip, 4);
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.08f), 0, strip.getY(), juce::Colours::transparentWhite, 0, strip.getCentreY(), false);
    g.setGradientFill (sheen); g.fillRoundedRectangle (strip, 4);
    g.setColour (juce::Colour (0xff6a6964));
    for (int i = 1; i < 12; ++i) { const float x = strip.getX() + strip.getWidth() * (float) i / 12.0f; g.drawLine (x, strip.getBottom() - (i % 3 == 0 ? 10.0f : 5.0f), x, strip.getBottom() - 2, i % 3 == 0 ? 1.0f : 0.6f); }
    const float x = strip.getX() + 6 + (strip.getWidth() - 12) * value;
    g.setColour (ledRed.withAlpha (touching ? 0.35f : 0.18f)); g.fillRoundedRectangle (x - 9, strip.getY() + 3, 18, strip.getHeight() - 6, 3);
    g.setColour (ledRed); g.fillRoundedRectangle (x - 2.5f, strip.getY() + 4, 5, strip.getHeight() - 8, 2);
    drawLearnRing (g, getLocalBounds().toFloat());
}
void DrzRibbon::setFromX (float x)
{
    const float n = juce::jlimit (0.0f, 1.0f, (x - 8.0f) / ((float) getWidth() - 16.0f));
    setValue (n);
}
void DrzRibbon::mouseDown (const juce::MouseEvent& e)
{
    if (handleLearnClick (e)) return;
    touching = true; attachment->beginGesture(); setFromX (e.position.x); proc.setRibbonTouch (true);
}
void DrzRibbon::mouseDrag (const juce::MouseEvent& e) { if (touching) setFromX (e.position.x); }
void DrzRibbon::mouseUp (const juce::MouseEvent&)
{
    if (! touching) return;
    touching = false; proc.setRibbonTouch (false);
    if ((int) proc.getParam (RB_MODE)->convertFrom0to1 (proc.getParam (RB_MODE)->getValue()) == 1) setValue (0.5f);   // bend mode springs back
    attachment->endGesture(); repaint();
}

// ============================================================================================ wheels
DrzWheel::DrzWheel (DrenazhaProcessor& p, bool isPitch) : proc (p), pitch (isPitch) { setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
void DrzWheel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2);
    g.setColour (juce::Colour (0xff0b0b0b)); g.fillRoundedRectangle (r, 5);
    auto w = r.reduced (4, 6);
    juce::ColourGradient cg (juce::Colour (0xff050505), w.getX(), w.getY(), juce::Colour (0xff050505), w.getX(), w.getBottom(), false);
    cg.addColour (0.5, juce::Colour (0xff3a3a3a));
    g.setGradientFill (cg); g.fillRoundedRectangle (w, 3);
    const float p = pitch ? (position + 1.0f) * 0.5f : position;
    g.setColour (juce::Colour (0xff5a5a5a));
    for (int i = 0; i < 18; ++i)
    {
        const float ph = std::fmod ((float) i / 18.0f + (1.0f - p) * 0.6f, 1.0f);
        const float y = w.getY() + w.getHeight() * ph;
        const float shade = std::sin (juce::MathConstants<float>::pi * ph);
        g.setColour (juce::Colour (0xff6a6a6a).withAlpha (shade * 0.8f));
        g.drawLine (w.getX() + 2, y, w.getRight() - 2, y, 1.0f);
    }
    const float my = w.getBottom() - w.getHeight() * (0.15f + 0.7f * p);
    g.setColour (juce::Colour (0xffeeeae0)); g.fillRoundedRectangle (w.getX() + 2, my - 2, w.getWidth() - 4, 4, 1.5f);
}
void DrzWheel::mouseDown (const juce::MouseEvent&) { startPos = position; }
void DrzWheel::mouseDrag (const juce::MouseEvent& e)
{
    const float range = (float) getHeight() * 0.8f;
    position = pitch ? juce::jlimit (-1.0f, 1.0f, startPos - (float) e.getDistanceFromDragStartY() / range * 2.0f)
                     : juce::jlimit (0.0f, 1.0f, startPos - (float) e.getDistanceFromDragStartY() / range);
    send(); repaint();
}
void DrzWheel::mouseUp (const juce::MouseEvent&) { if (pitch) { position = 0; send(); repaint(); } }
void DrzWheel::send()
{
    if (pitch) { const int v = juce::jlimit (0, 16383, (int) std::lround ((position + 1.0f) * 8191.5f)); proc.sendGuiMidi (0xE0, (juce::uint8) (v & 0x7F), (juce::uint8) (v >> 7)); }
    else proc.sendGuiMidi (0xB0, 1, (juce::uint8) juce::jlimit (0, 127, (int) std::lround (position * 127.0f)));
}

// ============================================================================================ momentary button
DrzButton::DrzButton (const juce::String& t, bool led) : text (t), hasLed (led) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
void DrzButton::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.5f);
    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.translated (0.8f, 1.6f), 3);
    g.setColour (down ? juce::Colour (0xff1b1b1b) : buttonDark); g.fillRoundedRectangle (r, 3);
    g.setColour (juce::Colours::white.withAlpha (0.08f)); g.drawLine (r.getX() + 3, r.getY() + 1, r.getRight() - 3, r.getY() + 1, 1);
    auto t = r;
    if (hasLed) drawLed (g, { t.removeFromLeft (16).getCentreX() + 2, r.getCentreY() }, 3.0f, lit);
    g.setColour (display.withAlpha (0.92f));
    g.setFont (assets->font (assets->semiBold, juce::jmin (12.0f, r.getHeight() * 0.5f)).withExtraKerningFactor (0.05f));
    g.drawFittedText (text, t.toNearestInt().reduced (3, 0), juce::Justification::centred, 1, 0.7f);
}
void DrzButton::mouseDown (const juce::MouseEvent&) { down = true; repaint(); }
void DrzButton::mouseUp (const juce::MouseEvent& e) { down = false; repaint(); if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }

// ============================================================================================ VU meter
void DrzVu::setLevel (float rmsLin, float peakLin, float dt)
{
    // VU ballistics: ~300 ms integration of the RMS level; 0 VU = -14 dBFS RMS
    vu += (rmsLin - vu) * juce::jmin (1.0f, dt / 0.3f);
    const float db = juce::Decibels::gainToDecibels (vu, -60.0f) + 14.0f;
    needle += (juce::jlimit (-22.0f, 4.0f, db) - needle) * juce::jmin (1.0f, dt / 0.12f);
    peakHold = juce::jmax (peakLin, peakHold - dt * 0.5f);
    repaint();
}

void DrzVu::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1);
    g.setColour (juce::Colour (0xff121212)); g.fillRoundedRectangle (r, 5);
    auto face = r.reduced (5);
    juce::ColourGradient cg (vuFace.brighter (0.15f), face.getCentreX(), face.getBottom(), vuFace.darker (0.25f), face.getX(), face.getY(), true);
    g.setGradientFill (cg); g.fillRoundedRectangle (face, 3);
    const float cx = face.getCentreX(), cy = face.getBottom() + face.getHeight() * 0.35f, rad = face.getHeight() * 1.02f;
    auto angFor = [] (float db) { const float n = (db + 20.0f) / 23.0f; return -0.78f + 1.56f * std::pow (juce::jlimit (0.0f, 1.0f, n), 1.4f); };
    juce::Path arc; arc.addCentredArc (cx, cy, rad * 0.78f, rad * 0.78f, 0, angFor (-20), angFor (0), true);
    g.setColour (ink); g.strokePath (arc, juce::PathStrokeType (1.2f));
    juce::Path red; red.addCentredArc (cx, cy, rad * 0.78f, rad * 0.78f, 0, angFor (0), angFor (3), true);
    g.setColour (juce::Colour (0xffb3262e)); g.strokePath (red, juce::PathStrokeType (3.0f));
    g.setFont (assets->font (assets->semiBold, 8.5f));
    for (int db : { -20, -10, -7, -5, -3, -1, 0, 1, 2, 3 })
    {
        const float a = angFor ((float) db);
        const float r1 = rad * 0.78f, r2 = rad * (db % 5 == 0 || db == -7 || db == -3 ? 0.86f : 0.83f);
        g.setColour (db > 0 ? juce::Colour (0xffb3262e) : ink);
        g.drawLine (cx + r1 * std::sin (a), cy - r1 * std::cos (a), cx + r2 * std::sin (a), cy - r2 * std::cos (a), 1.0f);
        if (db == -20 || db == -10 || db == -5 || db == 0 || db == 3)
            g.drawText (juce::String (std::abs (db)), juce::Rectangle<float> (18, 10).withCentre ({ cx + rad * 0.93f * std::sin (a), cy - rad * 0.93f * std::cos (a) }), juce::Justification::centred);
    }
    g.setColour (ink); g.setFont (assets->font (assets->extraBold, 10.0f));
    g.drawText ("VU " + channel, face.withTrimmedTop (face.getHeight() * 0.48f).toNearestInt(), juce::Justification::centredTop);
    const float a = angFor (needle);
    g.setColour (juce::Colour (0xff141414));
    g.drawLine (cx + rad * 0.2f * std::sin (a), cy - rad * 0.2f * std::cos (a), cx + rad * 0.9f * std::sin (a), cy - rad * 0.9f * std::cos (a), 1.4f);
    g.setColour (juce::Colours::black.withAlpha (0.12f)); g.fillRoundedRectangle (face.withTrimmedBottom (face.getHeight() * 0.75f), 3);
    drawLed (g, { face.getRight() - 8, face.getY() + 8 }, 3.0f, clip || peakHold > 0.999f);
}

// ============================================================================================ content
DrzContent::DrzContent (DrenazhaProcessor& p) : proc (p), pitchWheel (p, true), modWheel (p, false)
{
    build();
    proc.onPresetChanged = [safe = juce::Component::SafePointer<DrzContent> (this)]
    { juce::MessageManager::callAsync ([safe] { if (safe) safe->refreshPreset(); }); };
    refreshLearnState();
    refreshPreset();
}

DrzContent::~DrzContent() { proc.onPresetChanged = nullptr; }

std::vector<DrzControl*> DrzContent::controls() const
{
    std::vector<DrzControl*> v; for (auto& c : owned) v.push_back (c.get()); return v;
}

void DrzContent::build()
{
    const int top = 14, hdrH = 98, gap = 10;
    const int x0 = 48, rowA = top + hdrH + gap, hA = 310, rowB = rowA + hA + gap, hB = 290, rowC = rowB + hB + gap, hC = kH - 14 - rowC;
    auto sec = [this] (const char* t, int x, int y, int w, int h, bool master = false) { sections.push_back ({ juce::String::fromUTF8 (t), { x, y, w, h }, master }); return juce::Rectangle<int> (x, y, w, h); };
    const juce::StringArray waves { "Sinus", "Trougao", "Tr-pila", "Pila", "Kvadrat", "Sir. puls", "Uzak puls", "Sample" };

    // ---------------- header
    logoArea = { x0, top, 470, hdrH };
    // preset browser
    const int px = 540;
    const char* cats[] = { "AMBER", "COBALT", "JADE", "VIOLET", "CRIMSON", "USER" };
    for (int i = 0; i < 6; ++i)
    {
        auto b = std::make_unique<DrzButton> (cats[i], true);
        b->setBounds (px + i * 80, top + 4, 76, 26);
        const juce::String c = cats[i];
        b->onClick = [this, c] { browseCat = c; showPresetMenu(); };
        addAndMakeVisible (*b); catBtns.push_back (std::move (b));
    }
    presetDisplay = { px, top + 36, 430, 58 };
    prevBtn.setBounds (px + 436, top + 36, 34, 28); nextBtn.setBounds (px + 436, top + 66, 34, 28);
    for (auto* b : { &prevBtn, &nextBtn, &saveBtn, &saveAsBtn, &menuBtn, &learnBtn }) addAndMakeVisible (*b);
    prevBtn.onClick = [this] { stepPreset (-1); }; nextBtn.onClick = [this] { stepPreset (1); };
    search.setBounds (px + 480, top + 4, 200, 26);
    search.setTextToShowWhenEmpty ("Pretraga...", inkSoft);
    search.setFont (assets->font (assets->semiBold, 13.0f));
    search.onReturnKey = [this] { showSearchResults(); };
    addAndMakeVisible (search);
    saveBtn.setBounds (px + 480, top + 36, 64, 28); saveAsBtn.setBounds (px + 548, top + 36, 70, 28); menuBtn.setBounds (px + 622, top + 36, 58, 28);
    saveBtn.onClick = [this] { if (proc.isCurrentUser()) doSave (proc.getCurrentPresetName(), true); else askName ("Snimi preset", proc.getCurrentPresetName(), [this] (juce::String n) { doSave (n, true); }); };
    saveAsBtn.onClick = [this] { askName ("Snimi kao", proc.getCurrentPresetName(), [this] (juce::String n) { doSave (n, true); }); };
    menuBtn.onClick = [this] { showPresetMenu(); };
    statusArea = { px + 480, top + 68, 200, 26 };
    // learn / MIDI / zoom
    const int sx = 1236;
    learnBtn.setBounds (sx, top + 4, 124, 28);
    learnBtn.onClick = [this] { proc.midiLearn.setLearnMode (! proc.midiLearn.isLearnMode()); refreshLearnState(); };
    add<DrzStepper> (MIDI_CH, "MIDI KANAL")->setBounds (sx, top + 34, 124, 30);
    add<DrzStepper> (MIDI_OUT, "MIDI IZLAZ")->setBounds (sx, top + 66, 124, 30);
    zoomBox.addItemList ({ "50 %", "75 %", "100 %", "125 %", "150 %" }, 1);
    zoomBox.setBounds (sx + 130, top + 4, 70, 26);
    zoomBox.onChange = [this] { if (onZoom) onZoom (0.25f + 0.25f * (float) zoomBox.getSelectedId()); };
    addAndMakeVisible (zoomBox);
    add<DrzKnob> (PATCH_LVL, "PATCH")->setBounds (sx + 132, top + 32, 64, 66);
    // VU meters next to the MASTER knob
    vuL.setBounds (1450, top + 4, 150, 90); vuR.setBounds (1606, top + 4, 150, 90);
    addAndMakeVisible (vuL); addAndMakeVisible (vuR);
    add<DrzKnob> (MASTER, "MASTER", true)->setBounds (1764, top - 4, 88, hdrH + 6);

    // ---------------- row A
    {
        auto r = sec ("OSCILATORI", x0, rowA, 600, hA);
        for (int o = 0; o < 3; ++o)
        {
            const int y = r.getY() + 30 + o * 92;
            const int w0 = o == 0 ? O1_WAVE : (o == 1 ? O2_WAVE : O3_WAVE);
            auto* sel = add<DrzSelector> (w0, waves, false, true);
            sel->setBounds (r.getX() + 74, y + 4, 184, 76);
            add<DrzKnob> (w0 + 1, "OKTAVA")->setBounds (r.getX() + 264, y, 58, 88);
            add<DrzKnob> (w0 + 2, "POLUTONI")->setBounds (r.getX() + 322, y, 58, 88);
            add<DrzKnob> (w0 + 3, "FINO")->setBounds (r.getX() + 380, y, 58, 88);
        }
        add<DrzSwitch> (O3_LFO, "OSC 3", "AUDIO", "LFO")->setBounds (r.getX() + 452, r.getY() + 30 + 184, 64, 88);
        add<DrzKnob> (O3_LFORATE, "LFO BRZ.")->setBounds (r.getX() + 522, r.getY() + 30 + 184, 64, 88);
    }
    {
        auto r = sec ("OSC 4 \xc2\xb7 NOISE", x0 + 610, rowA, 380, hA);
        add<DrzSelector> (NZ_SRC, juce::StringArray { "PULS", "GLITCH", "BIJELI", "ROZI", "EM POLJE" })->setBounds (r.getX() + 12, r.getY() + 30, r.getWidth() - 24, 52);
        static const char* labA[] = { "SIRINA", "GUSTINA", "BOJA", "BOJA", "BRUJANJE" }, *labB[] = { "SWING", "KRSENJE", "FILTER", "FILTER", "PUCKETANJE" }, *labC[] = { "RASPAD", "PONAVLJ.", "ZRNO", "ZRNO", "NESTABIL." };
        for (int k = 0; k < 3; ++k)
        {
            auto* kn = add<DrzKnob> (NZ_A + k, "A");
            kn->setBounds (r.getX() + 20 + k * 84, r.getY() + 96, 76, 92);
            kn->dynamicLabel = [this, k] { const int s = juce::jlimit (0, 4, (int) std::lround (proc.getParam (NZ_SRC)->convertFrom0to1 (proc.getParam (NZ_SRC)->getValue()))); return juce::String (k == 0 ? labA[s] : (k == 1 ? labB[s] : labC[s])); };
        }
        add<DrzSwitch> (NZ_SYNC, "PULS SYNC", "FREE", "DAW")->setBounds (r.getX() + 274, r.getY() + 96, 84, 92);
        add<DrzKnob> (NZ_BPM, "BPM (FREE)")->setBounds (r.getX() + 20, r.getY() + 200, 84, 92);
        add<DrzStepper> (NZ_DIV, "PODJELA")->setBounds (r.getX() + 120, r.getY() + 226, 150, 34);
    }
    {
        auto r = sec ("SAMPLER", x0 + 1000, rowA, 430, hA);
        sampleDisplay = { r.getX() + 12, r.getY() + 30, r.getWidth() - 24, 86 };
        loadBtn.setBounds (sampleDisplay.getRight() - 88, sampleDisplay.getY() + 4, 84, 24);
        plantBtn.setBounds (sampleDisplay.getRight() - 88, sampleDisplay.getY() + 32, 84, 24);
        addAndMakeVisible (loadBtn); addAndMakeVisible (plantBtn);
        loadBtn.onClick = [this]
        {
            auto chooser = std::make_shared<juce::FileChooser> ("Ucitaj sample", juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                [this, chooser] (const juce::FileChooser& fc) { if (fc.getResult().existsAsFile()) say (proc.loadSampleFile (fc.getResult()) ? "Sample ucitan" : "Ne mogu da procitam fajl"); });
        };
        plantBtn.onClick = [this] { proc.plantSampleInMemory(); say ("Sample usadjen u sjecanje"); };
        add<DrzSelector> (SM_SRC, juce::StringArray { "FLAUTA", "GUDALO", "ZVONO", "DAH", "KORISN." })->setBounds (r.getX() + 12, r.getY() + 120, r.getWidth() - 24, 52);
        const int kp[] = { SM_ROOT, SM_START, SM_LOOP, SM_XFADE, SM_SCAN };
        const char* kl[] = { "OSN. NOTA", "START", "PETLJA", "PRETAP.", "SKEN" };
        for (int k = 0; k < 5; ++k) add<DrzKnob> (kp[k], kl[k])->setBounds (r.getX() + 12 + k * 81, r.getY() + 180, 78, 92);
    }
    {
        auto r = sec ("MIKSER", x0 + 1440, rowA, 364, hA);
        const int fp[] = { MX_O1, MX_O2, MX_O3, MX_NZ, MX_SM }, sp[] = { MX_O1ON, MX_O2ON, MX_O3ON, MX_NZON, MX_SMON };
        const char* fl[] = { "OSC 1", "OSC 2", "OSC 3", "NOISE", "SAMPLER" };
        for (int k = 0; k < 5; ++k)
        {
            add<DrzFader> (fp[k], fl[k])->setBounds (r.getX() + 10 + k * 70, r.getY() + 28, 66, 196);
            add<DrzSwitch> (sp[k], "", "OFF", "ON")->setBounds (r.getX() + 12 + k * 70, r.getY() + 228, 62, 70);
        }
    }

    // ---------------- row B
    {
        auto r = sec ("KONTROLE", x0, rowB, 210, hB);
        add<DrzKnob> (MOD_MIX, "OSC3/NOISE")->setBounds (r.getX() + 6, r.getY() + 30, 66, 88);
        add<DrzKnob> (MOD_OSC, "> VISINA")->setBounds (r.getX() + 72, r.getY() + 30, 66, 88);
        add<DrzKnob> (MOD_FLT, "> FILTER")->setBounds (r.getX() + 138, r.getY() + 30, 66, 88);
        add<DrzKnob> (TUNE, "TUNE")->setBounds (r.getX() + 6, r.getY() + 140, 66, 88);
        add<DrzKnob> (ANALOG, "ANALOG")->setBounds (r.getX() + 72, r.getY() + 140, 66, 88);
        add<DrzSwitch> (MOD_WHL, "TOCKIC", "PUNO", "MOD W.")->setBounds (r.getX() + 138, r.getY() + 140, 66, 88);
    }
    {
        auto r = sec ("GLIDE", x0 + 220, rowB, 170, hB);
        add<DrzKnob> (GL_TIME, "VRIJEME")->setBounds (r.getX() + 8, r.getY() + 30, 76, 92);
        add<DrzKnob> (GL_RANGE, "RANGE")->setBounds (r.getX() + 86, r.getY() + 30, 76, 92);
        add<DrzSwitch> (GL_MODE, "MOD", "UVIJEK", "LEGATO")->setBounds (r.getX() + 8, r.getY() + 140, 76, 92);
    }
    {
        auto r = sec ("FILTER", x0 + 400, rowB, 480, hB);
        add<DrzSelector> (F_TYPE, juce::StringArray { "LESTVICA 24", "DIODNI 12", "SVF 12", "CESALJ", "FORMANT" }, true)->setBounds (r.getX() + 10, r.getY() + 32, 118, 150);
        add<DrzKnob> (F_CUT, "CUTOFF", true)->setBounds (r.getX() + 136, r.getY() + 28, 104, 124);
        add<DrzKnob> (F_RES, "REZONANCA")->setBounds (r.getX() + 244, r.getY() + 30, 74, 92);
        add<DrzKnob> (F_ENV, "KONTURA")->setBounds (r.getX() + 318, r.getY() + 30, 74, 92);
        add<DrzKnob> (F_KEY, "TASTATURA")->setBounds (r.getX() + 392, r.getY() + 30, 74, 92);
        add<DrzKnob> (F_DRIVE, "DRIVE")->setBounds (r.getX() + 10, r.getY() + 190, 74, 92);
        const int ep[] = { F_A, F_D, F_S, F_R }; const char* el[] = { "NAPAD", "OPADANJE", "ZADRZ.", "PUSTANJE" };
        for (int k = 0; k < 4; ++k) add<DrzKnob> (ep[k], el[k])->setBounds (r.getX() + 130 + k * 86, r.getY() + 160, 80, 92);
    }
    {
        auto r = sec ("JACINA \xc2\xb7 KONTURA", x0 + 890, rowB, 300, hB);
        const int ep[] = { A_A, A_D, A_S, A_R }; const char* el[] = { "NAPAD", "OPADANJE", "ZADRZ.", "PUSTANJE" };
        for (int k = 0; k < 4; ++k) add<DrzKnob> (ep[k], el[k])->setBounds (r.getX() + 6 + k * 72, r.getY() + 30, 72, 92);
        add<DrzKnob> (A_VEL, "VELOCITY")->setBounds (r.getX() + 6, r.getY() + 160, 72, 92);
    }
    {
        auto r = sec ("FLAZOLETI \xc2\xb7 PRITISAK", x0 + 1200, rowB, 330, hB);
        add<DrzSwitch> (FG_ON, "", "OFF", "ON")->setBounds (r.getX() + 262, r.getY() + 4, 60, 64);
        add<DrzSelector> (FG_SCALE, juce::StringArray { "PRIRODNI", "OKTAVE", "KVINTE", "GITARA", "NEPARNI" }, true)->setBounds (r.getX() + 10, r.getY() + 32, 104, 130);
        harmDisplay = { r.getX() + 124, r.getY() + 70, 196, 92 };
        const int kp[] = { FG_THR, FG_SENS, FG_MAX, FG_BOW }; const char* kl[] = { "PRAG", "OSJETLJ.", "NAJVISI", "DAH" };
        for (int k = 0; k < 4; ++k) add<DrzKnob> (kp[k], kl[k])->setBounds (r.getX() + 6 + k * 64, r.getY() + 176, 64, 92);
        add<DrzSwitch> (FG_GLIDE, "PRELAZ", "SKOK", "KLIZ.")->setBounds (r.getX() + 262, r.getY() + 176, 62, 92);
    }
    {
        auto r = sec ("SJECANJE", x0 + 1540, rowB, 264, hB);
        memoryDisplay = { r.getX() + 10, r.getY() + 30, 116, 116 };
        add<DrzKnob> (MEM_MIX, "MIJESANJE")->setBounds (r.getX() + 132, r.getY() + 28, 62, 88);
        add<DrzKnob> (MEM_DENS, "GUSTINA")->setBounds (r.getX() + 196, r.getY() + 28, 62, 88);
        add<DrzKnob> (MEM_GRAIN, "ZRNO")->setBounds (r.getX() + 132, r.getY() + 126, 62, 88);
        add<DrzSwitch> (MEM_FREEZE, "ZAMRZNI", "OFF", "ON")->setBounds (r.getX() + 196, r.getY() + 126, 62, 88);
        clearBtn.setBounds (r.getX() + 14, r.getY() + 230, 108, 28); addAndMakeVisible (clearBtn);
        clearBtn.onClick = [this] { proc.clearMemory(); say ("Sjecanje obrisano"); };
    }

    // ---------------- row C
    {
        auto r = sec ("PERFORMANCE", x0, rowC, 470, hC);
        pitchWheel.setBounds (r.getX() + 14, r.getY() + 34, 36, 170); modWheel.setBounds (r.getX() + 58, r.getY() + 34, 36, 170);
        addAndMakeVisible (pitchWheel); addAndMakeVisible (modWheel);
        add<DrzKnob> (BEND_UP, "BEND +")->setBounds (r.getX() + 104, r.getY() + 30, 64, 88);
        add<DrzKnob> (BEND_DN, "BEND -")->setBounds (r.getX() + 104, r.getY() + 126, 64, 88);
        add<DrzRibbon>()->setBounds (r.getX() + 178, r.getY() + 34, 280, 44);
        add<DrzSelector> (RB_MODE, juce::StringArray { "SVIRANJE", "BEND", "MOD" })->setBounds (r.getX() + 178, r.getY() + 82, 170, 48);
        add<DrzKnob> (RB_RANGE, "OPSEG")->setBounds (r.getX() + 356, r.getY() + 80, 64, 88);
        add<DrzSwitch> (MPE_ON, "MPE", "OFF", "ON")->setBounds (r.getX() + 178, r.getY() + 170, 60, 88);
        add<DrzKnob> (MPE_BEND, "MPE BEND")->setBounds (r.getX() + 240, r.getY() + 170, 64, 88);
        add<DrzSwitch> (HOLD, "HOLD", "OFF", "ON")->setBounds (r.getX() + 330, r.getY() + 170, 70, 88);
    }
    {
        auto r = sec ("ARPEGGIATOR", x0 + 480, rowC, 360, hC);
        add<DrzSwitch> (AR_ON, "ARP", "OFF", "ON")->setBounds (r.getX() + 10, r.getY() + 30, 62, 86);
        add<DrzSwitch> (HOLD, "HOLD", "OFF", "ON")->setBounds (r.getX() + 76, r.getY() + 30, 62, 86);
        add<DrzSwitch> (AR_SYNC, "TEMPO", "FREE", "SYNC")->setBounds (r.getX() + 142, r.getY() + 30, 62, 86);
        add<DrzKnob> (AR_GATE, "GATE")->setBounds (r.getX() + 208, r.getY() + 28, 68, 90);
        auto* rateSync = add<DrzKnob> (AR_DIV, "RATE"); rateSync->setBounds (r.getX() + 280, r.getY() + 28, 72, 90);
        auto* rateFree = add<DrzKnob> (AR_RATE, "RATE"); rateFree->setBounds (r.getX() + 280, r.getY() + 28, 72, 90);
        rateSync->setComponentID ("arpRateSync"); rateFree->setComponentID ("arpRateFree");
        { const bool syncNow = proc.getParam (AR_SYNC)->getValue() > 0.5f; rateSync->setVisible (syncNow); rateFree->setVisible (! syncNow); }
        add<DrzSelector> (AR_MODE, juce::StringArray { "UP", "DOWN", "UP/DOWN", "RANDOM" })->setBounds (r.getX() + 10, r.getY() + 136, 340, 52);
        auto* oct = add<DrzSelector> (AR_OCT, juce::StringArray { "1 OKT", "2 OKT", "3 OKT", "4 OKT" }); oct->valueOffset = 1;
        oct->setBounds (r.getX() + 10, r.getY() + 206, 340, 52);
    }
    {
        auto r = sec ("LAMPA \xc2\xb7 PROSTOR", x0 + 850, rowC, 250, hC);
        add<DrzKnob> (TB_DRIVE, "LAMPA")->setBounds (r.getX() + 8, r.getY() + 30, 76, 92);
        add<DrzKnob> (TB_HEAT, "TOPLINA")->setBounds (r.getX() + 86, r.getY() + 30, 76, 92);
        add<DrzKnob> (ST_WIDTH, "SIRINA")->setBounds (r.getX() + 164, r.getY() + 30, 76, 92);
        add<DrzKnob> (RV_MIX, "PROSTOR")->setBounds (r.getX() + 8, r.getY() + 160, 76, 92);
        add<DrzKnob> (RV_SIZE, "VELICINA")->setBounds (r.getX() + 86, r.getY() + 160, 76, 92);
        tempDisplay = { r.getX() + 170, r.getY() + 168, 66, 84 };
    }
    {
        auto r = sec ("MASTER EFFECTS", x0 + 1110, rowC, 694, hC, true);
        // CHESTITKA!
        const int cx = r.getX() + 10, cy = r.getY() + 30;
        add<DrzSwitch> (CH_ON, "CHESTITKA!", "OFF", "ON")->setBounds (cx, cy, 70, 80);
        add<DrzStepper> (CH_MODE, "MOD")->setBounds (cx + 74, cy + 4, 130, 32);
        add<DrzStepper> (CH_QUANT, "QUANTIZE")->setBounds (cx + 74, cy + 42, 130, 32);
        add<DrzStepper> (CH_FBTYPE, "FEEDBACK TIP")->setBounds (cx + 208, cy + 4, 130, 32);
        add<DrzStepper> (CH_DIV, "SYNC NOTA")->setBounds (cx + 208, cy + 42, 130, 32);
        add<DrzSwitch> (CH_SYNC, "TIME", "FREE", "SYNC")->setBounds (cx + 342, cy, 52, 80);
        add<DrzSwitch> (CH_STEREO, "IZLAZ", "MONO", "STEREO")->setBounds (cx + 398, cy, 52, 80);
        add<DrzSwitch> (CH_FREEZE, "FREEZE", "OFF", "ON")->setBounds (cx + 454, cy, 52, 80);
        const int kp[] = { CH_DELAY, CH_GRAIN, CH_DENS, CH_PITCH, CH_MOD, CH_FB, CH_TONE, CH_LOCUT, CH_HICUT, CH_BLEND, CH_SPREAD };
        const char* kl[] = { "DELAY", "GRAIN", "DENSITY", "PITCH", "MOD", "FEEDBACK", "TONE", "LO CUT", "HI CUT", "BLEND", "SPREAD" };
        for (int k = 0; k < 11; ++k) add<DrzKnob> (kp[k], kl[k])->setBounds (cx + (k % 6) * 84, cy + 86 + (k / 6) * 92, 80, 90);
        // CHORUS
        const int hx = r.getX() + 528;
        add<DrzSwitch> (CO_ON, "CHORUS", "OFF", "ON")->setBounds (hx, cy, 70, 80);
        const int cp[] = { CO_RATE, CO_DEPTH, CO_MIX, CO_FB, CO_WIDTH }; const char* cl[] = { "RATE", "DEPTH", "MIX", "FEEDBACK", "WIDTH" };
        add<DrzKnob> (cp[0], cl[0])->setBounds (hx + 76, cy, 76, 86);
        for (int k = 1; k < 5; ++k) add<DrzKnob> (cp[k], cl[k])->setBounds (hx + ((k - 1) % 2) * 78, cy + 86 + ((k - 1) / 2) * 92, 76, 90);
    }
}

void DrzContent::resized() {}

// --------------------------------------------------------------------------------------------- painting
void DrzContent::drawCase (juce::Graphics& g) const
{
    // layered walnut cheeks with a maple edge and the thin red layers of the reference case
    for (int side = 0; side < 2; ++side)
    {
        auto r = side == 0 ? juce::Rectangle<float> (0, 0, 34, (float) kH) : juce::Rectangle<float> ((float) kW - 34, 0, 34, (float) kH);
        g.setColour (walnut); g.fillRect (r);
        juce::Random rnd (side ? 17 : 5);
        for (int i = 0; i < 70; ++i)
        {
            const float x = r.getX() + rnd.nextFloat() * r.getWidth();
            g.setColour ((rnd.nextBool() ? walnutDark : walnut.brighter (0.25f)).withAlpha (0.15f + rnd.nextFloat() * 0.25f));
            juce::Path p; p.startNewSubPath (x, 0);
            for (int y = 0; y <= kH; y += 40) p.lineTo (x + 1.8f * std::sin ((float) y * 0.011f + (float) i), (float) y);
            g.strokePath (p, juce::PathStrokeType (0.6f + rnd.nextFloat() * 1.4f));
        }
        for (float f : { 0.31f, 0.36f, 0.72f })
        {
            const float x = r.getX() + r.getWidth() * (side ? 1.0f - f : f);
            g.setColour (woodRed.withAlpha (0.85f)); g.fillRect (x, 0.0f, 1.8f, (float) kH);
        }
        g.setColour (maple); g.fillRect (side == 0 ? r.getRight() - 4 : r.getX(), 0.0f, 4.0f, (float) kH);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRect (side == 0 ? r.getRight() : r.getX() - 3, 0.0f, 3.0f, (float) kH);
    }
}

void DrzContent::drawLogo (juce::Graphics& g, juce::Rectangle<float> r) const
{
    // fiftyONE³ mark (from the supplied logo): black → panel, white → lettering colour
    juce::Path p;
    const float sx = r.getWidth() / 1465.0f, sy = r.getHeight() / 1046.0f;
    auto pt = [&] (float x, float y) { return juce::Point<float> (r.getX() + (x - 332) * sx, r.getY() + (y - 480) * sy); };
    p.startNewSubPath (pt (332, 480)); p.lineTo (pt (960, 480)); p.lineTo (pt (1797, 898)); p.lineTo (pt (1168, 898)); p.lineTo (pt (1168, 1526)); p.lineTo (pt (332, 1108)); p.closeSubPath();
    juce::ColourGradient cg (panel.interpolatedWith (ink, 0.55f), r.getX(), r.getY(), ink, r.getX() + r.getWidth() * 0.78f, r.getY() + r.getHeight() * 0.72f, false);
    g.setGradientFill (cg); g.fillPath (p);
}

void DrzContent::drawSection (juce::Graphics& g, const Section& s) const
{
    auto r = s.r.toFloat();
    if (s.master)
    {
        g.setColour (panelDark.withAlpha (0.55f)); g.fillRoundedRectangle (r, 4);
    }
    // engraved border
    g.setColour (juce::Colours::white.withAlpha (0.22f)); g.drawRoundedRectangle (r.translated (0.8f, 0.8f), 4, 1.0f);
    g.setColour (ink.withAlpha (0.75f)); g.drawRoundedRectangle (r, 4, 1.0f);
    // title on an ink strip at the top-left
    g.setFont (assets->font (assets->semiBold, 12.5f).withExtraKerningFactor (0.14f));
    const int tw = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), s.title) + 18;
    auto t = juce::Rectangle<float> (r.getX() + 10, r.getY() - 1, (float) tw, 19);
    g.setColour (ink); g.fillRoundedRectangle (t, 2);
    g.setColour (panelLight.brighter (0.4f)); g.drawText (s.title, t, juce::Justification::centred);
}

void DrzContent::paint (juce::Graphics& g)
{
    // matte brushed metal panel
    juce::ColourGradient pg (panelLight, 0, 0, panel, 0, (float) kH, false);
    pg.addColour (0.55, panel.brighter (0.04f));
    g.setGradientFill (pg); g.fillAll();
    g.setTiledImageFill (assets->brushed, 0, 0, 1.0f); g.fillRect (34, 0, kW - 68, kH);
    drawCase (g);
    // fixing screws in the corners of the panel
    for (auto p : { juce::Point<float> (44, 10), juce::Point<float> ((float) kW - 44, 10), juce::Point<float> (44, (float) kH - 10), juce::Point<float> ((float) kW - 44, (float) kH - 10) })
    {
        g.setColour (juce::Colours::black.withAlpha (0.3f)); g.fillEllipse (p.x - 5, p.y - 4, 11, 11);
        juce::ColourGradient sg (juce::Colour (0xffd8d7d2), p.x - 4, p.y - 4, juce::Colour (0xff6e6d69), p.x + 4, p.y + 4, false);
        g.setGradientFill (sg); g.fillEllipse (p.x - 5, p.y - 5, 10, 10);
        g.setColour (juce::Colour (0xff3a3a38)); g.drawLine (p.x - 3.5f, p.y - 1.5f, p.x + 3.5f, p.y + 1.5f, 1.2f);
    }
    // header: logo + name
    {
        auto la = logoArea.toFloat();
        g.setFont (assets->font (assets->extraBold, 60.0f));
        const float capH = 60.0f * 0.70f;
        const float nameY = la.getY() + 18;
        drawLogo (g, { la.getX(), nameY + 60.0f * 0.12f, capH * 1.4f, capH });
        g.setColour (ink);
        g.drawText ("DRENAZHA", juce::Rectangle<float> (la.getX() + capH * 1.4f + 14, nameY - 6, 380, 62), juce::Justification::centredLeft);
        g.setFont (assets->font (assets->regular, 10.0f).withExtraKerningFactor (0.42f));
        g.setColour (inkSoft);
        g.drawText ("DRON OSMOGLASNIK", juce::Rectangle<float> (la.getX() + capH * 1.4f + 16, nameY + 52, 300, 14), juce::Justification::centredLeft);
    }
    for (auto& s : sections) drawSection (g, s);
    // fiftyONE³ under the wheels
    {
        const auto& perf = sections[sections.size() - 4].r;
        auto t = juce::Rectangle<float> ((float) perf.getX() + 8, (float) perf.getY() + 212, 96, 22);
        g.setColour (ink);
        // superscript: draw the 3 raised by hand
        g.setFont (assets->font (assets->regular, 15.0f)); const float w1 = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), "fifty");
        g.setFont (assets->font (assets->extraBold, 15.0f)); const float w2 = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), "ONE");
        const float total = w1 + w2 + 7, x = t.getCentreX() - total * 0.5f, y = t.getY() + 4;
        g.setFont (assets->font (assets->regular, 15.0f)); g.drawText ("fifty", juce::Rectangle<float> (x, y, w1 + 2, 16), juce::Justification::centredLeft);
        g.setFont (assets->font (assets->extraBold, 15.0f)); g.drawText ("ONE", juce::Rectangle<float> (x + w1, y, w2 + 2, 16), juce::Justification::centredLeft);
        g.setFont (assets->font (assets->extraBold, 9.5f)); g.drawText ("3", juce::Rectangle<float> (x + w1 + w2 + 0.5f, y - 4, 8, 11), juce::Justification::centredLeft);
        g.setFont (assets->font (assets->semiBold, 9.0f)); g.setColour (inkSoft);
        g.drawText ("PITCH", juce::Rectangle<float> ((float) perf.getX() + 10, (float) perf.getY() + 204, 44, 10), juce::Justification::centred);
        g.drawText ("MOD", juce::Rectangle<float> ((float) perf.getX() + 54, (float) perf.getY() + 204, 44, 10), juce::Justification::centred);
    }
    drawDisplays (g);
}

static void displayBox (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (juce::Colour (0xff111110)); g.fillRoundedRectangle (r.expanded (3), 4);
    juce::ColourGradient cg (display, r.getCentreX(), r.getCentreY(), displayGlow, r.getX(), r.getY(), true);
    g.setGradientFill (cg); g.fillRoundedRectangle (r, 3);
    g.setColour (juce::Colours::white.withAlpha (0.25f)); g.drawLine (r.getX() + 4, r.getY() + 1.5f, r.getRight() - 4, r.getY() + 1.5f, 1.0f);
}

void DrzContent::drawDisplays (juce::Graphics& g)
{
    // preset display
    {
        auto r = presetDisplay.toFloat(); displayBox (g, r);
        const juce::String cat = proc.getCurrentPresetCategory();
        auto tag = juce::Rectangle<float> (r.getX() + 8, r.getY() + 8, 70, 16);
        g.setColour (categoryColour (cat)); g.fillRoundedRectangle (tag, 2);
        g.setColour (juce::Colours::white); g.setFont (assets->font (assets->extraBold, 10.0f));
        g.drawText (cat.isEmpty() ? "-" : cat, tag, juce::Justification::centred);
        g.setColour (displayInk); g.setFont (assets->font (assets->semiBold, 10.0f));
        const int idx = proc.getCurrentProgram();
        g.drawText (proc.isCurrentUser() ? "USER" : juce::String (idx + 1).paddedLeft ('0', 3) + " / 300", juce::Rectangle<float> (r.getX() + 84, r.getY() + 8, 100, 16), juce::Justification::centredLeft);
        if (proc.isEdited()) { g.setColour (ledRed); g.drawText ("EDITED", juce::Rectangle<float> (r.getRight() - 70, r.getY() + 8, 62, 16), juce::Justification::centredRight); }
        g.setColour (displayInk); g.setFont (assets->font (assets->extraBold, 22.0f));
        g.drawFittedText (proc.getCurrentPresetName(), r.withTrimmedTop (24).reduced (8, 2).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    }
    // status line (messages / MIDI learn / host tempo)
    {
        auto r = statusArea.toFloat(); displayBox (g, r.reduced (1));
        g.setColour (displayInk); g.setFont (assets->font (assets->semiBold, 10.5f));
        juce::String s = flashTicks > 0 ? flash
                       : proc.midiLearn.isLearnMode() ? (proc.midiLearn.learningParam() >= 0 ? "Pomjeri kontroler..." : "Klikni kontrolu")
                       : juce::String (proc.hostBpm.load(), 1) + " BPM  " + (proc.hostPlaying.load() ? "PLAY" : "STOP") + "   glasova " + juce::String (proc.activeVoices.load());
        g.drawFittedText (s, r.reduced (6, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
    }
    // sample display: waveform of the current sound + loop region, drop target
    {
        auto r = sampleDisplay.toFloat(); displayBox (g, r);
        auto w = r.reduced (6, 8).withTrimmedRight (92);
        const auto& prm = [this] (int i) { return proc.getParam (i)->convertFrom0to1 (proc.getParam (i)->getValue()); };
        const float start = prm (SM_START) + prm (SM_SCAN) * (1.0f - prm (SM_START));
        const float loopEnd = juce::jmin (1.0f, start + prm (SM_LOOP) * (1.0f - start));
        g.setColour (ledRed.withAlpha (0.12f)); g.fillRect (w.getX() + w.getWidth() * start, w.getY(), w.getWidth() * (loopEnd - start), w.getHeight());
        g.setColour (displayInk.withAlpha (0.75f));
        juce::Random rr ((int) prm (SM_SRC) * 31 + 7);
        const int src = (int) std::lround (prm (SM_SRC));
        for (int i = 0; i < (int) w.getWidth(); i += 2)
        {
            const float t = (float) i / w.getWidth();
            float env = src == 2 ? std::exp (-t * 3.0f) : (src == 1 ? juce::jmin (1.0f, t * 6.0f) : juce::jmin (1.0f, t * 30.0f));
            const float a = env * (0.35f + 0.55f * rr.nextFloat()) * w.getHeight() * 0.5f;
            g.drawLine (w.getX() + (float) i, w.getCentreY() - a, w.getX() + (float) i, w.getCentreY() + a, 1.0f);
        }
        g.setColour (ledRed); g.drawLine (w.getX() + w.getWidth() * start, w.getY(), w.getX() + w.getWidth() * start, w.getBottom(), 1.5f);
        g.drawLine (w.getX() + w.getWidth() * loopEnd, w.getY(), w.getX() + w.getWidth() * loopEnd, w.getBottom(), 1.5f);
        g.setColour (displayInk); g.setFont (assets->font (assets->semiBold, 10.0f));
        const juce::String nm = src == 4 ? (proc.getUserSampleName().isEmpty() ? "prevuci WAV ovdje" : proc.getUserSampleName()) : proc.getParam (SM_SRC)->getCurrentValueAsText();
        g.drawText (nm, juce::Rectangle<float> (r.getX() + 8, r.getBottom() - 16, r.getWidth() - 110, 14), juce::Justification::centredLeft);
    }
    // flageolet ladder: harmonics of the scale, the sounding one lit
    {
        auto r = harmDisplay.toFloat(); displayBox (g, r);
        float h = 0; for (auto& v : proc.voiceHarmonics) h = juce::jmax (h, v.load());
        const int maxH = (int) std::lround (proc.getParam (FG_MAX)->convertFrom0to1 (proc.getParam (FG_MAX)->getValue()));
        auto bars = r.reduced (8, 8);
        const float bw = bars.getWidth() / 12.0f;
        for (int k = 1; k <= 12; ++k)
        {
            const float bh = bars.getHeight() * 0.82f / std::sqrt ((float) k);
            auto b = juce::Rectangle<float> (bars.getX() + bw * (float) (k - 1) + 1.5f, bars.getBottom() - bh - 10, bw - 3, bh);
            const bool lit = h > 0 && std::abs (h - (float) k) < 0.5f;
            g.setColour (k > maxH ? displayInk.withAlpha (0.08f) : (lit ? ledRed : displayInk.withAlpha (0.28f)));
            g.fillRect (b);
            g.setColour (displayInk.withAlpha (0.7f)); g.setFont (assets->font (assets->semiBold, 8.5f));
            g.drawText (juce::String (k), juce::Rectangle<float> (b.getX() - 2, bars.getBottom() - 9, bw, 9), juce::Justification::centred);
        }
    }
    // memory ring
    {
        auto r = memoryDisplay.toFloat(); displayBox (g, r);
        const float cx = r.getCentreX(), cy = r.getCentreY(), R = r.getWidth() * 0.32f;
        g.setColour (displayInk.withAlpha (0.25f)); g.drawEllipse (cx - R, cy - R, R * 2, R * 2, 0.8f);
        g.setColour (displayInk.withAlpha (0.8f));
        for (int i = 0; i < 180; i += 2)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / 180.0f;
            const float L = 1.5f + juce::jmin (1.0f, memOverview[i] * 1.6f) * R * 0.5f;
            g.drawLine (cx + (R - L * 0.3f) * std::sin (a), cy - (R - L * 0.3f) * std::cos (a), cx + (R + L) * std::sin (a), cy - (R + L) * std::cos (a), 1.1f);
        }
        const float a = juce::MathConstants<float>::twoPi * proc.memWrite.load();
        drawLed (g, { cx + R * std::sin (a), cy - R * std::cos (a) }, 3.0f, proc.activeVoices.load() > 0);
        g.setColour (displayInk); g.setFont (assets->font (assets->semiBold, 10.0f));
        g.drawText (juce::String ((int) std::lround (proc.memFill.load() * 100)) + " %", juce::Rectangle<float> (cx - 30, cy - 7, 60, 14), juce::Justification::centred);
    }
    // tube temperature
    {
        auto r = tempDisplay.toFloat(); displayBox (g, r);
        const float t = proc.tubeTemp.load();
        auto bar = r.reduced (24, 10).withTrimmedBottom (14);
        g.setColour (displayInk.withAlpha (0.2f)); g.fillRoundedRectangle (bar, 2);
        g.setColour (ledRed.interpolatedWith (juce::Colour (0xffd9902b), 1.0f - t)); g.fillRoundedRectangle (bar.withTrimmedTop (bar.getHeight() * (1.0f - t)), 2);
        g.setColour (displayInk); g.setFont (assets->font (assets->semiBold, 9.5f));
        g.drawText ("TEMP " + juce::String ((int) std::lround (t * 100)), juce::Rectangle<float> (r.getX(), r.getBottom() - 15, r.getWidth(), 12), juce::Justification::centred);
    }
}

void DrzContent::paintOverChildren (juce::Graphics& g)
{
    // CHESTITKA! grain lamp (blinks with every grain, like the pedal)
    static unsigned last = 0; const unsigned now = proc.chestitkaGrains.load();
    for (auto& s : sections) if (s.master) drawLed (g, { (float) s.r.getX() + 90, (float) s.r.getY() + 112 }, 3.0f, now != last);
    last = now;
}

// --------------------------------------------------------------------------------------------- live updates
void DrzContent::tick (float dt)
{
    vuL.setLevel (proc.rmsL.load(), proc.peakL.exchange (0.0f), dt);
    vuR.setLevel (proc.rmsR.load(), proc.peakR.exchange (0.0f), dt);
    if (proc.overs.exchange (0) > 0) clipHold = 45;
    vuL.clip = vuR.clip = clipHold > 0; if (clipHold > 0) --clipHold;
    proc.getMemoryOverview (memOverview, 180);
    if (flashTicks > 0 && --flashTicks == 0) repaint (statusArea);
    learnBtn.lit = proc.midiLearn.isLearnMode();
    // arp rate knob shows the division (synced) or Hz (free)
    const bool sync = proc.getParam (AR_SYNC)->getValue() > 0.5f;
    for (auto& c : owned)
    {
        if (c->getComponentID() == "arpRateSync") c->setVisible (sync);
        if (c->getComponentID() == "arpRateFree") c->setVisible (! sync);
        if (c->param == NZ_A || c->param == NZ_B || c->param == NZ_C) c->repaint();
    }
    if (proc.midiLearn.isLearnMode() && proc.midiLearn.learningParam() != lastTarget) refreshLearnState();
    for (auto& b : catBtns) b->lit = b->text == (proc.isCurrentUser() ? juce::String ("USER") : proc.getCurrentPresetCategory());
    repaint (presetDisplay.expanded (4)); repaint (statusArea.expanded (4)); repaint (harmDisplay.expanded (4));
    repaint (memoryDisplay.expanded (4)); repaint (tempDisplay.expanded (4)); repaint (sampleDisplay.expanded (4));
    for (auto& s : sections) if (s.master) repaint (s.r.getX() + 80, s.r.getY() + 102, 20, 20);
    learnBtn.repaint();
    for (auto& b : catBtns) b->repaint();
}

void DrzContent::refreshLearnState()
{
    const bool mode = proc.midiLearn.isLearnMode();
    lastTarget = proc.midiLearn.learningParam();
    for (auto& c : owned) c->setLearnState (mode, c->param == lastTarget, proc.midiLearn.ccForParam (c->param));
    learnBtn.lit = mode; learnBtn.repaint();
    repaint (statusArea);
}

void DrzContent::refreshPreset() { repaint (presetDisplay.expanded (4)); }

void DrzContent::selectLearnTarget (int param) { proc.midiLearn.startLearning (param); refreshLearnState(); }

void DrzContent::showControlMenu (int param)
{
    juce::PopupMenu m;
    const int cc = proc.midiLearn.ccForParam (param);
    m.addSectionHeader (paramDefs()[param].name);
    m.addItem (1, "MIDI Learn...");
    m.addItem (2, cc >= 0 ? "Ukloni MIDI (CC " + juce::String (cc) + ")" : "Ukloni MIDI", cc >= 0);
    m.addItem (3, "Ukloni sva MIDI mapiranja");
    m.addItem (4, "Vrati podrazumijevano");
    m.showMenuAsync (juce::PopupMenu::Options(), [this, param] (int r)
    {
        if (r == 1) { proc.midiLearn.setLearnMode (true); selectLearnTarget (param); }
        if (r == 2) proc.midiLearn.clearParam (param);
        if (r == 3) proc.midiLearn.clearAll();
        if (r == 4) if (auto* p = proc.getParam (param)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (paramDefs()[param].def)); p->endChangeGesture(); }
        refreshLearnState();
    });
}

// --------------------------------------------------------------------------------------------- presets
void DrzContent::showPresetMenu()
{
    juce::PopupMenu m;
    for (int c = 0; c < kNumCategories; ++c)
    {
        juce::PopupMenu sub;
        for (int i = 0; i < numFactoryPresets(); ++i)
            if (juce::String (factoryPresetInfo (i).category) == categoryName (c))
                sub.addItem (1 + i, factoryPresetInfo (i).name, true, ! proc.isCurrentUser() && proc.getCurrentProgram() == i);
        m.addSubMenu (categoryName (c), sub, true, nullptr, browseCat == categoryName (c));
    }
    proc.rescanUserPresets();
    juce::PopupMenu user;
    for (int i = 0; i < proc.getUserPresets().size(); ++i)
        user.addItem (1000 + i, proc.getUserPresets()[i].name, true, proc.isCurrentUser() && proc.getCurrentPresetName() == proc.getUserPresets()[i].name);
    if (proc.getUserPresets().isEmpty()) user.addItem (999, "(nema korisnickih preseta)", false);
    m.addSubMenu ("USER", user);
    m.addSeparator();
    m.addItem (2001, "Snimi (Save)");
    m.addItem (2002, "Snimi kao... (Save As)");
    m.addItem (2003, "Preimenuj... (Rename)", proc.isCurrentUser());
    m.addItem (2004, "Obrisi (Delete)", proc.isCurrentUser());
    m.addItem (2005, "Vrati fabricke presete (Restore factory)");
    m.addItem (2006, "Otvori folder sa presetima");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (presetDisplay)), [this] (int r)
    {
        if (r >= 1 && r <= numFactoryPresets()) proc.loadFactoryPreset (r - 1);
        else if (r >= 1000 && r < 2000) proc.loadUserPreset (proc.getUserPresets()[r - 1000].name);
        else if (r == 2001) saveBtn.onClick();
        else if (r == 2002) saveAsBtn.onClick();
        else if (r == 2003)
        {
            const juce::String old = proc.getCurrentPresetName();
            askName ("Preimenuj preset", old, [this, old] (juce::String n) { say (proc.renameUserPreset (old, n) ? "Preimenovano" : "Ne mogu da preimenujem"); });
        }
        else if (r == 2004)
        {
            const juce::String nm = proc.getCurrentPresetName();
            juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Obrisi preset", "Obrisati \"" + nm + "\"?", "Obrisi", "Odustani", this,
                juce::ModalCallbackFunction::create ([this, nm] (int ok) { if (ok) say (proc.deleteUserPreset (nm) ? "Obrisano" : "Greska pri brisanju"); }));
        }
        else if (r == 2005) { proc.restoreFactoryPresets(); say ("Fabricki zvuk vracen"); }
        else if (r == 2006) { proc.getUserPresetFolder().createDirectory(); proc.getUserPresetFolder().startAsProcess(); }
        refreshPreset();
    });
}

void DrzContent::showSearchResults()
{
    const juce::String q = search.getText().trim();
    if (q.isEmpty()) { showPresetMenu(); return; }
    juce::PopupMenu m; int count = 0;
    for (int i = 0; i < numFactoryPresets() && count < 80; ++i)
        if (juce::String (factoryPresetInfo (i).name).containsIgnoreCase (q) || juce::String (factoryPresetInfo (i).category).containsIgnoreCase (q))
        { m.addItem (1 + i, juce::String (factoryPresetInfo (i).category) + "  " + factoryPresetInfo (i).name); ++count; }
    for (int i = 0; i < proc.getUserPresets().size(); ++i)
        if (proc.getUserPresets()[i].name.containsIgnoreCase (q)) { m.addItem (1000 + i, "USER  " + proc.getUserPresets()[i].name); ++count; }
    if (count == 0) m.addItem (999, "Nema rezultata za \"" + q + "\"", false);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&search), [this] (int r)
    {
        if (r >= 1 && r <= numFactoryPresets()) proc.loadFactoryPreset (r - 1);
        else if (r >= 1000 && r < 2000) proc.loadUserPreset (proc.getUserPresets()[r - 1000].name);
    });
}

void DrzContent::stepPreset (int dir)
{
    if (proc.isCurrentUser())
    {
        proc.rescanUserPresets();
        const auto& u = proc.getUserPresets();
        if (u.isEmpty()) return;
        int i = 0; for (int k = 0; k < u.size(); ++k) if (u[k].name == proc.getCurrentPresetName()) i = k;
        proc.loadUserPreset (u[(i + dir + u.size()) % u.size()].name);
        return;
    }
    const int cur = proc.getCurrentProgram();
    const juce::String cat = factoryPresetInfo (cur).category;
    int i = cur;
    for (int k = 0; k < numFactoryPresets(); ++k)
    {
        i = (i + dir + numFactoryPresets()) % numFactoryPresets();
        if (juce::String (factoryPresetInfo (i).category) == cat) break;
    }
    proc.loadFactoryPreset (i);
}

void DrzContent::askName (const juce::String& title, const juce::String& initial, std::function<void (juce::String)> done)
{
    auto* w = new juce::AlertWindow (title, "Ime preseta:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", initial);
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Odustani", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([w, done] (int r) { if (r == 1) done (w->getTextEditorContents ("name")); }), true);
}

void DrzContent::doSave (const juce::String& name, bool askOverwrite)
{
    auto res = proc.saveUserPreset (name, false);
    if (res == DrenazhaProcessor::SaveResult::exists && askOverwrite)
    {
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::WarningIcon, "Preset postoji", "\"" + name + "\" vec postoji. Prepisati?", "Prepisi", "Odustani", this,
            juce::ModalCallbackFunction::create ([this, name] (int ok) { if (ok) say (proc.saveUserPreset (name, true) == DrenazhaProcessor::SaveResult::ok ? "Snimljeno" : "Greska pri snimanju"); }));
        return;
    }
    say (res == DrenazhaProcessor::SaveResult::ok ? "Snimljeno" : res == DrenazhaProcessor::SaveResult::invalidName ? "Neispravno ime" : "Greska pri snimanju");
}

bool DrzContent::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files) if (f.endsWithIgnoreCase (".wav") || f.endsWithIgnoreCase (".aif") || f.endsWithIgnoreCase (".aiff") || f.endsWithIgnoreCase (".flac") || f.endsWithIgnoreCase (".ogg") || f.endsWithIgnoreCase (".mp3")) return true;
    return false;
}
void DrzContent::filesDropped (const juce::StringArray& files, int, int)
{
    for (auto& f : files) if (proc.loadSampleFile (juce::File (f))) { say ("Sample: " + juce::File (f).getFileName()); return; }
    say ("Ne mogu da procitam fajl");
}

// ============================================================================================ editor
DrenazhaEditor::DrenazhaEditor (DrenazhaProcessor& p) : AudioProcessorEditor (&p), proc (p), content (p)
{
    setLookAndFeel (&lnf);
    content.setLookAndFeel (&lnf);
    addAndMakeVisible (content);
    content.onZoom = [this] (float z) { setZoom (z); };
    juce::Component::SafePointer<DrenazhaEditor> safe (this);
    proc.onMidiMapChanged = [safe] { juce::MessageManager::callAsync ([safe] { if (safe) safe->content.refreshLearnState(); }); };
    setResizable (false, false);
    float z = proc.editorScale.load();
    if (auto* disp = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        auto area = disp->userArea;
        while (z > 0.5f && (DrzContent::kW * z > area.getWidth() * 0.98f || DrzContent::kH * z > area.getHeight() * 0.95f)) z -= 0.25f;
    }
    setZoom (z);
    lastTime = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (30);
    // test hook: DRENAZHA_SNAPSHOT_DIR=<dir> renders every zoom step and checks size + hit-testing
    if (auto dir = juce::SystemStats::getEnvironmentVariable ("DRENAZHA_SNAPSHOT_DIR", {}); dir.isNotEmpty())
        runSnapshotTest (juce::File (dir));
}

DrenazhaEditor::~DrenazhaEditor()
{
    proc.onMidiMapChanged = nullptr;
    content.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void DrenazhaEditor::setZoom (float z)
{
    z = juce::jlimit (0.5f, 1.5f, std::round (z * 4.0f) / 4.0f);
    proc.editorScale = z;
    content.zoomBox.setSelectedId ((int) std::lround ((z - 0.25f) / 0.25f), juce::dontSendNotification);
    setSize ((int) std::lround (DrzContent::kW * z), (int) std::lround (DrzContent::kH * z));
}

void DrenazhaEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colours::black); }

void DrenazhaEditor::resized()
{
    const float s = (float) getWidth() / (float) DrzContent::kW;
    content.setTransform (juce::AffineTransform::scale (s));
    content.setBounds (0, 0, DrzContent::kW, DrzContent::kH);
}

void DrenazhaEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) juce::jlimit (0.001, 0.2, (now - lastTime) * 0.001);
    lastTime = now;
    content.tick (dt);
}

void DrenazhaEditor::runSnapshotTest (const juce::File& dir)
{
    dir.createDirectory();
    juce::String report;
    const bool wasVisible = isVisible();
    setVisible (true);
    const float restore = proc.editorScale.load();
    auto ctrls = content.controls();
    for (int pct : { 50, 75, 100, 125, 150 })
    {
        setZoom ((float) pct / 100.0f);
        const bool sizeOk = std::abs (getWidth() - DrzContent::kW * pct / 100) <= 1 && std::abs (getHeight() - DrzContent::kH * pct / 100) <= 1;
        int hits = 0, total = 0; juce::String missed;
        for (auto* c : ctrls)
        {
            if (! c->isVisible()) continue;
            ++total;
            const auto centre = getLocalPoint (c, c->getLocalBounds().getCentre());
            auto* hit = getComponentAt (centre);
            if (hit != nullptr && (hit == c || c->isParentOf (hit))) ++hits;
            else missed << " " << paramDefs()[c->param].id << " (covered by " << (hit ? hit->getName() + "/" + juce::String (typeid (*hit).name()) : juce::String ("nothing")) << ")";
        }
        auto img = content.createComponentSnapshot (content.getLocalBounds(), true, (float) pct / 100.0f);
        auto f = dir.getChildFile ("gui_zoom_" + juce::String (pct) + ".png");
        f.deleteFile();
        { juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os); }
        report << "zoom " << pct << " %: editor " << getWidth() << " x " << getHeight() << (sizeOk ? " OK" : " WRONG")
               << ", snapshot " << img.getWidth() << " x " << img.getHeight() << ", mouse hit-test " << hits << " / " << total << (hits == total ? " OK" : " FAIL" + missed) << "\n";
    }
    setZoom (1.0f);

    // GUI → parameter test: drive every control with real mouse events and check its parameter moved
    juce::String gui;
    auto src = juce::Desktop::getInstance().getMainMouseSource();
    int ok = 0, n = 0;
    std::vector<bool> covered ((size_t) NUM_PARAMS, false);
    for (auto* c : ctrls) covered[(size_t) c->param] = true;
    // the arp rate knobs are only visible in their mode; make both reachable for the test
    for (auto* c : ctrls) c->setVisible (true);
    for (auto* c : ctrls)
    {
        auto* p = proc.getParam (c->param);
        const float before = p->getValue();
        auto mk = [&] (juce::Point<float> pos, bool drag, int clicks)
        {
            return juce::MouseEvent (src, pos, juce::ModifierKeys(), 1.0f, 0, 0, 0, 0, c, c, juce::Time::getCurrentTime(),
                                     c->getLocalBounds().getCentre().toFloat(), juce::Time::getCurrentTime(), clicks, drag);
        };
        const auto centre = c->getLocalBounds().getCentre().toFloat();
        juce::Point<float> target = centre;
        if (dynamic_cast<DrzSelector*> (c) || dynamic_cast<DrzStepper*> (c))
        {
            // click a cell / arrow that differs from the current value
            for (float fx : { 0.06f, 0.94f, 0.3f, 0.7f, 0.5f })
                for (float fy : { 0.35f, 0.75f, 0.55f })
                {
                    target = { (float) c->getWidth() * fx, (float) c->getHeight() * fy };
                    c->mouseDown (mk (target, false, 1)); c->mouseUp (mk (target, false, 1));
                    if (std::abs (p->getValue() - before) > 1e-6f) goto moved;
                }
        }
        else if (dynamic_cast<DrzSwitch*> (c))
        {
            c->mouseDown (mk (centre, false, 1)); c->mouseUp (mk (centre, false, 1));
        }
        else if (dynamic_cast<DrzRibbon*> (c))
        {
            const juce::Point<float> a { (float) c->getWidth() * 0.15f, centre.y };
            c->mouseDown (mk (a, false, 1));
            const float touched = p->getValue();               // bend mode springs back on release, so read while touched
            c->mouseUp (mk (a, false, 1));
            const bool mv = std::abs (touched - before) > 1e-6f;
            ++n; if (mv) ++ok;
            gui << juce::String (paramDefs()[c->param].id).paddedRight (' ', 12) << (mv ? " PASS  " : " FAIL  ")
                << p->getText (before, 32) << "  ->  " << p->getText (touched, 32) << " (while touched; released -> " << p->getText (p->getValue(), 32) << ")\n";
            p->setValueNotifyingHost (before);
            continue;
        }
        else
        {
            const float dy = before > 0.5f ? 60.0f : -60.0f;       // drag down if high, up if low
            c->mouseDown (mk (centre, false, 1));
            c->mouseDrag (mk (centre.translated (0, dy), true, 1));
            c->mouseUp (mk (centre.translated (0, dy), true, 1));
        }
      moved:
        const float after = p->getValue();
        const bool moved = std::abs (after - before) > 1e-6f;
        ++n; if (moved) ++ok;
        gui << juce::String (paramDefs()[c->param].id).paddedRight (' ', 12) << (moved ? " PASS  " : " FAIL  ")
            << p->getText (before, 32) << "  ->  " << p->getText (after, 32) << "\n";
        p->setValueNotifyingHost (before);                          // restore
    }
    {
        const bool syncNow = proc.getParam (AR_SYNC)->getValue() > 0.5f;
        for (auto* c : ctrls)
        {
            if (c->getComponentID() == "arpRateSync") c->setVisible (syncNow);
            if (c->getComponentID() == "arpRateFree") c->setVisible (! syncNow);
        }
    }
    int missing = 0; juce::String miss;
    for (int i = 0; i < NUM_PARAMS; ++i) if (! covered[(size_t) i]) { ++missing; miss << paramDefs()[i].id << " "; }
    report << "\nGUI mouse -> parameter: " << ok << " / " << n << " controls moved their parameter\n";
    report << "parameters without a GUI control: " << missing << (missing ? " (" + miss + ")" : juce::String()) << "\n\n" << gui;
    setZoom (restore);
    setVisible (wasVisible);
    dir.getChildFile ("gui_report.txt").replaceWithText (report);
}

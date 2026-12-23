#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;

static Font mono (float size) { return FontOptions (Font::getDefaultMonospacedFontName(), size, Font::plain); }
static Font sans (float size, bool bold = false) { return FontOptions (size, bold ? Font::bold : Font::plain); }

// =============================================================================
//  LookAndFeel
// =============================================================================
MikroLookAndFeel::MikroLookAndFeel()
{
    setColour (ResizableWindow::backgroundColourId, Pal::bg);
    setColour (ComboBox::backgroundColourId, Pal::panelHi);
    setColour (ComboBox::textColourId, Pal::text);
    setColour (ComboBox::outlineColourId, Pal::line);
    setColour (ComboBox::arrowColourId, Pal::muted);
    setColour (PopupMenu::backgroundColourId, Pal::panel);
    setColour (PopupMenu::textColourId, Pal::text);
    setColour (PopupMenu::highlightedBackgroundColourId, Pal::accent.withAlpha (0.25f));
    setColour (PopupMenu::highlightedTextColourId, Pal::text);
    setColour (PopupMenu::headerTextColourId, Pal::muted);
    setColour (TextButton::buttonColourId, Pal::panelHi);
    setColour (TextButton::textColourOffId, Pal::text);
    setColour (TextButton::textColourOnId, Pal::accent);
    setColour (Label::textColourId, Pal::text);
    setColour (Slider::textBoxTextColourId, Pal::text);
    setColour (BubbleComponent::backgroundColourId, Pal::panelHi);
    setColour (BubbleComponent::outlineColourId, Pal::accent.withAlpha (0.6f));
    setColour (TooltipWindow::textColourId, Pal::text);
    setColour (AlertWindow::backgroundColourId, Pal::panel);
    setColour (AlertWindow::textColourId, Pal::text);
    setColour (AlertWindow::outlineColourId, Pal::line);
    setColour (TextEditor::backgroundColourId, Pal::bg);
    setColour (TextEditor::textColourId, Pal::text);
    setColour (TextEditor::outlineColourId, Pal::line);
    setColour (TextEditor::focusedOutlineColourId, Pal::accent);
}

void MikroLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
{
    const auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float r = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const bool bip = s.getProperties().contains ("bipolar");

    // body
    g.setColour (Pal::panelHi);
    g.fillEllipse (c.x - r * 0.72f, c.y - r * 0.72f, r * 1.44f, r * 1.44f);
    g.setColour (Pal::line);
    g.drawEllipse (c.x - r * 0.72f, c.y - r * 0.72f, r * 1.44f, r * 1.44f, 1.0f);

    // track
    Path track; track.addCentredArc (c.x, c.y, r * 0.9f, r * 0.9f, 0, a0, a1, true);
    g.setColour (Pal::line.brighter (0.15f));
    g.strokePath (track, PathStrokeType (2.5f, PathStrokeType::curved, PathStrokeType::rounded));

    // value arc
    const float from = bip ? (a0 + a1) * 0.5f : a0;
    Path val; val.addCentredArc (c.x, c.y, r * 0.9f, r * 0.9f, 0, jmin (from, ang), jmax (from, ang), true);
    g.setColour (s.isEnabled() ? Pal::accent : Pal::faint);
    g.strokePath (val, PathStrokeType (2.5f, PathStrokeType::curved, PathStrokeType::rounded));

    // pointer
    const Point<float> p1 (c.x + std::sin (ang) * r * 0.25f, c.y - std::cos (ang) * r * 0.25f);
    const Point<float> p2 (c.x + std::sin (ang) * r * 0.66f, c.y - std::cos (ang) * r * 0.66f);
    g.setColour (Pal::text);
    g.drawLine ({ p1, p2 }, 2.0f);
}

void MikroLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    const auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (box.findColour (ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (box.hasKeyboardFocus (false) ? Pal::accent.withAlpha (0.6f) : Pal::line);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    Path arrow;
    const float ax = (float) w - 12.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (Pal::muted);
    g.fillPath (arrow);
}

void MikroLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (4, 1, box.getWidth() - 22, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void MikroLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool hi, bool)
{
    const auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? Pal::accent.withAlpha (0.18f) : Pal::panelHi);
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (on ? Pal::accent : (hi ? Pal::muted : Pal::line));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    g.setColour (on ? Pal::accent : Pal::muted);
    g.setFont (sans (12.0f, on));
    g.drawText (on ? b.getButtonText() : String ("off"), r, Justification::centred);
}

void MikroLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool hi, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (down ? Pal::accent.withAlpha (0.25f) : (hi ? Pal::panelHi.brighter (0.08f) : Pal::panelHi));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (hi ? Pal::accent.withAlpha (0.6f) : Pal::line);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
}

// =============================================================================
//  Knob / ChoiceCell / ToggleCell
// =============================================================================
Knob::Knob (MikroProcessor& p, const String& paramID, const String& cap, bool bipolar)
    : proc (p), caption (cap)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setPopupDisplayEnabled (true, true, nullptr, 1200);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    if (bipolar) slider.getProperties().set ("bipolar", true);
    slider.onPopup = [this] { showMenu(); };
    addAndMakeVisible (slider);
    att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramID, slider);

    auto& params = proc.getParameters();
    for (int i = 0; i < params.size(); ++i)
        if (auto* pp = dynamic_cast<AudioProcessorParameterWithID*> (params[i]))
            if (pp->paramID == paramID) paramIndex = i;
    if (auto* rp = proc.apvts.getParameter (paramID))
        slider.setDoubleClickReturnValue (true, rp->convertFrom0to1 (rp->getDefaultValue()));
    slider.setTooltip ((cap.isNotEmpty() ? cap + String::fromUTF8 ("  \xc2\xb7  ") : String()) + String::fromUTF8 ("double-click: reset  \xc2\xb7  right-click: MIDI learn"));
}

Knob::~Knob() = default;

void Knob::resized()
{
    auto r = getLocalBounds();
    if (caption.isNotEmpty()) r.removeFromBottom (30);
    const int s = jmin (r.getWidth(), r.getHeight());
    slider.setBounds (r.withSizeKeepingCentre (s, s));
}

void Knob::paint (Graphics& g)
{
    auto r = getLocalBounds().removeFromBottom (30);
    g.setFont (sans (12.5f));
    g.setColour (learning ? Pal::accent : Pal::text.withAlpha (0.88f));
    g.drawText (caption, r.removeFromTop (16), Justification::centred);
    if (learning || cc >= 0)
    {
        g.setFont (mono (10.0f));
        g.setColour (learning ? Pal::accent : Pal::muted);
        g.drawText (learning ? String ("move a control") : "CC " + String (cc), r.removeFromTop (12), Justification::centred);
    }
}

void Knob::refreshLearnState()
{
    const bool l = proc.getLearningParam() == paramIndex;
    const int c = proc.getCcForParam (paramIndex);
    if (l != learning || c != cc) { learning = l; cc = c; repaint(); }
}

void Knob::showMenu()
{
    PopupMenu m;
    m.addSectionHeader (caption);
    m.addItem (1, learning ? "Cancel MIDI learn" : "MIDI learn  (then move a hardware control)");
    if (cc >= 0) m.addItem (2, "Forget CC " + String (cc));
    m.addItem (3, "Reset to default");
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&slider), [this] (int r)
    {
        if (r == 1) { if (learning) proc.cancelMidiLearn(); else proc.startMidiLearn (paramIndex); }
        if (r == 2) proc.clearMidiForParam (paramIndex);
        if (r == 3) slider.setValue (slider.getDoubleClickReturnValue(), sendNotificationSync);
        refreshLearnState();
    });
}

ChoiceCell::ChoiceCell (MikroProcessor& p, const String& paramID, const String& cap) : caption (cap)
{
    if (auto* c = dynamic_cast<AudioParameterChoice*> (p.apvts.getParameter (paramID)))
        box.addItemList (c->choices, 1);
    box.setJustificationType (Justification::centred);
    addAndMakeVisible (box);
    att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, paramID, box);
}

void ChoiceCell::resized()
{
    auto r = getLocalBounds();
    if (caption.isNotEmpty()) r.removeFromBottom (30);
    box.setBounds (r.withSizeKeepingCentre (r.getWidth() - 6, 26));
}

void ChoiceCell::paint (Graphics& g)
{
    g.setFont (sans (12.5f));
    g.setColour (Pal::text.withAlpha (0.88f));
    g.drawText (caption, getLocalBounds().removeFromBottom (30).removeFromTop (16), Justification::centred);
}

ToggleCell::ToggleCell (MikroProcessor& p, const String& paramID, const String& cap, const String& onText) : caption (cap)
{
    button.setButtonText (onText);
    button.setClickingTogglesState (true);
    addAndMakeVisible (button);
    att = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, paramID, button);
}

void ToggleCell::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (30);
    button.setBounds (r.withSizeKeepingCentre (r.getWidth() - 8, 26));
}

void ToggleCell::paint (Graphics& g)
{
    g.setFont (sans (12.5f));
    g.setColour (Pal::text.withAlpha (0.88f));
    g.drawText (caption, getLocalBounds().removeFromBottom (30).removeFromTop (16), Justification::centred);
}

// =============================================================================
//  Section
// =============================================================================
Section::Section (String t, String s, int c, int i) : cols (c), title (std::move (t)), subtitle (std::move (s)), index (i) {}

void Section::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (Pal::panel);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (Pal::line);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);

    auto head = getLocalBounds().reduced (12, 0).removeFromTop (30);
    if (index > 0)
    {
        g.setFont (mono (11.0f));
        g.setColour (Pal::accent.withAlpha (0.8f));
        g.drawText (String (index), head.removeFromLeft (14), Justification::centredLeft);
    }
    g.setFont (sans (13.0f, true));
    g.setColour (Pal::text);
    const int tw = GlyphArrangement::getStringWidthInt (sans (13.0f, true), title) + 10;
    g.drawText (title, head.removeFromLeft (tw), Justification::centredLeft);
    g.setFont (sans (11.0f));
    g.setColour (Pal::muted);
    g.drawText (subtitle, head, Justification::centredLeft);
    g.setColour (Pal::line);
    g.drawHorizontalLine (30, 12.0f, (float) getWidth() - 12.0f);
}

void Section::resized()
{
    auto area = getLocalBounds().reduced (6, 0);
    area.removeFromTop (36);
    area.removeFromBottom (4);
    const int rows = (items.size() + cols - 1) / jmax (1, cols);
    const int cw = area.getWidth() / jmax (1, cols);
    const int rh = rows > 0 ? jmin (100, area.getHeight() / rows) : 0;
    for (int i = 0; i < items.size(); ++i)
        items[i]->setBounds (area.getX() + (i % cols) * cw, area.getY() + (i / cols) * rh, cw, rh);
}

// =============================================================================
//  StrandView
// =============================================================================
void StrandView::tick()
{
    auto& d = proc.display;
    const bool active = d.activeVoices.load() > 0;
    const bool arrested = d.arrested.load();
    if (arrested) cyclePhase += (0.83f - cyclePhase) * 0.25f;           // parked in G2/M
    else if (active) { cyclePhase += 0.012f; if (cyclePhase >= 1.0f) cyclePhase -= 1.0f; }
    repaint();
}

void StrandView::paint (Graphics& g)
{
    auto& d = proc.display;
    const int len = jlimit (0, Strand::kMax, d.len.load());
    const int refLen = jmax (1, d.refLen.load());
    const int unitLen = jmax (1, d.motifLen.load());
    const int load = d.load.load();
    const bool arrested = d.arrested.load();
    const bool active = d.activeVoices.load() > 0;
    const float reporter = jlimit (0.0f, 1.0f, d.reporter.load());
    const int frameOff = d.frameOffset.load();
    const Colour repCol = roundToInt (proc.apvts.getRawParameterValue (PID::repcolour)->load()) == 0
                            ? Colour (0xff7ee06a) : Colour (0xffe0604f);

    uint8_t base[Strand::kMax], orig[Strand::kMax];
    for (int i = 0; i < len; ++i) { base[i] = d.base[(size_t) i].load(); orig[i] = d.orig[(size_t) i].load(); }

    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (Pal::panel); g.fillRoundedRectangle (bounds, 5.0f);
    g.setColour (Pal::line);  g.drawRoundedRectangle (bounds, 5.0f, 1.0f);

    // ---- header ---------------------------------------------------------------
    auto head = getLocalBounds().reduced (12, 0).removeFromTop (30);
    g.setFont (sans (13.0f, true)); g.setColour (Pal::text);
    g.drawText ("STRAND", head.removeFromLeft (64), Justification::centredLeft);
    g.setFont (sans (11.0f)); g.setColour (Pal::muted);
    g.drawText (active ? "live repeat tract of the most recent voice" : "reference tract  (play a note)", head.removeFromLeft (260), Justification::centredLeft);

    // cell-cycle bar (G1 | S | G2/M), after the model figure in Campregher et al. 2008
    {
        auto cb = Rectangle<float> ((float) getWidth() - 250.0f, 9.0f, 236.0f, 12.0f);
        const float w1 = cb.getWidth() * 0.42f, w2 = cb.getWidth() * 0.33f;
        auto seg1 = cb.withWidth (w1), seg2 = cb.withX (cb.getX() + w1).withWidth (w2), seg3 = cb.withLeft (cb.getX() + w1 + w2);
        g.setColour (Pal::panelHi);
        g.fillRect (seg1.reduced (1, 0)); g.fillRect (seg2.reduced (1, 0));
        g.setColour (arrested ? Pal::accent.withAlpha (0.55f) : Pal::panelHi);
        g.fillRect (seg3.reduced (1, 0));
        g.setFont (mono (9.5f));
        g.setColour (Pal::muted);
        g.drawText ("G1", seg1, Justification::centred);
        g.drawText ("S", seg2, Justification::centred);
        g.setColour (arrested ? Pal::bg : Pal::muted);
        g.drawText (arrested ? "G2/M hold" : "G2/M", seg3, Justification::centred);
        if (active)
        {
            const float mx = cb.getX() + cyclePhase * cb.getWidth();
            g.setColour (Pal::text);
            g.fillRect (mx - 1.0f, cb.getY() - 3.0f, 2.0f, cb.getHeight() + 6.0f);
        }
        g.setFont (sans (10.5f)); g.setColour (Pal::muted);
        g.drawText ("checkpoint", Rectangle<float> (cb.getX() - 72.0f, cb.getY() - 2.0f, 68.0f, 16.0f), Justification::centredRight);
    }

    g.setColour (Pal::line);
    g.drawHorizontalLine (30, 12.0f, (float) getWidth() - 12.0f);

    // legend (header)
    {
        auto legend = Rectangle<float> (300.0f, 8.0f, 200.0f, 14.0f);
        const char* names[4] = { "A", "C", "G", "T" };
        for (int b = 0; b < 4; ++b)
        {
            auto cell = legend.removeFromLeft (26.0f);
            g.setColour (Pal::forBase (b)); g.fillRect (cell.removeFromLeft (10.0f).withSizeKeepingCentre (10.0f, 2.0f));
            g.setFont (mono (10.5f)); g.drawText (names[b], cell.withTrimmedLeft (4.0f), Justification::centredLeft);
        }
        g.setColour (Pal::accent); g.fillRect (legend.removeFromLeft (10.0f).withSizeKeepingCentre (10.0f, 2.0f));
        g.setFont (sans (10.5f)); g.setColour (Pal::muted);
        g.drawText ("changed base", legend.withTrimmedLeft (4.0f), Justification::centredLeft);
    }

    // ---- geometry: fixed scale per reference so length changes are visible ---
    auto full = getLocalBounds().toFloat().reduced (14.0f, 0.0f).withTrimmedTop (38.0f).withTrimmedBottom (10.0f);
    auto plot = full.withTrimmedLeft (30.0f);
    const float slots = (float) refLen * 1.25f;
    const float bw = plot.getWidth() / slots;
    const float lettersY = plot.getY();
    const bool showLetters = bw >= 6.5f;
    const float peakTop = lettersY + (showLetters ? 18.0f : 4.0f);
    const float peakBase = plot.getY() + plot.getHeight() * 0.54f;
    const float peakH = peakBase - peakTop;

    // reference extent
    const float refEnd = plot.getX() + (float) refLen * bw;
    g.setColour (Pal::faint.withAlpha (0.35f));
    g.fillRect (Rectangle<float> (refEnd, peakTop, 1.0f, peakH));

    // reporter: the construct is read and starts to glow
    if (reporter > 0.004f)
    {
        const auto glow = Rectangle<float> (plot.getX() - 6.0f, peakTop - 4.0f, plot.getWidth() + 12.0f, peakH + 10.0f);
        ColourGradient grad (repCol.withAlpha (0.30f * reporter), glow.getCentreX(), glow.getBottom(),
                             repCol.withAlpha (0.0f), glow.getCentreX(), glow.getY() - glow.getHeight() * 0.25f, false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (glow, 4.0f);
        g.setColour (repCol.withAlpha (0.45f * reporter));
        g.drawRoundedRectangle (glow, 4.0f, 1.0f);
    }

    auto pseudo = [] (int i) { float v = std::sin ((float) i * 12.9898f) * 43758.5453f; return v - std::floor (v); };

    // letters
    if (showLetters)
    {
        g.setFont (mono (jlimit (8.0f, 13.0f, bw * 1.15f)));
        for (int i = 0; i < len; ++i)
        {
            const float x = plot.getX() + (float) i * bw;
            if (x > plot.getRight() - bw) break;
            const char ch = "ACGT"[base[i] & 3];
            const bool mut = base[i] != orig[i];
            g.setColour (Pal::forBase (base[i]).withAlpha (mut ? 1.0f : 0.75f));
            g.drawText (String::charToString (ch), Rectangle<float> (x, lettersY, bw, 16.0f), Justification::centred);
            if (mut) { g.setColour (Pal::accent); g.fillRect (x + 1.0f, lettersY + 15.0f, bw - 2.0f, 1.5f); }
        }
    }

    // chromatogram-style traces, one per base
    const int px0 = (int) plot.getX(), px1 = (int) plot.getRight();
    for (int b = 0; b < 4; ++b)
    {
        Path p; bool started = false;
        for (int px = px0; px <= px1; px += 1)
        {
            const float pos = ((float) px - plot.getX()) / bw - 0.5f;
            const int c = (int) std::round (pos);
            float y = 0.0f;
            for (int i = jmax (0, c - 3); i <= jmin (len - 1, c + 3); ++i)
                if (base[i] == b)
                {
                    const float dx = pos - (float) i;
                    const float hgt = 0.55f + 0.42f * pseudo (i * 4 + b);
                    y += hgt * std::exp (-dx * dx / (2.0f * 0.17f));
                }
            const float yy = peakBase - jmin (1.05f, y) * peakH;
            if (! started) { p.startNewSubPath ((float) px, yy); started = true; } else p.lineTo ((float) px, yy);
        }
        g.setColour (Pal::forBase (b).withAlpha (0.9f));
        g.strokePath (p, PathStrokeType (1.3f));
    }
    g.setColour (Pal::line);
    g.fillRect (plot.getX(), peakBase, plot.getWidth(), 1.0f);

    // changed-base markers on the baseline
    for (int i = 0; i < len; ++i)
        if (base[i] != orig[i])
        {
            const float x = plot.getX() + ((float) i + 0.5f) * bw;
            g.setColour (Pal::accent);
            g.fillEllipse (x - 2.0f, peakBase - 2.0f, 4.0f, 4.0f);
        }

    // ---- rulers: reference vs current, ticks at repeat-unit boundaries ------
    const float rulerY = peakBase + 12.0f;
    g.setFont (mono (10.0f));
    auto drawRuler = [&] (float y, int n, Colour col, const String& tag)
    {
        g.setColour (Pal::muted);
        g.drawText (tag, Rectangle<float> (full.getX(), y - 7.0f, 28.0f, 14.0f), Justification::centredLeft);
        g.setColour (col.withAlpha (0.75f));
        const float x1 = jmin (plot.getRight(), plot.getX() + (float) n * bw);
        g.fillRect (plot.getX(), y, x1 - plot.getX(), 2.0f);
        for (int u = 0; u * unitLen <= n; ++u)
        {
            const float x = plot.getX() + (float) (u * unitLen) * bw;
            if (x > plot.getRight()) break;
            g.fillRect (x - 0.5f, y - 3.0f, 1.0f, 8.0f);
        }
    };
    const int diff = len - refLen;
    drawRuler (rulerY, refLen, Pal::muted, "ref");
    drawRuler (rulerY + 14.0f, len, diff == 0 ? Pal::text : Pal::accent, "now");

    // ---- bottom row: single cycle + readout ---------------------------------
    auto bottom = Rectangle<float> (full.getX(), rulerY + 28.0f, full.getWidth(), full.getBottom() - (rulerY + 28.0f));
    auto wave = bottom.removeFromLeft (bottom.getWidth() * 0.58f);
    bottom.removeFromLeft (16.0f);
    if (wave.getHeight() > 12.0f)
    {
        g.setColour (Pal::bg.withAlpha (0.6f)); g.fillRoundedRectangle (wave, 3.0f);
        Path w; float peak = 1e-3f;
        for (int k = 0; k < 256; ++k) peak = jmax (peak, std::abs (d.wave[(size_t) k].load()));
        for (int k = 0; k < 256; ++k)
        {
            const float x = wave.getX() + 4.0f + (wave.getWidth() - 8.0f) * (float) k / 255.0f;
            const float y = wave.getCentreY() - d.wave[(size_t) k].load() / peak * wave.getHeight() * 0.4f;
            if (k == 0) w.startNewSubPath (x, y); else w.lineTo (x, y);
        }
        g.setColour (Pal::text.withAlpha (active ? 0.85f : 0.3f));
        g.strokePath (w, PathStrokeType (1.2f));
        g.setFont (sans (10.5f)); g.setColour (Pal::muted);
        g.drawText ("one cycle", wave.reduced (6.0f, 2.0f), Justification::topLeft);
    }

    const String motif = motifNames()[jlimit (0, motifNames().size() - 1, roundToInt (proc.apvts.getRawParameterValue (PID::motif)->load()))];
    String shift = diff == 0 ? String ("in frame") : ((diff > 0 ? "+" : "") + String (diff) + " nt");
    if (diff != 0 && diff % unitLen == 0) shift << "  (" << (diff > 0 ? "+" : "") << diff / unitLen << (std::abs (diff / unitLen) == 1 ? " unit)" : " units)");
    else if (diff != 0) shift << "  (out of frame)";

    g.setFont (mono (11.0f));
    g.setColour (Pal::muted);
    g.drawText ("ref  (" + motif + ")" + String (refLen / unitLen) + "  " + String (refLen) + " nt", bottom.removeFromTop (15.0f), Justification::centredLeft);
    g.setColour (diff == 0 ? Pal::text : Pal::accent);
    g.drawText ("now  " + String (len) + " nt  " + shift, bottom.removeFromTop (15.0f), Justification::centredLeft);
    auto repRow = bottom.removeFromTop (15.0f);
    {
        auto dot = repRow.removeFromLeft (14.0f);
        g.setColour (Pal::panelHi); g.fillEllipse (dot.withSizeKeepingCentre (7.0f, 7.0f));
        if (reporter > 0.004f)
        {
            g.setColour (repCol.withAlpha (0.25f * reporter));
            g.fillEllipse (dot.withSizeKeepingCentre (13.0f, 13.0f));
            g.setColour (repCol.withAlpha (jmin (1.0f, 0.25f + reporter)));
            g.fillEllipse (dot.withSizeKeepingCentre (7.0f, 7.0f));
        }
        g.setFont (mono (10.0f));
        g.setColour (reporter > 0.02f ? repCol : Pal::muted);
        g.drawText (String ("reporter  frame ") + (frameOff == 0 ? String ("0  dark")
                      : "+" + String (frameOff) + (reporter > 0.02f ? "  expressing" : "  silent")),
                    repRow, Justification::centredLeft);
    }
    auto meterRow = bottom.removeFromTop (16.0f);
    g.setFont (sans (10.5f)); g.setColour (Pal::muted);
    g.drawText ("load " + String (load), meterRow.removeFromLeft (56.0f), Justification::centredLeft);
    auto meter = meterRow.withSizeKeepingCentre (meterRow.getWidth(), 6.0f);
    g.setColour (Pal::panelHi); g.fillRect (meter);
    g.setColour (arrested ? Pal::accent : Pal::text.withAlpha (0.75f));
    g.fillRect (meter.withWidth (meter.getWidth() * jmin (1.0f, (float) load / 24.0f)));
}

// =============================================================================
//  ModNetwork
// =============================================================================
void ModNetwork::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (4.0f);
    g.setColour (Pal::bg.withAlpha (0.55f)); g.fillRoundedRectangle (r, 4.0f);
    r.reduce (8.0f, 8.0f);

    const auto& srcN = modSourceNames(); const auto& dstN = modDestNames();
    const int ns = srcN.size() - 1, nd = dstN.size() - 1;
    auto srcPt = [&] (int i) { return Point<float> (r.getX() + 64.0f, r.getY() + r.getHeight() * ((float) i + 0.5f) / (float) ns); };
    auto dstPt = [&] (int i) { return Point<float> (r.getRight() - 64.0f, r.getY() + r.getHeight() * ((float) i + 0.5f) / (float) nd); };

    bool usedS[16] {}, usedD[16] {};
    for (int s = 0; s < kNumModSlots; ++s)
    {
        const int src = roundToInt (proc.apvts.getRawParameterValue (PID::msrc (s))->load());
        const int dst = roundToInt (proc.apvts.getRawParameterValue (PID::mdst (s))->load());
        const float amt = proc.apvts.getRawParameterValue (PID::mamt (s))->load();
        if (src <= 0 || dst <= 0) continue;
        usedS[src] = usedD[dst] = true;
        const auto a = srcPt (src - 1), b = dstPt (dst - 1);
        Path p; p.startNewSubPath (a);
        p.cubicTo (a.x + 60.0f, a.y, b.x - 60.0f, b.y, b.x, b.y);
        g.setColour ((amt >= 0 ? Pal::accent : Pal::baseT).withAlpha (0.25f + 0.65f * std::abs (amt)));
        g.strokePath (p, PathStrokeType (0.8f + 3.0f * std::abs (amt)));
    }

    g.setFont (sans (10.5f));
    for (int i = 0; i < ns; ++i)
    {
        const auto p = srcPt (i);
        g.setColour (usedS[i + 1] ? Pal::text : Pal::faint);
        g.fillEllipse (p.x - 3.5f, p.y - 3.5f, 7.0f, 7.0f);
        g.setColour (usedS[i + 1] ? Pal::text : Pal::muted);
        g.drawText (srcN[i + 1], Rectangle<float> (p.x - 70.0f, p.y - 7.0f, 62.0f, 14.0f), Justification::centredRight);
    }
    for (int i = 0; i < nd; ++i)
    {
        const auto p = dstPt (i);
        g.setColour (usedD[i + 1] ? Pal::text : Pal::faint);
        g.fillEllipse (p.x - 3.5f, p.y - 3.5f, 7.0f, 7.0f);
        g.setColour (usedD[i + 1] ? Pal::text : Pal::muted);
        g.drawText (dstN[i + 1], Rectangle<float> (p.x + 8.0f, p.y - 7.0f, 62.0f, 14.0f), Justification::centredLeft);
    }
}

// =============================================================================
//  Content
// =============================================================================
Content::Content (MikroProcessor& p)
    : proc (p), strandView (p), modNet (p),
      secStrand ("SOURCE", "motif & oscillators", 5),
      secVar  ("VARIATION", "where change enters", 3, 1),
      secRep  ("REPAIR", "& checkpoint", 2, 2),
      secFilt ("FILTER", "", 3, 3),
      secFEnv ("FILTER ENV", "", 2),
      secAmp  ("AMP", "", 3, 4),
      secPlay ("PLAY", "voices & MIDI", 2),
      secMod  ("MODULATION", "LFO and routing", 1),
      secRpt  ("REPORTER", "reading frame", 2),
      secFx   ("EFFECTS", String::fromUTF8 ("drive \xc2\xb7 chorus \xc2\xb7 echo \xc2\xb7 space"), 4, 5),
      keyboard (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    auto K = [&] (Section& s, const char* id, const char* cap, bool bip = false) { s.addItem (make<Knob> (proc, id, cap, bip)); };
    auto C = [&] (Section& s, const String& id, const char* cap) { s.addItem (make<ChoiceCell> (proc, id, cap)); };

    // STRAND
    C (secStrand, PID::motif, "Motif");
    K (secStrand, PID::repeats, "Repeats");
    K (secStrand, PID::focus, "Focus");
    K (secStrand, PID::contrast, "Contrast");
    K (secStrand, PID::spread, "Spread");
    K (secStrand, PID::tune, "Tune", true);
    K (secStrand, PID::fine, "Fine", true);
    K (secStrand, PID::sub, "Sub");
    K (secStrand, PID::noise, "Noise");
    // VARIATION
    K (secVar, PID::slip, "Slippage");
    K (secVar, PID::mismatch, "Mismatch");
    secVar.addItem (make<ToggleCell> (proc, PID::inherit, "Inherit", "lineage"));
    K (secVar, PID::stress, "Stress");
    K (secVar, PID::fidelity, "Fidelity");
    secVar.addItem (make<ToggleCell> (proc, PID::hold, "Hold", "frozen"));
    // REPAIR
    K (secRep, PID::repair, "Repair");
    K (secRep, PID::checkpoint, "Checkpoint");
    K (secRep, PID::arrest, "Arrest");
    K (secRep, PID::depth, "Depth");
    // FILTER
    K (secFilt, PID::cutoff, "Cutoff");
    K (secFilt, PID::reso, "Resonance");
    K (secFilt, PID::fenv, "Env Amt", true);
    C (secFilt, PID::fmode, "Mode");
    K (secFilt, PID::fkey, "Key Track");
    K (secFilt, PID::fvel, "Velocity");
    K (secFEnv, PID::fA, "Attack"); K (secFEnv, PID::fD, "Decay");
    K (secFEnv, PID::fS, "Sustain"); K (secFEnv, PID::fR, "Release");
    // AMP
    K (secAmp, PID::aA, "Attack"); K (secAmp, PID::aD, "Decay"); K (secAmp, PID::aS, "Sustain");
    K (secAmp, PID::aR, "Release"); K (secAmp, PID::velsens, "Velocity"); K (secAmp, PID::level, "Level");
    // PLAY
    C (secRpt, PID::repframe, "Frame");
    C (secRpt, PID::repcolour, "Colour");
    K (secRpt, PID::reprise, "Rise");
    K (secRpt, PID::repfall, "Fall");
    C (secPlay, PID::vmode, "Voices");
    K (secPlay, PID::glide, "Glide");
    K (secPlay, PID::bend, "Bend");
    K (secPlay, PID::width, "Width");
    // FX
    K (secFx, PID::drive, "Drive"); K (secFx, PID::chorus, "Chorus");
    K (secFx, PID::rsize, "Space Size"); K (secFx, PID::rmix, "Space Mix");
    K (secFx, PID::dtime, "Echo Time"); K (secFx, PID::dfb, "Feedback"); K (secFx, PID::dmix, "Echo Mix");

    for (auto* s : { &secStrand, &secVar, &secRep, &secFilt, &secFEnv, &secAmp, &secPlay, &secMod, &secRpt, &secFx })
        addAndMakeVisible (s);
    addAndMakeVisible (strandView);

    // MOD section is laid out by hand (LFO knobs, 4 slot rows, network)
    for (auto* c : { (Component*) make<Knob> (proc, PID::lforate, "LFO Rate"),
                     (Component*) make<ChoiceCell> (proc, PID::lfoshape, "Shape"),
                     (Component*) make<ChoiceCell> (proc, PID::lfosync, "Sync") })
        secMod.addAndMakeVisible (c);
    for (int s = 0; s < kNumModSlots; ++s)
    {
        auto* src = make<ChoiceCell> (proc, PID::msrc (s), "");
        auto* dst = make<ChoiceCell> (proc, PID::mdst (s), "");
        auto* amt = make<Knob> (proc, PID::mamt (s), "", true);
        secMod.addAndMakeVisible (src); secMod.addAndMakeVisible (dst); secMod.addAndMakeVisible (amt);
        src->box.onChange = [this] { modNet.repaint(); };
        dst->box.onChange = [this] { modNet.repaint(); };
    }
    secMod.addAndMakeVisible (modNet);

    // header / presets
    addAndMakeVisible (presetBox); addAndMakeVisible (prevBtn); addAndMakeVisible (nextBtn); addAndMakeVisible (saveBtn);
    addAndMakeVisible (randBtn);
    randBtn.setTooltip ("Randomise the sound (voice mode, bend and level stay as they are)");
    randBtn.onClick = [this] { proc.randomizePatch(); };
    presetBox.setJustificationType (Justification::centred);
    presetBox.onChange = [this] { choosePreset (presetBox.getSelectedId()); };
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (+1); };
    saveBtn.onClick = [this] { savePreset(); };
    descLabel.setFont (sans (12.5f));
    descLabel.setColour (Label::textColourId, Pal::muted);
    descLabel.setJustificationType (Justification::centredLeft);
    descLabel.setMinimumHorizontalScale (0.8f);
    addAndMakeVisible (descLabel);

    keyboard.setColour (MidiKeyboardComponent::whiteNoteColourId, Pal::text.withAlpha (0.88f));
    keyboard.setColour (MidiKeyboardComponent::blackNoteColourId, Pal::panelHi);
    keyboard.setColour (MidiKeyboardComponent::keySeparatorLineColourId, Pal::bg);
    keyboard.setColour (MidiKeyboardComponent::keyDownOverlayColourId, Pal::accent.withAlpha (0.7f));
    keyboard.setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, Pal::accent.withAlpha (0.25f));
    keyboard.setColour (MidiKeyboardComponent::shadowColourId, Colours::transparentBlack);
    keyboard.setColour (MidiKeyboardComponent::upDownButtonBackgroundColourId, Pal::panel);
    keyboard.setColour (MidiKeyboardComponent::upDownButtonArrowColourId, Pal::muted);
    keyboard.setLowestVisibleKey (36);
    keyboard.setKeyWidth (19.0f);
    addAndMakeVisible (keyboard);

    rebuildPresetList();
    setSize (W, H);
}

void Content::paint (Graphics& g)
{
    g.fillAll (Pal::bg);
    // title
    g.setColour (Pal::text);
    g.setFont (FontOptions (25.0f, Font::bold).withKerningFactor (0.12f));
    g.drawText ("MIKROSATELLIT", 18, 10, 300, 30, Justification::centredLeft);
    g.setFont (sans (12.0f)); g.setColour (Pal::muted);
    g.drawText (String::fromUTF8 ("repeat  \xc2\xb7  slip  \xc2\xb7  repair"), 20, 40, 300, 16, Justification::centredLeft);

    // a short repeat motif as a header ornament: (CA) units
    g.setFont (mono (11.0f));
    const char* orn = "CACACACACACACACACACACACACA";
    for (int i = 0; orn[i] != 0; ++i)
    {
        g.setColour (Pal::forBase (orn[i] == 'C' ? 1 : 0).withAlpha (0.55f));
        g.drawText (String::charToString (orn[i]), 1000 + i * 8, 14, 8, 14, Justification::centred);
    }
    g.setFont (sans (11.0f)); g.setColour (Pal::muted);
    // Taken from the project version in CMakeLists.txt. It used to be typed in
    // here, which is how the window still said v1.2.0 in 1.3.0.
   #ifndef MKS_VERSION
    #define MKS_VERSION "dev"
   #endif
    g.drawText (String::fromUTF8 ("trockenmoos audio  \xc2\xb7  v") + MKS_VERSION, W - 240, 38, 222, 14, Justification::centredRight);

    // signal flow arrows between numbered sections (row 2)
    g.setColour (Pal::accent.withAlpha (0.5f));
    const Section* flow[] = { &secVar, &secRep, &secFilt };
    for (int i = 0; i < 2; ++i)
    {
        const float x0 = (float) flow[i]->getRight(), x1 = (float) flow[i + 1]->getX();
        const float y = (float) flow[i]->getY() + 15.0f;
        g.drawArrow (Line<float> (x0 + 1.0f, y, x1 - 1.0f, y), 1.0f, 5.0f, 5.0f);
    }
}

void Content::resized()
{
    // header
    prevBtn.setBounds (380, 14, 28, 26);
    presetBox.setBounds (412, 14, 300, 26);
    nextBtn.setBounds (716, 14, 28, 26);
    saveBtn.setBounds (750, 14, 60, 26);
    randBtn.setBounds (816, 14, 74, 26);
    descLabel.setBounds (380, 42, 600, 18);

    const int m = 16, gap = 12;
    int y = 68;
    strandView.setBounds (m, y, 820, 236);
    secStrand.setBounds (m + 820 + gap, y, W - 2 * m - 820 - gap, 236);
    y += 236 + gap;

    // row 2
    const int rowH = 236;
    auto colW = [] (int cols) { return cols * 74 + 12; };
    int x = m;
    for (auto* s : { &secVar, &secRep, &secFilt, &secFEnv, &secAmp, &secPlay })
    {
        const int w = colW (s->cols);
        s->setBounds (x, y, w, rowH);
        x += w + gap;
    }
    // stretch last to the edge
    secPlay.setBounds (secPlay.getX(), y, W - m - secPlay.getX(), rowH);
    y += rowH + gap;

    // row 3
    const int row3H = H - y - 84;
    secFx.setBounds (W - m - colW (4) - 30, y, colW (4) + 30, row3H);
    secRpt.setBounds (secFx.getX() - gap - colW (2), y, colW (2), row3H);
    secMod.setBounds (m, y, secRpt.getX() - gap - m, row3H);

    // MOD internal layout
    {
        auto r = secMod.getLocalBounds().reduced (10, 0);
        r.removeFromTop (36);
        auto lfoCol = r.removeFromLeft (84);
        const auto kids = secMod.getChildren();
        // children order: lfo rate, shape, sync, then (src,dst,amt) * 4, then network
        kids[0]->setBounds (lfoCol.removeFromTop (74));
        kids[1]->setBounds (lfoCol.removeFromTop (58));
        kids[2]->setBounds (lfoCol.removeFromTop (58));
        r.removeFromLeft (10);
        auto slots = r.removeFromLeft (296);
        const int sh = jmin (46, slots.getHeight() / kNumModSlots);
        for (int s = 0; s < kNumModSlots; ++s)
        {
            auto row = slots.removeFromTop (sh);
            auto* src = kids[3 + s * 3]; auto* dst = kids[4 + s * 3]; auto* amt = kids[5 + s * 3];
            src->setBounds (row.removeFromLeft (114));
            row.removeFromLeft (14);
            dst->setBounds (row.removeFromLeft (114));
            amt->setBounds (row.removeFromLeft (54));
        }
        r.removeFromLeft (8);
        modNet.setBounds (r.withTrimmedBottom (6));
    }

    keyboard.setBounds (m, H - 76, W - 2 * m, 64);
}

void Content::timerTick()
{
    strandView.tick();
    if (proc.presetSerial.load() != lastPresetSerial)
    {
        lastPresetSerial = proc.presetSerial.load();
        rebuildPresetList();
        modNet.repaint();
    }
    if (++slowCounter >= 6)
    {
        slowCounter = 0;
        for (auto* c : owned) if (auto* k = dynamic_cast<Knob*> (c)) k->refreshLearnState();
        modNet.repaint();
    }
}

void Content::rebuildPresetList()
{
    presetBox.clear (dontSendNotification);
    presetBox.addSectionHeading ("Factory");
    const auto& fp = factoryPresets();
    for (int i = 0; i < (int) fp.size(); ++i) presetBox.addItem (fp[(size_t) i].name, i + 1);
    userFiles = proc.getUserPresetFiles();
    if (! userFiles.isEmpty())
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("User");
        for (int i = 0; i < userFiles.size(); ++i) presetBox.addItem (userFiles[i].getFileNameWithoutExtension(), 1000 + i);
    }
    const int fi = proc.getCurrentFactoryIndex();
    if (fi >= 0) presetBox.setSelectedId (fi + 1, dontSendNotification);
    else
    {
        int id = 0;
        for (int i = 0; i < userFiles.size(); ++i) if (userFiles[i].getFileNameWithoutExtension() == proc.getPresetName()) id = 1000 + i;
        if (id > 0) presetBox.setSelectedId (id, dontSendNotification);
        else presetBox.setText (proc.getPresetName(), dontSendNotification);
    }
    descLabel.setText (proc.getPresetDescription(), dontSendNotification);
}

void Content::choosePreset (int id)
{
    if (id <= 0) return;
    if (id < 1000) proc.loadFactoryPreset (id - 1);
    else if (juce::isPositiveAndBelow (id - 1000, userFiles.size())) proc.loadUserPreset (userFiles[id - 1000]);
}

void Content::stepPreset (int delta)
{
    Array<int> ids;
    for (int i = 0; i < presetBox.getNumItems(); ++i) ids.add (presetBox.getItemId (i));
    if (ids.isEmpty()) return;
    int idx = ids.indexOf (presetBox.getSelectedId());
    idx = (idx < 0 ? 0 : (idx + delta + ids.size()) % ids.size());
    choosePreset (ids[idx]);
}

void Content::savePreset()
{
    auto* w = new AlertWindow ("Save preset", "Stored in: " + MikroProcessor::getUserPresetFolder().getFullPathName(), MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.getCurrentFactoryIndex() >= 0 ? proc.getPresetName() + " (mine)" : proc.getPresetName(), "Name");
    w->addTextEditor ("desc", "", "Description");
    w->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    SafePointer<Content> safe (this);
    w->enterModalState (true, ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (result != 1 || safe == nullptr) return;
        const auto name = w->getTextEditorContents ("name").trim();
        const auto desc = w->getTextEditorContents ("desc").trim();
        if (name.isNotEmpty()) safe->storePreset (name, desc.isEmpty() ? String ("User preset") : desc, false);
    }), true);
}

void Content::storePreset (String name, String description, bool replaceConfirmed)
{
    const auto file = MikroProcessor::getUserPresetFolder()
                        .getChildFile (File::createLegalFileName (name) + ".mkspreset");

    // Up to 1.3.0 an existing preset was replaced without a word, and the result
    // of saveUserPreset() was thrown away, so a failed write looked like success.
    // The name is compared the way it ends up on disk, ignoring case, because the
    // file systems we ship to disagree about that.
    if (! replaceConfirmed)
    {
        bool exists = file.existsAsFile();
        if (! exists)
            for (auto& e : MikroProcessor::getUserPresetFolder().findChildFiles (File::findFiles, false, "*.mkspreset"))
                if (e.getFileName().equalsIgnoreCase (file.getFileName())) { exists = true; break; }

        if (exists)
        {
            SafePointer<Content> safe (this);
            AlertWindow::showOkCancelBox (MessageBoxIconType::QuestionIcon, "Replace preset?",
                file.getFileName() + " already exists. Replace it?", "Replace", "Cancel", this,
                ModalCallbackFunction::create ([safe, name, description] (int r)
                { if (r == 1 && safe != nullptr) safe->storePreset (name, description, true); }));
            return;
        }
    }

    if (proc.saveUserPreset (name, description))
        rebuildPresetList();
    else
        AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Could not save the preset",
            "Writing " + file.getFullPathName() + " failed. Check that the folder exists and is writable.", "OK", this);
}

// =============================================================================
//  Editor (scales the fixed-size content to the window)
// =============================================================================
MikroEditor::MikroEditor (MikroProcessor& p) : AudioProcessorEditor (p), content (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (content);
    setResizable (true, true);
    setResizeLimits (Content::W / 2, Content::H / 2, Content::W * 2, Content::H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) Content::W / (double) Content::H);
    setSize ((int) (Content::W * 0.9), (int) (Content::H * 0.9));
    startTimerHz (30);
}

MikroEditor::~MikroEditor() { stopTimer(); setLookAndFeel (nullptr); }

void MikroEditor::resized()
{
    const float s = (float) getWidth() / (float) Content::W;
    content.setTransform (AffineTransform::scale (s));
    content.setBounds (0, 0, Content::W, Content::H);
}

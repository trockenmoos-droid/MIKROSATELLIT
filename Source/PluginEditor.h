#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// -----------------------------------------------------------------------------
//  Palette — dark moss ground, one lichen accent, four muted "base" colours
//  borrowed from the four-trace convention of a sequencing chromatogram.
// -----------------------------------------------------------------------------
namespace Pal
{
    const juce::Colour bg       { 0xff0e120e };
    const juce::Colour panel    { 0xff151b14 };
    const juce::Colour panelHi  { 0xff1b2319 };
    const juce::Colour line     { 0xff28321f };
    const juce::Colour text     { 0xffdfe3d6 };
    const juce::Colour muted    { 0xff86907d };
    const juce::Colour faint    { 0xff4b5544 };
    const juce::Colour accent   { 0xffc2d36b };   // lichen
    const juce::Colour baseA    { 0xff7fae6a };
    const juce::Colour baseC    { 0xff6d8fb8 };
    const juce::Colour baseG    { 0xffcfcabb };
    const juce::Colour baseT    { 0xffc4705f };
    inline juce::Colour forBase (int b) { switch (b) { case 0: return baseA; case 1: return baseC; case 2: return baseG; default: return baseT; } }
}

class MikroLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MikroLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::FontOptions (13.0f); }
    juce::Font getPopupMenuFont() override { return juce::FontOptions (14.0f); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
};

// A rotary knob with a caption, value popup and right-click MIDI learn.
class Knob : public juce::Component, private juce::Slider::Listener
{
public:
    Knob (MikroProcessor& p, const juce::String& paramID, const juce::String& caption, bool bipolar = false);
    ~Knob() override;
    void resized() override;
    void paint (juce::Graphics&) override;
    void refreshLearnState();

private:
    struct LearnSlider : juce::Slider
    {
        std::function<void()> onPopup;
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu()) { if (onPopup) onPopup(); return; }
            juce::Slider::mouseDown (e);
        }
    };
    void sliderValueChanged (juce::Slider*) override {}
    void showMenu();

    MikroProcessor& proc;
    LearnSlider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    juce::String caption;
    int paramIndex = -1, cc = -1; bool learning = false;
};

class ChoiceCell : public juce::Component
{
public:
    ChoiceCell (MikroProcessor& p, const juce::String& paramID, const juce::String& caption);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::ComboBox box;
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
    juce::String caption;
};

class ToggleCell : public juce::Component
{
public:
    ToggleCell (MikroProcessor& p, const juce::String& paramID, const juce::String& caption, const juce::String& onText);
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    juce::ToggleButton button;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
    juce::String caption;
};

// A titled panel that lays its children out on a grid.
class Section : public juce::Component
{
public:
    Section (juce::String title, juce::String subtitle, int columns, int index = 0);
    void addItem (juce::Component* c) { items.add (c); addAndMakeVisible (c); }
    void paint (juce::Graphics&) override;
    void resized() override;
    int cols;
private:
    juce::String title, subtitle; int index;
    juce::Array<juce::Component*> items;
};

// The large live display: the current strand drawn as chromatogram-style peaks.
class StrandView : public juce::Component
{
public:
    explicit StrandView (MikroProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void tick();
private:
    MikroProcessor& proc;
    float cyclePhase = 0.0f;
    int lastSerial = -1;
};

// Routing display for the mod matrix: sources -> destinations as a small network.
class ModNetwork : public juce::Component
{
public:
    explicit ModNetwork (MikroProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    MikroProcessor& proc;
};

class Content : public juce::Component
{
public:
    static constexpr int W = 1240, H = 880;
    explicit Content (MikroProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerTick();

private:
    void rebuildPresetList();
    void choosePreset (int id);
    void stepPreset (int delta);
    void savePreset();
    void storePreset (juce::String name, juce::String description, bool replaceConfirmed);

    MikroProcessor& proc;
    juce::OwnedArray<juce::Component> owned;
    StrandView strandView;
    ModNetwork modNet;
    Section secStrand, secVar, secRep, secFilt, secFEnv, secAmp, secPlay, secMod, secRpt, secFx;
    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, saveBtn { "Save" }, randBtn { "Random" };
    juce::Label descLabel;
    juce::MidiKeyboardComponent keyboard;
    juce::TooltipWindow tips { this, 700 };
    juce::Array<juce::File> userFiles;
    int lastPresetSerial = -1, slowCounter = 0;

    template <typename T, typename... A> T* make (A&&... a)
    { auto* t = new T (std::forward<A> (a)...); owned.add (t); return t; }
};

class MikroEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MikroEditor (MikroProcessor&);
    ~MikroEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (Pal::bg); }
private:
    void timerCallback() override { content.timerTick(); }
    MikroLookAndFeel lnf;
    Content content;
};

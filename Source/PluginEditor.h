#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include "PluginProcessor.h"
#include "ui/Tooltip.h"

// 90-luvun lopun additiivisen syntikan (Kawai K5000 -henkinen) ulkoasu: grafiitinharmaa paneeli,
// valkoiset painatukset ja osiokehykset, sininen taustavalaistu LCD, jossa osasävelet näkyvät
// pylväinä, mustat uritetut nupit ja harmaat kumipainikkeet LEDillä.
class SpektriLook : public juce::LookAndFeel_V4
{
public:
    SpektriLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end,
                           juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> a) override
        { return kh::ui::tooltipBounds (t, p, a); }
    void drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) override { kh::ui::drawTooltip (*this, g, t, w, h); }
};

// Sininen LCD: osasävelet 1–64 pylväinä (kuten additiivisten syntikoiden harmoniset näytöt)
class LcdView : public juce::Component, private juce::Timer
{
public:
    explicit LcdView (SpektriProcessor&);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    SpektriProcessor& proc;
    sp::Params last;
    double combPh = 0, sievePh = 0;
};

class SpektriEditor : public juce::AudioProcessorEditor
{
public:
    explicit SpektriEditor (SpektriProcessor&);
    ~SpektriEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    struct Toggle
    {
        juce::ToggleButton button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
    };
    struct Section { juce::String title; juce::Rectangle<int> r; };

    Knob& knob (const char* pid, const juce::String& name, const juce::String& tip);
    Toggle& toggle (const char* pid, const juce::String& name, const juce::String& tip);
    void placeRow (juce::Rectangle<int> area, std::initializer_list<juce::Component*> items);
    juce::Rectangle<int> section (juce::Rectangle<int> r, const char* title);

    SpektriProcessor& proc;
    SpektriLook look;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Toggle>> toggles;
    std::map<juce::String, juce::Component*> byId;
    std::vector<Section> sections;

    juce::ComboBox presetBox, postBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> postAtt;
    LcdView lcd;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpektriEditor)
};

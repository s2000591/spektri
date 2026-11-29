#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include "PluginProcessor.h"

class SpektriLook : public juce::LookAndFeel_V4
{
public:
    SpektriLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end,
                           juce::Slider&) override;
    void drawGroupComponentOutline (juce::Graphics&, int w, int h, const juce::String& text,
                                    const juce::Justification&, juce::GroupComponent&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
};

class ModeView : public juce::Component, private juce::Timer
{
public:
    explicit ModeView (SpektriProcessor&);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    SpektriProcessor& proc;
    sp::Params last;
    double phase = 0;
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

    Knob& knob (const char* pid, const juce::String& name, const juce::String& tip);
    Toggle& toggle (const char* pid, const juce::String& name, const juce::String& tip);
    void placeRow (juce::Rectangle<int> area, std::initializer_list<juce::Component*> items);

    SpektriProcessor& proc;
    SpektriLook look;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Toggle>> toggles;
    std::map<juce::String, juce::Component*> byId;

    juce::GroupComponent gHit, gRes, gDecay, gOut;
    juce::ComboBox presetBox;
    ModeView modeView;
    juce::Label title, hint;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpektriEditor)
};

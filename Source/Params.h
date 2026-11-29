#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <utility>
#include <vector>
#include "Engine.h"

namespace sp
{
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

namespace id
{
    inline constexpr auto partials = "partials", stretch = "stretch", shift = "shift", bright = "bright", evenOdd = "evenOdd",
                          spread = "spread";
    inline constexpr auto vowel = "vowel", formant = "formant", combDensity = "combDensity", combDepth = "combDepth",
                          combRate = "combRate", shimmer = "shimmer";
    inline constexpr auto attack = "attack", decay = "decay", sustain = "sustain", release = "release", fade = "fade",
                          specEnv = "specEnv";
    inline constexpr auto tune = "tune", width = "width", spring = "spring", mono = "mono", glide = "glide", volume = "volume";
}

inline juce::String vowelName (float v)
{
    static const char* n[] = { "A", "E", "I", "O", "U" };
    const int a = juce::jlimit (0, 4, juce::roundToInt (v));
    return std::abs (v - (float) a) < 0.08f ? juce::String (n[a])
                                            : juce::String (n[juce::jlimit (0, 4, (int) v)]) + u8 ("→") + n[juce::jlimit (0, 4, (int) v + 1)];
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> v;
    auto fl = [&] (const char* pid, const char* name, NormalisableRange<float> r, float def,
                   std::function<String (float, int)> toText = nullptr)
    {
        auto attr = AudioParameterFloatAttributes();
        if (toText) attr = attr.withStringFromValueFunction (toText);
        v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { pid, 1 }, u8 (name), r, def, attr));
    };
    auto skewed = [] (float lo, float hi, float centre) { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); return r; };
    auto pct = [] (float x, int) { return String (roundToInt (x * 100.0f)) + " %"; };
    auto secs = [] (float x, int) { return x < 1.0f ? String (roundToInt (x * 1000.0f)) + " ms" : String (x, 2) + " s"; };
    auto bip = [] (float x, int) { return std::abs (x) < 0.01f ? String ("0") : (x > 0 ? "+" : "") + String (roundToInt (x * 100.0f)); };

    // OSASÄVELET
    v.push_back (std::make_unique<AudioParameterInt> (ParameterID { id::partials, 1 }, u8 ("Osasäveliä"), 8, kPartials, 48));
    fl (id::stretch, "Venytys", { -1.0f, 1.0f }, 0.0f, bip);
    fl (id::shift, "Siirto", { -400.0f, 400.0f }, 0.0f, [] (float x, int) { return String (roundToInt (x)) + " Hz"; });
    fl (id::bright, "Kirkkaus", { -1.0f, 1.0f }, 0.0f, bip);
    fl (id::evenOdd, "Parilliset", { -1.0f, 1.0f }, 0.0f, [] (float x, int) {
        return x < -0.97f ? u8 ("Vain parittomat") : x > 0.97f ? u8 ("Vain parilliset") : (std::abs (x) < 0.01f ? String ("0") : (x > 0 ? "+" : "") + String (roundToInt (x * 100.0f))); });
    fl (id::spread, "Hajonta", { 0.0f, 1.0f }, 0.0f, pct);
    // MUOTO
    fl (id::vowel, "Vokaali", { 0.0f, 4.0f }, 0.0f, [] (float x, int) { return vowelName (x); });
    fl (id::formant, "Formantti", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::combDensity, "Kampa-tiheys", skewed (0.5f, 8.0f, 2.0f), 2.0f, [] (float x, int) { return String (x, 2) + " /okt"; });
    fl (id::combDepth, "Kampa", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::combRate, "Kampa-liike", { -4.0f, 4.0f }, 0.2f, [] (float x, int) { return String (x, 2) + " Hz"; });
    fl (id::shimmer, "Kimallus", { 0.0f, 1.0f }, 0.0f, pct);
    // AIKA
    fl (id::attack, "Attack", skewed (0.001f, 10.0f, 0.15f), 0.01f, secs);
    fl (id::decay, "Decay", skewed (0.005f, 10.0f, 0.6f), 0.5f, secs);
    fl (id::sustain, "Sustain", { 0.0f, 1.0f }, 0.7f, pct);
    fl (id::release, "Release", skewed (0.005f, 10.0f, 0.6f), 0.4f, secs);
    fl (id::fade, "Häivytys", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::specEnv, "Spektriverho", { 0.0f, 1.0f }, 0.3f, pct);
    // ULOS
    fl (id::tune, "Viritys", { -24.0f, 24.0f }, 0.0f, [] (float x, int) { return String (x, 2) + " st"; });
    fl (id::width, "Leveys", { 0.0f, 1.0f }, 0.5f, pct);
    fl (id::spring, "Jousi", { 0.0f, 1.0f }, 0.15f, pct);
    v.push_back (std::make_unique<AudioParameterBool> (ParameterID { id::mono, 1 }, "Mono", false));
    fl (id::glide, "Liuku", skewed (0.0f, 1.0f, 0.15f), 0.0f, secs);
    fl (id::volume, "Voimakkuus", { -30.0f, 6.0f }, 0.0f, [] (float x, int) { return String (x, 1) + " dB"; });
    return { v.begin(), v.end() };
}

struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

inline const std::vector<Preset>& factoryPresets()
{
    using namespace id;
    static const std::vector<Preset> p {
        { "Init", {} },
        { "Matto", { { attack, 0.6f }, { release, 1.5f }, { bright, -0.3f }, { spread, 0.4f }, { width, 0.8f }, { spring, 0.3f } } },
        { "Vokaali", { { formant, 0.9f }, { vowel, 0.0f }, { attack, 0.08f }, { mono, 1 }, { glide, 0.06f }, { spread, 0.2f }, { spring, 0.25f } } },
        { "Kampa", { { combDepth, 0.9f }, { combDensity, 1.5f }, { combRate, 0.15f }, { attack, 0.3f }, { release, 1.0f }, { bright, 0.3f },
                     { width, 0.7f } } },
        { "Venytetty kello", { { stretch, 0.45f }, { attack, 0.002f }, { decay, 1.5f }, { sustain, 0.0f }, { release, 1.5f }, { fade, 0.6f },
                               { specEnv, 0.6f }, { partials, 32 }, { spring, 0.3f } } },
        { "Urut", { { evenOdd, -1.0f }, { bright, 0.2f }, { attack, 0.005f }, { release, 0.08f }, { specEnv, 0.0f }, { sustain, 1.0f },
                    { volume, -3.0f } } },
        { "Kimallus", { { shimmer, 0.8f }, { formant, 0.6f }, { vowel, 3.0f }, { attack, 0.8f }, { release, 2.0f }, { spread, 0.6f },
                        { width, 1.0f }, { spring, 0.4f } } },
        { "Siirtobasso", { { mono, 1 }, { shift, 37.0f }, { bright, 0.4f }, { attack, 0.003f }, { decay, 0.25f }, { sustain, 0.4f },
                           { release, 0.1f }, { specEnv, 0.8f }, { spring, 0.0f }, { tune, -12.0f } } },
        { "Goa-kampa", { { combDepth, 1.0f }, { combDensity, 3.0f }, { combRate, 2.0f }, { bright, 0.5f }, { attack, 0.005f }, { decay, 0.3f },
                         { sustain, 0.5f }, { release, 0.2f }, { mono, 1 }, { glide, 0.04f }, { evenOdd, -0.4f } } },
        { "Lasiharmoni", { { evenOdd, 0.8f }, { stretch, 0.12f }, { shimmer, 0.5f }, { bright, 0.3f }, { attack, 0.4f }, { release, 2.5f },
                           { width, 1.0f }, { spring, 0.45f }, { tune, 12.0f } } },
        { "Kuorodrooni", { { formant, 1.0f }, { vowel, 1.5f }, { combDepth, 0.4f }, { combRate, -0.05f }, { shimmer, 0.4f }, { spread, 0.8f },
                           { attack, 2.0f }, { release, 3.0f }, { width, 1.0f }, { spring, 0.5f }, { tune, -12.0f } } },
    };
    return p;
}
} // namespace sp

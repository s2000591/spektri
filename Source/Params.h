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
    inline constexpr auto sieveDepth = "sieveDepth", sieveStep = "sieveStep", sieveRate = "sieveRate";
    inline constexpr auto cutoff = "cutoff", reso = "reso", filtEnv = "filtEnv", filtAttack = "filtAttack";
    inline constexpr auto bounce = "bounce", bounceTime = "bounceTime", bounceElastic = "bounceElastic";
    inline constexpr auto bounceShape = "bounceShape", bounceRepeats = "bounceRepeats", bounceAccel = "bounceAccel",
                          bouncePing = "bouncePing", bounceJitter = "bounceJitter";
    inline constexpr auto postType = "postType", postCutoff = "postCutoff", postReso = "postReso", postDrive = "postDrive",
                          postMorph = "postMorph", postLfoRate = "postLfoRate", postLfoDepth = "postLfoDepth", postEnv = "postEnv",
                          postEnvTime = "postEnvTime", postKey = "postKey";
}

inline const juce::StringArray& postTypeNames()
{
    static const juce::StringArray n = []
    {
        juce::StringArray a { "Pois", "Moog", "SEM", "MS-20", "IR3109", "Polivoks", "Wasp", "Steiner-Parker", "VCS3", "Serge VCFQ" };
        for (int i = 0; i < kh::ZPlane::numCubes(); ++i)
            a.add ("Z: " + juce::String::fromUTF8 (kh::ZPlane::cube (i).name).replace ("Partatera", u8 ("Partaterä")));
        return a;
    }();
    return n;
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
    // v0.2 (uudet aina loppuun)
    fl (id::sieveDepth, "Seula", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::sieveStep, "Seula-askel", { 2.0f, 12.0f }, 4.0f, [] (float x, int) { return String (x, 1); });
    fl (id::sieveRate, "Seula-liike", { -8.0f, 8.0f }, 1.0f, [] (float x, int) { return String (x, 2) + " Hz"; });
    fl (id::cutoff, "Cutoff", skewed (40.0f, 20000.0f, 1500.0f), 20000.0f, [] (float x, int) { return x >= 1000 ? String (x / 1000.0f, 1) + " kHz" : String (roundToInt (x)) + " Hz"; });
    fl (id::reso, "Reso", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::filtEnv, "Suodinverho", { -1.0f, 1.0f }, 0.0f, [] (float x, int) { return std::abs (x) < 0.01f ? String ("0") : (x > 0 ? "+" : "") + String (x * 8.0f, 1) + " okt"; });
    fl (id::filtAttack, "Avautuminen", skewed (0.01f, 20.0f, 1.0f), 1.0f, secs);
    fl (id::bounce, "Pomppu", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::bounceTime, "Pomppuväli", skewed (0.05f, 1.5f, 0.35f), 0.4f, secs);
    fl (id::bounceElastic, "Kimmoisuus", { 0.3f, 0.95f }, 0.7f, pct);
    // v0.3: jälkisuodin
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id::postType, 1 }, u8 ("Jälkisuodin"), postTypeNames(), 0));
    fl (id::postCutoff, "J-cutoff", skewed (40.0f, 20000.0f, 1500.0f), 2000.0f, [] (float x, int) { return x >= 1000 ? String (x / 1000.0f, 1) + " kHz" : String (roundToInt (x)) + " Hz"; });
    fl (id::postReso, "J-reso", { 0.0f, 1.0f }, 0.3f, pct);
    fl (id::postDrive, "J-drive", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::postMorph, "J-morph", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::postLfoRate, "J-LFO", skewed (0.02f, 12.0f, 0.5f), 0.3f, [] (float x, int) { return String (x, x < 1 ? 2 : 1) + " Hz"; });
    fl (id::postLfoDepth, "J-LFO-määrä", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::postEnv, "J-verho", { -1.0f, 1.0f }, 0.0f, bip);
    fl (id::postEnvTime, "J-verhoaika", skewed (0.02f, 10.0f, 0.8f), 0.8f, secs);
    fl (id::postKey, "J-seuranta", { 0.0f, 1.0f }, 0.0f, pct);
    // v0.4: pomppu Kaikuverholla (uudet aina loppuun)
    fl (id::bounceShape, "Pomppumuoto", { 0.0f, 7.0f, 1.0f }, 2.0f, [] (float x, int) { return u8 (kfx::Kaikuverho::shapeName ((int) std::lround (x))); });
    fl (id::bounceRepeats, "Pomppuja", { 1.0f, 36.0f, 1.0f }, 36.0f, [] (float x, int) { return String (roundToInt (x)); });
    fl (id::bounceAccel, "Kiihdytys", { -1.0f, 1.0f }, 0.0f, bip);
    fl (id::bouncePing, "Ping", { 0.1f, 3.0f }, 1.8f, [] (float x, int) { return String (x, 1) + u8 (" × väli"); });
    fl (id::bounceJitter, "Pomppuhajonta", { 0.0f, 1.0f }, 0.0f, pct);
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
        // v0.2: suodin, seula, pomppu
        { "Formanttipadi", { { formant, 0.8f }, { vowel, 1.0f }, { cutoff, 6000.0f }, { reso, 0.5f }, { filtEnv, 0.7f }, { filtAttack, 6.0f },
                             { attack, 1.0f }, { release, 2.0f }, { spread, 0.5f }, { shimmer, 0.3f }, { width, 0.9f }, { spring, 0.35f },
                             { bright, 0.3f }, { volume, 2.0f } } },
        { "Seula-arpeggio", { { sieveDepth, 1.0f }, { sieveStep, 6.0f }, { sieveRate, 2.0f }, { bright, 0.6f }, { attack, 0.05f },
                              { release, 1.0f }, { width, 0.8f }, { spring, 0.3f }, { volume, -3.0f } } },
        { "Pomppiva pallo", { { bounce, 1.0f }, { bounceTime, 0.35f }, { bounceElastic, 0.72f }, { cutoff, 900.0f }, { reso, 0.6f },
                              { combDepth, 0.6f }, { combDensity, 2.0f }, { combRate, 0.0f }, { attack, 0.002f }, { decay, 1.5f },
                              { sustain, 0.5f }, { release, 0.8f }, { bright, 0.4f }, { spring, 0.3f } } },
        { "Avautuva kampa", { { combDepth, 0.8f }, { combDensity, 2.5f }, { combRate, 0.12f }, { sieveDepth, 0.4f }, { sieveStep, 8.0f },
                              { sieveRate, -0.3f }, { cutoff, 8000.0f }, { filtEnv, 0.8f }, { filtAttack, 10.0f }, { reso, 0.3f },
                              { attack, 2.0f }, { release, 3.0f }, { spread, 0.6f }, { width, 1.0f }, { spring, 0.4f } } },
        { "Goa-seula", { { mono, 1 }, { glide, 0.04f }, { sieveDepth, 0.9f }, { sieveStep, 4.0f }, { sieveRate, 4.0f }, { cutoff, 2500.0f },
                         { reso, 0.6f }, { bright, 0.5f }, { attack, 0.003f }, { decay, 0.4f }, { sustain, 0.6f }, { release, 0.15f },
                         { bounce, 0.5f }, { bounceTime, 0.2f } } },
        // v0.3: jälkisuodin
        { "Metallikellomatto", { { postType, 16.0f }, { postCutoff, 800.0f }, { postReso, 0.7f }, { postLfoRate, 0.12f }, { postLfoDepth, 1.0f },
                                 { postMorph, 0.5f }, { attack, 1.2f }, { release, 2.5f }, { spread, 0.5f }, { width, 1.0f }, { spring, 0.35f } } },
        { "Harmoninen kampa", { { postType, 18.0f }, { postCutoff, 261.6f }, { postKey, 1.0f }, { postReso, 0.8f }, { postLfoRate, 0.25f },
                                { postLfoDepth, 1.0f }, { postMorph, 0.5f }, { bright, 0.4f }, { attack, 0.3f }, { release, 1.5f }, { spring, 0.25f }, { volume, -9.0f } } },
        { "Moog-padi", { { postType, 1.0f }, { postCutoff, 400.0f }, { postReso, 0.55f }, { postEnv, 0.5f }, { postEnvTime, 3.0f },
                         { attack, 1.0f }, { release, 2.0f }, { spread, 0.5f }, { bright, 0.3f }, { width, 0.9f }, { spring, 0.3f } } },
        { "Vesipisarat", { { postType, 15.0f }, { postCutoff, 1200.0f }, { postReso, 0.8f }, { postEnv, 1.0f }, { postEnvTime, 0.25f },
                           { attack, 0.002f }, { decay, 0.4f }, { sustain, 0.0f }, { release, 0.4f }, { stretch, 0.2f }, { spring, 0.4f }, { volume, 5.0f } } },
        { "Radiokuoro", { { postType, 20.0f }, { postCutoff, 1000.0f }, { postReso, 0.6f }, { postDrive, 0.3f }, { postLfoRate, 0.7f },
                          { postLfoDepth, 1.0f }, { postMorph, 0.5f }, { formant, 0.6f }, { vowel, 2.0f }, { attack, 0.8f }, { release, 2.0f }, { spring, 0.3f } } },
        { "Polivoks-drooni", { { postType, 5.0f }, { postCutoff, 300.0f }, { postReso, 0.9f }, { postDrive, 0.5f }, { postLfoRate, 0.08f },
                               { postLfoDepth, 0.6f }, { attack, 2.0f }, { release, 3.0f }, { tune, -12.0f }, { spread, 0.4f }, { volume, -4.0f } } },
        // v0.4: pomppu Kaikuverholla
        { "Kaikuvat iskut", { { bounce, 1.0f }, { bounceTime, 0.217f }, { bounceElastic, 0.75f }, { bounceAccel, -0.415f }, { bounceRepeats, 7.0f },
                              { bouncePing, 0.6f }, { cutoff, 700.0f }, { reso, 0.65f }, { combDepth, 0.4f }, { combDensity, 2.0f }, { combRate, 0.0f },
                              { attack, 0.003f }, { decay, 0.8f }, { sustain, 0.4f }, { release, 0.5f }, { bright, 0.5f }, { spring, 0.25f } } },
        { "Porraskello", { { bounce, 0.8f }, { bounceTime, 0.15f }, { bounceElastic, 0.9f }, { bounceAccel, -0.15f }, { bounceRepeats, 16.0f },
                           { bouncePing, 1.0f }, { bounceShape, 7.0f }, { bounceJitter, 0.3f }, { stretch, 0.25f }, { cutoff, 2500.0f },
                           { reso, 0.4f }, { sieveDepth, 0.5f }, { sieveStep, 5.0f }, { sieveRate, 0.0f }, { attack, 0.005f }, { decay, 2.5f },
                           { sustain, 0.2f }, { release, 1.5f }, { spring, 0.35f }, { width, 0.8f } } },
    };
    return p;
}
} // namespace sp

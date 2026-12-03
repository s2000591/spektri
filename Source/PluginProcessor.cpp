#include "PluginProcessor.h"
#include "PluginEditor.h"

SpektriProcessor::SpektriProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", sp::createLayout())
{
}

bool SpektriProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SpektriProcessor::prepareToPlay (double sampleRate, int)
{
    engine.setParams (readParams());
    engine.prepare (sampleRate);
    safety.prepare (sampleRate);
    prepared = true;
}

sp::Params SpektriProcessor::readParams() const
{
    using namespace sp;
    Params e;
    e.partials = (int) std::lround (p (id::partials));
    e.stretch = p (id::stretch);
    e.shift = p (id::shift);
    e.bright = p (id::bright);
    e.evenOdd = p (id::evenOdd);
    e.spread = p (id::spread);
    e.vowel = p (id::vowel);
    e.formant = p (id::formant);
    e.combDensity = p (id::combDensity);
    e.combDepth = p (id::combDepth);
    e.combRate = p (id::combRate);
    e.shimmer = p (id::shimmer);
    e.attack = p (id::attack);
    e.decay = p (id::decay);
    e.sustain = p (id::sustain);
    e.release = p (id::release);
    e.fade = p (id::fade);
    e.specEnv = p (id::specEnv);
    e.tune = p (id::tune);
    e.width = p (id::width);
    e.spring = p (id::spring);
    e.mono = p (id::mono) > 0.5f;
    e.glide = p (id::glide);
    e.volumeDb = p (id::volume);
    e.sieveDepth = p (id::sieveDepth);
    e.sieveStep = p (id::sieveStep);
    e.sieveRate = p (id::sieveRate);
    e.cutoff = p (id::cutoff);
    e.reso = p (id::reso);
    e.filtEnv = p (id::filtEnv);
    e.filtAttack = p (id::filtAttack);
    e.bounce = p (id::bounce);
    e.bounceTime = p (id::bounceTime);
    e.bounceElastic = p (id::bounceElastic);
    e.bounceShape = (int) std::lround (p (id::bounceShape)); e.bounceRepeats = p (id::bounceRepeats);
    e.bounceAccel = p (id::bounceAccel); e.bouncePing = p (id::bouncePing); e.bounceJitter = p (id::bounceJitter);
    e.postType = (int) std::lround (p (id::postType));
    e.postCutoff = p (id::postCutoff); e.postReso = p (id::postReso); e.postDrive = p (id::postDrive); e.postMorph = p (id::postMorph);
    e.postLfoRate = p (id::postLfoRate); e.postLfoDepth = p (id::postLfoDepth); e.postEnv = p (id::postEnv);
    e.postEnvTime = p (id::postEnvTime); e.postKey = p (id::postKey);
    return e;
}

void SpektriProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    if (! prepared || buffer.getNumChannels() < 2)
        return;

    engine.setParams (readParams());

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    const int total = buffer.getNumSamples();
    int cursor = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, total, meta.samplePosition);
        if (at > cursor)
        {
            engine.render (L + cursor, R + cursor, at - cursor);
            cursor = at;
        }
        const auto m = meta.getMessage();
        if (m.isNoteOn())
            engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())
            engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            engine.allNotesOff (m.isAllSoundOff());
    }
    if (cursor < total)
        engine.render (L + cursor, R + cursor, total - cursor);

    safety.process (L, R, total);
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, total);
}

int SpektriProcessor::getNumPrograms() { return (int) sp::factoryPresets().size(); }

const juce::String SpektriProcessor::getProgramName (int index)
{
    const auto& p = sp::factoryPresets();
    return juce::isPositiveAndBelow (index, (int) p.size()) ? sp::u8 (p[(size_t) index].name) : juce::String();
}

void SpektriProcessor::setCurrentProgram (int index)
{
    const auto& presets = sp::factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;
    currentProgram = index;
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            rp->setValueNotifyingHost (rp->getDefaultValue());
    for (const auto& [pid, value] : presets[(size_t) index].values)
        if (auto* rp = apvts.getParameter (pid))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
}

juce::AudioProcessorEditor* SpektriProcessor::createEditor() { return new SpektriEditor (*this); }

void SpektriProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void SpektriProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

#ifndef SP_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SpektriProcessor(); }
#endif

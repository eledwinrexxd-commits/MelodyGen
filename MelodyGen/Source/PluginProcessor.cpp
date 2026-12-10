#include "PluginProcessor.h"
#include "PluginEditor.h"

MelodyGenAudioProcessor::MelodyGenAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    for (int i = 0; i < 8; ++i)
        synth.addVoice (new MelodyVoice());
    synth.addSound (new MelodySound());
}

juce::AudioProcessorValueTreeState::ParameterLayout MelodyGenAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    StringArray emoNames, genreNames;
    for (auto& e : mg::emotions()) emoNames.add (e.name);
    for (auto& g : mg::genres())   genreNames.add (g.name);

    StringArray keys { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

    StringArray scaleChoices;
    scaleChoices.add ("Automatica (segun emocion)");
    scaleChoices.addArray (mg::scaleNames());

    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "emotion", 1 }, "Emocion", emoNames, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "genre", 1 }, "Genero", genreNames, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Tonalidad", keys, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Escala", scaleChoices, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "bars", 1 }, "Compases", StringArray { "4", "8", "16" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "sound", 1 }, "Sonido", StringArray { "Suave", "Lead", "Pluck" }, 1));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "octave", 1 }, "Octava", -2, 2, 0));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "density", 1 }, "Densidad", 20, 100, 85));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "seed", 1 }, "Variacion", 1, 999, 1));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "volume", 1 }, "Volumen", 0.0f, 1.0f, 0.7f));
    return l;
}

mg::GenSettings MelodyGenAudioProcessor::readSettings() const
{
    auto get = [this] (const char* id)
    {
        return (int) std::lround (apvts.getRawParameterValue (id)->load());
    };

    mg::GenSettings s;
    s.emotion = juce::jlimit (0, (int) mg::emotions().size() - 1, get ("emotion"));
    s.genre = juce::jlimit (0, (int) mg::genres().size() - 1, get ("genre"));
    s.root = juce::jlimit (0, 11, get ("key"));
    s.scaleChoice = juce::jlimit (0, (int) mg::scales().size(), get ("scale"));
    const int barsIdx = get ("bars");
    s.bars = barsIdx == 0 ? 4 : (barsIdx == 1 ? 8 : 16);
    s.octave = get ("octave");
    s.density = get ("density");
    s.seed = get ("seed");
    return s;
}

void MelodyGenAudioProcessor::prepareToPlay (double sampleRate, int)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);
    active.clear();
    lastEndBeat = -1.0;
    lastGain = apvts.getRawParameterValue ("volume")->load();
}

bool MelodyGenAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void MelodyGenAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    midi.clear();   // la melodia la genera el plugin; se ignora el MIDI de entrada
    const int n = buffer.getNumSamples();

    // Regenerar la melodia solo cuando cambian los ajustes
    const auto s = readSettings();
    if (! haveMelody || ! s.same (current))
    {
        melody = mg::generateMelody (s);
        current = s;
        haveMelody = true;
    }

    const int soundType = (int) std::lround (apvts.getRawParameterValue ("sound")->load());
    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* v = dynamic_cast<MelodyVoice*> (synth.getVoice (i)))
            v->soundType = soundType;

    // Info del host (tempo y posicion)
    juce::MidiBuffer gen;
    bool playing = false, haveTime = false;
    double bpm = 120.0, ppq = 0.0;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            playing = pos->getIsPlaying();
            if (auto b = pos->getBpm())
                bpm = *b;
            if (auto p = pos->getPpqPosition())
            {
                ppq = *p;
                haveTime = true;
            }
        }
    }

    if (! playing || ! haveTime)
    {
        for (auto& a : active)
            gen.addEvent (juce::MidiMessage::noteOff (1, a.note), 0);
        active.clear();
        lastEndBeat = -1.0;
    }
    else
    {
        const double beatsPerSample = (bpm / 60.0) / getSampleRate();
        const bool continuous = lastEndBeat >= 0.0 && std::abs (ppq - lastEndBeat) < 0.05;

        // Salto en la linea de tiempo (loop, cambio de posicion): soltar notas
        if (lastEndBeat >= 0.0 && ! continuous)
        {
            for (auto& a : active)
                gen.addEvent (juce::MidiMessage::noteOff (1, a.note), 0);
            active.clear();
        }

        const double start = continuous ? lastEndBeat : ppq;
        const double end = start + n * beatsPerSample;

        auto toSample = [&] (double beat)
        {
            return juce::jlimit (0, juce::jmax (0, n - 1), (int) ((beat - start) / beatsPerSample));
        };

        // Note-offs pendientes
        for (size_t i = 0; i < active.size();)
        {
            if (active[i].endBeat < end)
            {
                gen.addEvent (juce::MidiMessage::noteOff (1, active[i].note), toSample (active[i].endBeat));
                active.erase (active.begin() + (std::ptrdiff_t) i);
            }
            else
                ++i;
        }

        // Note-ons que caen dentro de este bloque (la melodia se repite en loop)
        const double loopLen = current.bars * 4.0;
        const double base = std::floor (start / loopLen) * loopLen;

        for (const auto& note : melody)
        {
            for (int k = 0; k < 2; ++k)
            {
                const double t = base + k * loopLen + note.start;
                if (t >= start - 1e-9 && t < end)
                {
                    gen.addEvent (juce::MidiMessage::noteOn (1, note.note, note.vel), toSample (t));
                    active.push_back ({ note.note, t + note.length });
                }
            }
        }
        lastEndBeat = end;
    }

    synth.renderNextBlock (buffer, gen, 0, n);

    const float g = apvts.getRawParameterValue ("volume")->load();
    buffer.applyGainRamp (0, n, lastGain, g);
    lastGain = g;

    midi.swapWith (gen);   // tambien sale como MIDI (util en Patcher)
}

juce::AudioProcessorEditor* MelodyGenAudioProcessor::createEditor()
{
    return new MelodyGenAudioProcessorEditor (*this);
}

void MelodyGenAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MelodyGenAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MelodyGenAudioProcessor();
}

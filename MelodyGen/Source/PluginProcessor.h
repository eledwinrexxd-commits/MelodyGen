#pragma once
#include <JuceHeader.h>
#include "MelodyGenerator.h"

// ---------- Sinte interno sencillo ----------
class MelodySound : public juce::SynthesiserSound
{
public:
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

class MelodyVoice : public juce::SynthesiserVoice
{
public:
    int soundType = 1;   // 0 Suave, 1 Lead, 2 Pluck

    bool canPlaySound (juce::SynthesiserSound* s) override
    {
        return dynamic_cast<MelodySound*> (s) != nullptr;
    }

    void startNote (int midiNoteNumber, float velocity, juce::SynthesiserSound*, int) override
    {
        freq = juce::MidiMessage::getMidiNoteInHertz (midiNoteNumber);
        level = velocity;
        ph1 = ph2 = 0.0;
        lp = 0.0f;
        type = soundType;

        env.setSampleRate (getSampleRate());
        juce::ADSR::Parameters p;
        if (type == 0)      p = juce::ADSR::Parameters (0.02f, 0.20f, 0.80f, 0.35f);
        else if (type == 1) p = juce::ADSR::Parameters (0.005f, 0.10f, 0.70f, 0.15f);
        else                p = juce::ADSR::Parameters (0.002f, 0.25f, 0.00f, 0.10f);
        env.setParameters (p);
        env.noteOn();
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
            env.noteOff();
        else
        {
            env.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override
    {
        if (! isVoiceActive())
            return;

        const double sr = getSampleRate();
        const double inc1 = freq / sr;
        const double inc2 = freq * 1.006 / sr;

        for (int i = 0; i < numSamples; ++i)
        {
            const float e = env.getNextSample();
            float osc, coef;

            if (type == 0)
            {
                osc = (float) (std::sin (juce::MathConstants<double>::twoPi * ph1)
                               + 0.3 * std::sin (juce::MathConstants<double>::twoPi * 2.0 * ph1));
                coef = 0.25f;
            }
            else
            {
                osc = 0.5f * ((float) (2.0 * ph1 - 1.0) + (float) (2.0 * ph2 - 1.0));
                coef = (type == 1) ? 0.35f : 0.05f + 0.5f * e;
            }

            ph1 += inc1; if (ph1 >= 1.0) ph1 -= 1.0;
            ph2 += inc2; if (ph2 >= 1.0) ph2 -= 1.0;

            lp += coef * (osc - lp);
            const float s = lp * e * level * 0.35f;

            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.addSample (ch, startSample + i, s);

            if (! env.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }

private:
    juce::ADSR env;
    double freq = 440.0, ph1 = 0.0, ph2 = 0.0;
    float level = 0.0f, lp = 0.0f;
    int type = 1;
};

// ---------- Procesador ----------
class MelodyGenAudioProcessor : public juce::AudioProcessor
{
public:
    MelodyGenAudioProcessor();
    ~MelodyGenAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Melody Generator"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    mg::GenSettings readSettings() const;

    struct Active
    {
        int note;
        double endBeat;
    };

    juce::Synthesiser synth;
    std::vector<mg::GenNote> melody;
    mg::GenSettings current;
    bool haveMelody = false;
    std::vector<Active> active;
    double lastEndBeat = -1.0;
    float lastGain = 0.7f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MelodyGenAudioProcessor)
};

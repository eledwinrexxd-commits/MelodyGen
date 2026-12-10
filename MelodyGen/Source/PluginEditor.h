#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class MelodyGenAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit MelodyGenAudioProcessorEditor (MelodyGenAudioProcessor&);
    ~MelodyGenAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void updateTips();

    MelodyGenAudioProcessor& proc;

    juce::ComboBox emotionBox, genreBox, keyBox, scaleBox, barsBox, soundBox;
    juce::Slider octaveSlider, densitySlider, seedSlider, volumeSlider;
    juce::TextButton newVarButton { "Nueva variacion" };
    juce::Label tipsLabel;
    juce::OwnedArray<juce::Label> labels;

    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<CA> emotionAtt, genreAtt, keyAtt, scaleAtt, barsAtt, soundAtt;
    std::unique_ptr<SA> octaveAtt, densityAtt, seedAtt, volumeAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MelodyGenAudioProcessorEditor)
};

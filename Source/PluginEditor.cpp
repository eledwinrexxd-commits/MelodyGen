#include "PluginEditor.h"

MelodyGenAudioProcessorEditor::MelodyGenAudioProcessorEditor (MelodyGenAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    auto addLabel = [this] (const juce::String& text, juce::Component& c)
    {
        auto* l = labels.add (new juce::Label ({}, text));
        l->setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (l);
        l->attachToComponent (&c, true);
    };

    auto setupCombo = [this, &addLabel] (juce::ComboBox& box, const juce::String& id,
                                         const juce::String& text, std::unique_ptr<CA>& att)
    {
        if (auto* cp = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
            box.addItemList (cp->choices, 1);
        addAndMakeVisible (box);
        att = std::make_unique<CA> (proc.apvts, id, box);
        addLabel (text, box);
    };

    auto setupSlider = [this, &addLabel] (juce::Slider& sl, const juce::String& id,
                                          const juce::String& text, std::unique_ptr<SA>& att)
    {
        sl.setSliderStyle (juce::Slider::LinearHorizontal);
        sl.setTextBoxStyle (juce::Slider::TextBoxRight, false, 50, 22);
        addAndMakeVisible (sl);
        att = std::make_unique<SA> (proc.apvts, id, sl);
        addLabel (text, sl);
    };

    setupCombo (emotionBox, "emotion", "Emocion", emotionAtt);
    setupCombo (genreBox, "genre", "Genero", genreAtt);
    setupCombo (keyBox, "key", "Tonalidad", keyAtt);
    setupCombo (scaleBox, "scale", "Escala", scaleAtt);
    setupCombo (barsBox, "bars", "Compases", barsAtt);
    setupCombo (soundBox, "sound", "Sonido", soundAtt);
    setupSlider (octaveSlider, "octave", "Octava", octaveAtt);
    setupSlider (densitySlider, "density", "Densidad %", densityAtt);
    setupSlider (seedSlider, "seed", "Variacion", seedAtt);
    setupSlider (volumeSlider, "volume", "Volumen", volumeAtt);

    addAndMakeVisible (newVarButton);
    newVarButton.onClick = [this]
    {
        if (auto* prm = proc.apvts.getParameter ("seed"))
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) (juce::Random::getSystemRandom().nextInt (999) + 1)));
    };

    tipsLabel.setJustificationType (juce::Justification::topLeft);
    tipsLabel.setColour (juce::Label::textColourId, juce::Colours::lightgreen);
    tipsLabel.setFont (juce::FontOptions (15.0f));
    addAndMakeVisible (tipsLabel);

    emotionBox.onChange = [this] { updateTips(); };
    genreBox.onChange = [this] { updateTips(); };
    updateTips();

    setSize (480, 600);
}

void MelodyGenAudioProcessorEditor::updateTips()
{
    const int e = juce::jlimit (0, (int) mg::emotions().size() - 1, emotionBox.getSelectedItemIndex());
    const int g = juce::jlimit (0, (int) mg::genres().size() - 1, genreBox.getSelectedItemIndex());
    const auto& emo = mg::emotions()[(size_t) e];
    const auto& gen = mg::genres()[(size_t) g];

    juce::String best;
    for (int idx : emo.best)
        best << (best.isEmpty() ? "" : ", ") << mg::genres()[(size_t) idx].name;

    juce::String t;
    if (mg::has (emo.best, g))
        t << "Combinacion excelente: " << emo.name << " + " << gen.name << ".\n\n";
    else
        t << "Combinacion poco comun. " << emo.name << " queda mejor con: " << best << ".\n\n";

    t << "Mejores generos para " << emo.name << ": " << best << "\n\n";
    t << "BPM recomendado para " << gen.name << ": " << gen.bpm << "\n\n";
    t << "Consejo: " << emo.tip << "\n\n";
    t << "Pon el patron en el piano roll del mismo largo que los compases elegidos.";

    tipsLabel.setText (t, juce::dontSendNotification);
}

void MelodyGenAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1e1f26));
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("Melody Generator", 0, 8, getWidth(), 30, juce::Justification::centred);
}

void MelodyGenAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (15);
    area.removeFromTop (35);

    auto row = [&area] (juce::Component& c)
    {
        auto r = area.removeFromTop (32).withTrimmedLeft (120);
        c.setBounds (r.reduced (0, 3));
    };

    row (emotionBox);
    row (genreBox);
    row (keyBox);
    row (scaleBox);
    row (barsBox);
    row (soundBox);
    row (octaveSlider);
    row (densitySlider);
    row (seedSlider);
    row (volumeSlider);

    newVarButton.setBounds (area.removeFromTop (36).withTrimmedLeft (120).reduced (0, 4));
    tipsLabel.setBounds (area.reduced (0, 8));
}

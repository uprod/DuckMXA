#pragma once

/*  DuckMXA — feuille "Service Manual" de la famille MXA.
    Encre spot rouge grenadine. FIG. 1 = la courbe de pompage (deux temps de
    la vraie enveloppe de gain, point au gain reel) ; FIG. 2 = le VCA pilote
    par le generateur d'enveloppe cadence sur l'horloge hote ; quatre
    commandes (RATE, DEPTH, LENGTH, MIX).
    Le gabarit de la feuille (cadre, cartouche, figures, cadrans) suit
    ../PhaserMXA/DESIGN.md, l'autorite de design de la famille.
*/

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ManualStyle.h"
#include "PumpPlot.h"
#include "SchematicDiagram.h"

namespace duckmxa
{

class DuckEditor : public juce::AudioProcessorEditor,
                   private juce::Timer
{
public:
    explicit DuckEditor (DuckProcessor& proc);
    ~DuckEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    using APVTS   = juce::AudioProcessorValueTreeState;
    using SAttach = APVTS::SliderAttachment;

    struct Dial
    {
        juce::Slider slider;
        juce::Label  name;
        std::unique_ptr<SAttach> attachment;
    };

    void setupDial (Dial& d, const juce::String& labelText, const juce::String& paramID);
    void timerCallback() override;

    void drawSheetFrame (juce::Graphics& g);
    void drawHeader (juce::Graphics& g);

    DuckProcessor& duckProcessor;

    ManualLookAndFeel lookAndFeel;
    juce::Image       filmTexture;

    PumpPlot         plot;
    SchematicDiagram schematic;

    Dial rateSwitch, depthDial, lengthDial, mixDial;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DuckEditor)
};

}

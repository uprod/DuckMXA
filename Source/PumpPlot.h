#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

namespace duckmxa
{

// FIG. 1 - La courbe de pompage : deux cycles de l'enveloppe de gain, traces
// par DuckEngine::gainFor — la meme formule que le moteur. La profondeur est
// le creux de la courbe (etiquette en dB), la longueur est l'abscisse ou
// elle rejoint le zero. Le point spot est le gain reellement applique, a la
// position reelle dans le temps. Repaint pilote par le Timer (~30 Hz).
class PumpPlot : public juce::Component
{
public:
    explicit PumpPlot (DuckProcessor&);

    void paint (juce::Graphics&) override;

private:
    DuckProcessor& processor;

    std::atomic<float>* rate   = nullptr;
    std::atomic<float>* depth  = nullptr;
    std::atomic<float>* length = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PumpPlot)
};

}

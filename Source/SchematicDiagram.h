#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

namespace duckmxa
{

// FIG. 2 - Le chemin du signal dessine comme le schema d'un manuel :
// IN -> VCA (le gain qui pompe) -> rail wet vers le mix, rail dry en
// dessous ; le generateur d'enveloppe ENV, cadence par l'horloge de l'hote,
// pilote le VCA par un bus tirete dont l'epaisseur suit le gain reel.
class SchematicDiagram : public juce::Component
{
public:
    explicit SchematicDiagram (DuckProcessor&);

    void paint (juce::Graphics&) override;

private:
    DuckProcessor& processor;

    std::atomic<float>* depth  = nullptr;
    std::atomic<float>* length = nullptr;
    std::atomic<float>* mix    = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SchematicDiagram)
};

}

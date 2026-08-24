// Outil de capture hors-ecran pour la revue de design : instancie le
// processeur et l'editeur sans peripherique audio ni fenetre, envoie un
// signal continu a travers processBlock (index, porte et tallies reels),
// verifie que la porte decoupe vraiment, puis peint l'editeur en 2x en PNG.
//   usage : DuckMXASnapshot <sortie.png> [alt]
//   "alt" : valeurs non par defaut (1/32, profondeur partielle, motif edite)

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "../Source/PluginProcessor.h"

int main (int argc, char* argv[])
{
    if (argc < 2)
    {
        std::cerr << "usage: DuckMXASnapshot <sortie.png> [alt]\n";
        return 1;
    }

    juce::ScopedJuceInitialiser_GUI juceInit;

    duckmxa::DuckProcessor proc;

    auto set = [&proc] (const juce::String& id, float v01)
    {
        if (auto* p = proc.getAPVTS().getParameter (id))
            p->setValueNotifyingHost (v01);
    };

    if (argc > 2 && juce::String (argv[2]) == "alt")
    {
        set ("rate",   1.0f);    // index 2 -> 1/8
        set ("depth",  0.95f);
        set ("length", 0.25f);
        set ("mix",    0.85f);
    }

    proc.prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;

    // Signal continu : la sortie doit pomper (le gain descend ET remonte).
    float phase = 0.0f, minBlockPeak = 1.0e9f, maxBlockPeak = 0.0f;
    for (int i = 0; i < 120; ++i)
    {
        for (int n = 0; n < buffer.getNumSamples(); ++n)
        {
            const float x = 0.5f * std::sin (phase);
            phase += 2.0f * juce::MathConstants<float>::pi * 220.0f / 48000.0f;
            buffer.setSample (0, n, x);
            buffer.setSample (1, n, x);
        }
        proc.processBlock (buffer, midi);
        if (i >= 20)   // apres stabilisation
        {
            const float p = buffer.getMagnitude (0, buffer.getNumSamples());
            minBlockPeak = juce::jmin (minBlockPeak, p);
            maxBlockPeak = juce::jmax (maxBlockPeak, p);
        }
    }
    std::cout << "peak ouvert: " << maxBlockPeak << "  peak ferme: " << minBlockPeak << "\n";
    if (maxBlockPeak < 0.1f || minBlockPeak > maxBlockPeak * 0.8f)
    {
        std::cerr << "ERREUR: le gain ne pompe pas\n";
        return 4;
    }

    std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
    if (editor == nullptr)
        return 2;

    const int w = editor->getWidth();
    const int h = editor->getHeight();

    juce::Image img (juce::Image::ARGB, w * 2, h * 2, true);
    {
        juce::Graphics g (img);
        g.addTransform (juce::AffineTransform::scale (2.0f));
        editor->paintEntireComponent (g, true);
    }

    juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]);
    out.deleteFile();
    juce::FileOutputStream os (out);
    if (! os.openedOk())
        return 3;

    juce::PNGImageFormat().writeImageToStream (img, os);
    std::cout << "ecrit: " << out.getFullPathName() << " (" << w * 2 << "x" << h * 2 << ")\n";
    return 0;
}

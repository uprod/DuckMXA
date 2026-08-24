#include "DuckEngine.h"

namespace duckmxa
{

void DuckEngine::prepare (double sampleRate)
{
    fs = sampleRate;
    reset();
}

void DuckEngine::reset()
{
    freeQ = 0.0;
    gate  = 1.0f;
    uiPhase01.store (0.0f);
    uiGain.store (1.0f);
}

void DuckEngine::process (juce::AudioBuffer<float>& buffer)
{
    const int numCh = buffer.getNumChannels();
    const int numSm = buffer.getNumSamples();
    if (numSm <= 0 || numCh <= 0)
        return;

    const double qPerSample = bpm / 60.0 / fs;

    // Lissage un pole (~3 ms) : le plongeon est raide mais jamais un clic.
    const float coeff = 1.0f - std::exp (-1.0f / ((float) fs * 0.003f));

    // En lecture : position exacte de l'hote ; a l'arret : roue libre.
    double q = playing ? hostPpq : freeQ;

    for (int n = 0; n < numSm; ++n)
    {
        const double stepPos = q / (double) stepQ;
        const float  pos01   = (float) (stepPos - std::floor (stepPos));

        const float target = gainFor (pos01, depth, length);
        gate += (target - gate) * coeff;

        for (int ch = 0; ch < numCh; ++ch)
            buffer.getWritePointer (ch)[n] *= gate;

        q += qPerSample;
    }
    freeQ = q;

    const double patPos = q / (double) stepQ;
    uiPhase01.store ((float) (patPos - std::floor (patPos)));
    uiGain.store (gate);
    uiBpm.store ((float) bpm);
}

}

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <atomic>

namespace duckmxa
{

// Moteur de "pompage" (sidechain ducker sans sidechain) : a chaque temps de
// la grille (1/2, 1/4 ou 1/8), le gain tombe a 1-DEPTH puis remonte sur
// LENGTH pour cent de l'intervalle, en courbe douce — la respiration
// house/electro, d'ordinaire obtenue en compressant avec le kick en entree
// laterale. Ici l'horloge de l'hote suffit : en lecture, la position
// musicale exacte (ppq) cale chaque plongeon sur le temps ; a l'arret,
// roue libre au dernier tempo connu.
class DuckEngine
{
public:
    void prepare (double sampleRate);
    void reset();

    // Parametres (mis a jour a chaque bloc par le processeur).
    void setStepQuarters (float q)   noexcept { stepQ = q; }
    void setDepth        (float d01) noexcept { depth = d01; }
    void setLength       (float l01) noexcept { length = l01; }

    void setTransport (double bpmIn, double ppqAtBlockStart, bool isPlaying) noexcept
    {
        bpm = bpmIn > 1.0 ? bpmIn : 120.0;
        hostPpq = ppqAtBlockStart;
        playing = isPlaying;
    }

    // Applique le pompage sur place (meme gain sur tous les canaux).
    void process (juce::AudioBuffer<float>& buffer);

    // La courbe de pompage : gain cible pour une position dans l'intervalle
    // (0 = le temps vient de tomber). UNE seule source de verite, partagee
    // avec FIG. 1 — la courbe dessinee est celle qui joue.
    static float gainFor (float pos01, float depth01, float length01) noexcept
    {
        const float r   = juce::jlimit (0.0f, 1.0f,
                                        pos01 / juce::jmax (0.05f, length01));
        const float rec = 1.0f - std::pow (1.0f - r, 1.7f);   // remontee douce
        return 1.0f - juce::jlimit (0.0f, 1.0f, depth01) * (1.0f - rec);
    }

    // Verites d'affichage pour l'editeur (FIG. 1, ~30 Hz).
    float getUiPhase01() const noexcept { return uiPhase01.load(); }
    float getUiGain() const noexcept    { return uiGain.load(); }
    float getUiBpm() const noexcept     { return uiBpm.load(); }

private:
    double fs = 48000.0;
    double bpm = 120.0;
    double hostPpq = 0.0;
    bool   playing = false;
    double freeQ = 0.0;

    float gate = 1.0f;   // gain lisse (anti-clic, un pole ~3 ms)

    float stepQ  = 1.0f;    // 1/4 par defaut
    float depth  = 0.8f;
    float length = 0.6f;

    std::atomic<float> uiPhase01 { 0.0f };
    std::atomic<float> uiGain    { 1.0f };
    std::atomic<float> uiBpm     { 120.0f };
};

}

#include "SchematicDiagram.h"
#include "ManualStyle.h"

namespace duckmxa
{

namespace
{
    // Epaisseur de trait proportionnelle a une quantite 0..1 : la geometrie
    // porte la valeur, jamais la couleur seule.
    float weightFor (float amount01)
    {
        return 0.7f + 2.4f * juce::jlimit (0.0f, 1.0f, amount01);
    }

    void drawArrowHead (juce::Graphics& g, juce::Point<float> tip, juce::Point<float> dir, float size)
    {
        dir = dir / (dir.getDistanceFromOrigin() + 1.0e-6f);
        const juce::Point<float> n (-dir.y, dir.x);
        juce::Path p;
        p.addTriangle (tip, tip - dir * size + n * (size * 0.55f),
                             tip - dir * size - n * (size * 0.55f));
        g.fillPath (p);
    }

    void drawDashedLine (juce::Graphics& g, juce::Line<float> line, float thickness)
    {
        const float dashes[] = { 3.0f, 3.0f };
        g.drawDashedLine (line, dashes, 2, thickness);
    }

    void drawSummingNode (juce::Graphics& g, juce::Point<float> c, float r)
    {
        g.setColour (palette::film);
        g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        g.setColour (palette::ink);
        g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.1f);
        g.drawLine (c.x - r * 0.5f, c.y, c.x + r * 0.5f, c.y, 1.0f);
        g.drawLine (c.x, c.y - r * 0.5f, c.x, c.y + r * 0.5f, 1.0f);
    }
}

SchematicDiagram::SchematicDiagram (DuckProcessor& proc)
    : processor (proc)
{
    auto& apvts = processor.getAPVTS();
    depth  = apvts.getRawParameterValue ("depth");
    length = apvts.getRawParameterValue ("length");
    mix    = apvts.getRawParameterValue ("mix");

    setInterceptsMouseClicks (false, false);
}

void SchematicDiagram::paint (juce::Graphics& g)
{
    const float w = (float) getWidth();
    auto caption  = getLocalBounds().toFloat().removeFromBottom (16.0f);

    const float depthV  = depth->load();
    const float lengthV = length->load();
    const float mixV    = mix->load();
    const float gateV   = juce::jlimit (0.0f, 1.0f, processor.getUiGain());
    const float phase   = juce::jlimit (0.0f, 1.0f, processor.getUiPhase01());

    // Rangs horizontaux du schema.
    const float railY = 30.0f;   // rail du signal audio
    const float seqY  = 62.0f;   // centre du bloc sequenceur
    const float dryY  = 76.0f;   // rail dry

    // Colonnes.
    const float inX     = 12.0f;
    const float branchX = 40.0f;
    const float vcaW    = 52.0f, vcaH = 30.0f;
    const float vcaX    = w * 0.34f;
    const float mixX    = w * 0.86f;
    const float outX    = w - 16.0f;

    const juce::Rectangle<float> vca (vcaX, railY - vcaH * 0.5f, vcaW, vcaH);
    const juce::Rectangle<float> seq (vca.getCentreX() - 34.0f, seqY - 12.0f, 68.0f, 24.0f);
    juce::ignoreUnused (depthV);

    const float wetW = weightFor (mixV);
    const float dryW = weightFor (1.0f - mixV);

    // --- Rail d'entree et derivation dry ------------------------------------
    g.setColour (palette::ink);
    g.drawEllipse (inX - 3.0f, railY - 3.0f, 6.0f, 6.0f, 1.1f);               // borne IN
    g.drawLine (inX + 3.0f, railY, vca.getX(), railY, 1.2f);
    drawArrowHead (g, { vca.getX(), railY }, { 1.0f, 0.0f }, 6.0f);
    g.fillEllipse (branchX - 2.2f, railY - 2.2f, 4.4f, 4.4f);                 // noeud de derivation

    g.setColour (palette::ink.withAlpha (0.9f));
    g.drawLine (branchX, railY, branchX, dryY, dryW * 0.75f + 0.4f);          // descente dry
    g.drawLine (branchX, dryY, mixX, dryY, dryW);                             // rail dry
    g.drawLine (mixX, dryY, mixX, railY + 22.0f, dryW);                       // remontee vers le mix

    g.setFont (fonts::lettering (9.0f));
    g.setColour (palette::inkMid);
    g.drawText ("IN", juce::Rectangle<float> (24.0f, 10.0f).withPosition (inX - 8.0f, railY - 17.0f),
                juce::Justification::centredLeft);
    g.drawText ("DRY", juce::Rectangle<float> (30.0f, 10.0f).withPosition (branchX + 8.0f, dryY - 13.0f),
                juce::Justification::centredLeft);

    // --- VCA : le gain qui pompe, sa courbe gravee -----------------------------
    g.setColour (palette::film);
    g.fillRect (vca);
    g.setColour (palette::ink);
    g.drawRect (vca, 1.2f);
    g.setFont (fonts::lettering (10.0f));
    g.drawText ("VCA", vca.withHeight (13.0f), juce::Justification::centred);
    {
        // Glyphe : deux plongeons de la vraie courbe de pompage.
        auto r = vca.reduced (10.0f, 4.0f).withTrimmedTop (11.0f);
        juce::Path p;
        for (int i = 0; i <= 40; ++i)
        {
            const float t   = (float) i / 40.0f;
            const float pos = t * 2.0f - std::floor (t * 2.0f);
            const float gn  = DuckEngine::gainFor (i == 40 ? 1.0f : pos, depthV, lengthV);
            const float px  = r.getX() + t * r.getWidth();
            const float py  = r.getBottom() - gn * r.getHeight();
            if (i == 0) p.startNewSubPath (px, py);
            else        p.lineTo (px, py);
        }
        g.setColour (palette::inkMid);
        g.strokePath (p, juce::PathStrokeType (1.1f));
    }

    // --- ENV : le generateur d'enveloppe qui pilote le gain --------------------
    {
        g.setColour (palette::film);
        g.fillRect (seq);
        g.setColour (palette::ink);
        g.drawRect (seq, 1.1f);
        g.setFont (fonts::lettering (9.0f));
        g.drawText ("ENV", seq.withTrimmedLeft (5.0f).withHeight (11.0f), juce::Justification::topLeft);

        // Un plongeon dans le cadre ; le point spot suit la position reelle.
        const float px0 = seq.getX() + 8.0f, px1 = seq.getRight() - 8.0f;
        const float py  = seq.getBottom() - 4.0f;
        juce::Path env;
        for (int i = 0; i <= 24; ++i)
        {
            const float t  = (float) i / 24.0f;
            const float gn = DuckEngine::gainFor (t, depthV, lengthV);
            const float ex = px0 + (px1 - px0) * t;
            const float ey = py - gn * 8.0f;
            if (i == 0) env.startNewSubPath (ex, ey);
            else        env.lineTo (ex, ey);
        }
        g.setColour (palette::inkMid);
        g.strokePath (env, juce::PathStrokeType (1.0f));
        g.setColour (palette::spot);
        g.fillEllipse (px0 + (px1 - px0) * phase - 2.0f,
                       py - DuckEngine::gainFor (phase, depthV, lengthV) * 8.0f - 2.0f, 4.0f, 4.0f);

        // Bus de commande tirete SEQ -> VCA ; son epaisseur suit la porte reelle.
        g.setColour (palette::spot.withAlpha (0.6f));
        drawDashedLine (g, { { seq.getCentreX(), seq.getY() }, { seq.getCentreX(), vca.getBottom() } },
                        0.8f + 1.2f * gateV);

        // L'horloge de l'hote entre dans le sequenceur, en amorce pointee.
        g.setColour (palette::inkMid);
        g.drawLine (seq.getX() - 46.0f, seqY, seq.getX() - 4.0f, seqY, 0.7f);
        g.fillEllipse (seq.getX() - 4.0f - 1.6f, seqY - 1.6f, 3.2f, 3.2f);
        g.setFont (fonts::lettering (9.0f));
        g.drawText ("HOST CLOCK",
                    juce::Rectangle<float> (90.0f, 10.0f).withPosition (seq.getX() - 142.0f, seqY - 5.0f),
                    juce::Justification::centredRight);
    }

    // --- Rail wet vers le sommateur de mix ----------------------------------
    g.setColour (palette::ink.withAlpha (0.9f));
    g.drawLine (vca.getRight(), railY, mixX, railY, wetW);
    g.drawLine (mixX, railY, mixX, railY + 14.0f, wetW);
    g.setFont (fonts::lettering (9.0f));
    g.setColour (palette::inkMid);
    g.drawText ("WET", juce::Rectangle<float> (30.0f, 10.0f).withPosition (mixX - 44.0f, railY - 13.0f),
                juce::Justification::centredRight);

    drawSummingNode (g, { mixX, railY + 22.0f }, 8.0f);
    g.drawText ("MIX", juce::Rectangle<float> (30.0f, 10.0f).withPosition (mixX + 12.0f, railY + 2.0f),
                juce::Justification::centredLeft);

    // --- Sortie --------------------------------------------------------------
    g.setColour (palette::ink);
    g.drawLine (mixX + 8.0f, railY + 22.0f, outX - 3.0f, railY + 22.0f, 1.4f);
    g.fillEllipse (outX - 3.0f, railY + 22.0f - 3.0f, 6.0f, 6.0f);            // borne OUT
    g.setColour (palette::inkMid);
    g.drawText ("OUT", juce::Rectangle<float> (28.0f, 10.0f).withPosition (outX - 24.0f, railY + 5.0f),
                juce::Justification::centredRight);

    // --- Legende de figure ----------------------------------------------------
    const juce::String cap = "FIG. 2 - SIGNAL PATH, CLOCKED PUMP ENVELOPE";
    g.setFont (fonts::lettering (10.0f));
    g.setColour (palette::inkMid);
    g.drawText (cap, caption.withTrimmedTop (4.0f), juce::Justification::bottomLeft);

    const float capW = juce::GlyphArrangement::getStringWidth (fonts::lettering (10.0f), cap);
    g.setColour (palette::inkFaint);
    g.drawHorizontalLine ((int) (caption.getBottom() - 3.0f),
                          caption.getX() + capW + 10.0f, caption.getRight());
}

}

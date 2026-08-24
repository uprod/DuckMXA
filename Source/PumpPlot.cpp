#include "PumpPlot.h"
#include "ManualStyle.h"
#include "DuckEngine.h"

namespace duckmxa
{

namespace
{
    constexpr int kCycles = 2;   // deux temps traces : la periodicite se lit
}

PumpPlot::PumpPlot (DuckProcessor& proc)
    : processor (proc)
{
    auto& apvts = processor.getAPVTS();
    rate   = apvts.getRawParameterValue ("rate");
    depth  = apvts.getRawParameterValue ("depth");
    length = apvts.getRawParameterValue ("length");

    setInterceptsMouseClicks (false, false);
}

void PumpPlot::paint (juce::Graphics& g)
{
    auto full = getLocalBounds().toFloat();
    auto caption = full.removeFromBottom (16.0f);
    auto box = full;

    const float depthV  = depth->load();
    const float lengthV = length->load();
    const float phase   = juce::jlimit (0.0f, 1.0f, processor.getUiPhase01());
    const float gainV   = juce::jlimit (0.0f, 1.0f, processor.getUiGain());

    auto grid = box.withTrimmedLeft (44.0f).withTrimmedRight (14.0f)
                   .withTrimmedTop (24.0f).withTrimmedBottom (22.0f);
    auto xFor = [&grid] (float t01) { return grid.getX() + t01 * grid.getWidth(); };
    auto yFor = [&grid] (float gain) { return grid.getY() + (1.0f - gain) * grid.getHeight(); };

    // --- Grille : les frontieres de temps, et le plancher du creux ------------
    for (int c = 0; c <= kCycles; ++c)
    {
        g.setColour (palette::inkMid.withAlpha (0.65f));
        g.drawVerticalLine ((int) xFor ((float) c / (float) kCycles),
                            box.getY() + 1.0f, box.getBottom() - 1.0f);
    }
    g.setColour (palette::inkFaint);
    g.drawHorizontalLine ((int) yFor (1.0f), grid.getX(), grid.getRight());
    if (depthV > 0.01f)
        g.drawHorizontalLine ((int) yFor (1.0f - depthV), grid.getX(), grid.getRight());

    // --- La courbe : deux cycles de la vraie enveloppe -------------------------
    {
        juce::Path p;
        constexpr int kPoints = 320;
        for (int i = 0; i <= kPoints; ++i)
        {
            const float t   = (float) i / (float) kPoints;           // 0..1 sur 2 cycles
            const float pos = t * (float) kCycles - std::floor (t * (float) kCycles);
            const float gn  = DuckEngine::gainFor (i == kPoints ? 1.0f : pos, depthV, lengthV);
            const float px  = xFor (t);
            const float py  = yFor (gn);
            if (i == 0) p.startNewSubPath (px, py);
            else        p.lineTo (px, py);
        }
        g.setColour (palette::spot);
        g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved));
    }

    // --- Le point : le gain reellement applique, a la position reelle ----------
    {
        // Le point vit dans le premier cycle trace.
        const float px = xFor (phase / (float) kCycles);
        g.setColour (palette::spot.withAlpha (0.30f));
        g.drawVerticalLine ((int) px, box.getY() + 1.0f, box.getBottom() - 1.0f);
        g.setColour (palette::spot);
        g.fillEllipse (px - 3.0f, yFor (gainV) - 3.0f, 6.0f, 6.0f);
        g.setColour (palette::ink);
        g.drawEllipse (px - 4.4f, yFor (gainV) - 4.4f, 8.8f, 8.8f, 0.8f);
    }

    // --- Echelles sur cartouches film -----------------------------------------
    auto drawFigure = [&g] (const juce::String& text, juce::Point<float> anchor,
                            juce::Justification just)
    {
        const auto font = fonts::mono (9.0f);
        const float tw  = juce::GlyphArrangement::getStringWidth (font, text);
        auto area = juce::Rectangle<float> (tw + 6.0f, 11.0f).withCentre (anchor);
        if (just.testFlags (juce::Justification::left))
            area.setX (anchor.x - 3.0f);
        else if (just.testFlags (juce::Justification::right))
            area.setX (anchor.x - tw - 3.0f);

        g.setColour (palette::film);
        g.fillRect (area);
        g.setFont (font);
        g.setColour (palette::inkMid);
        g.drawText (text, area, juce::Justification::centred);
    };

    drawFigure ("0 dB", { grid.getX() - 6.0f, yFor (1.0f) }, juce::Justification::right);
    if (depthV > 0.01f)
    {
        const float db = 20.0f * std::log10 (juce::jmax (0.001f, 1.0f - depthV));
        drawFigure (depthV > 0.999f ? juce::String (juce::CharPointer_UTF8 ("-\xe2\x88\x9e"))
                                    : juce::String (db, 1),
                    { grid.getX() - 6.0f, yFor (1.0f - depthV) }, juce::Justification::right);
    }
    drawFigure ("BEAT", { xFor (0.0f) + 6.0f, box.getBottom() - 8.0f }, juce::Justification::left);
    drawFigure ("BEAT", { xFor (0.5f) + 6.0f, box.getBottom() - 8.0f }, juce::Justification::left);

    // --- Tally : cadence et gain reels -----------------------------------------
    {
        g.setColour (palette::film);
        g.fillRect (juce::Rectangle<float> (box.getRight() - 196.0f, box.getY() + 4.0f, 190.0f, 16.0f));

        static const char* rateNames[] = { "1/2", "1/4", "1/8" };
        auto tally = juce::Rectangle<float> (186.0f, 12.0f)
                         .withPosition (box.getRight() - 192.0f, box.getY() + 6.0f);
        g.setFont (fonts::mono (10.0f));
        g.setColour (palette::inkMid);
        g.drawText ("PUMP", tally.removeFromLeft (44.0f), juce::Justification::centredLeft);
        g.setColour (palette::ink);
        const float liveDb = 20.0f * std::log10 (juce::jmax (0.001f, gainV));
        g.drawText (juce::String (rateNames[juce::jlimit (0, 2, juce::roundToInt (rate->load()))])
                        + "  " + juce::String (juce::roundToInt (processor.getUiBpm())) + " BPM  "
                        + juce::String (liveDb, 1) + " dB",
                    tally, juce::Justification::centredLeft);
    }

    // --- Cadre + legende de figure ---------------------------------------------
    g.setColour (palette::ink);
    g.drawRect (box, 1.0f);

    const juce::String cap = "FIG. 1 - PUMP ENVELOPE, TWO BEATS OF THE REAL GAIN CURVE";
    g.setFont (fonts::lettering (10.0f));
    g.setColour (palette::inkMid);
    g.drawText (cap, caption.withTrimmedTop (4.0f), juce::Justification::bottomLeft);

    const float capW = juce::GlyphArrangement::getStringWidth (fonts::lettering (10.0f), cap);
    g.setColour (palette::inkFaint);
    g.drawHorizontalLine ((int) (caption.getBottom() - 3.0f),
                          caption.getX() + capW + 10.0f, caption.getRight());
}

}

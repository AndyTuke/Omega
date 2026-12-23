#include "UI/OmegaLookAndFeel.h"
#include "UI/Theme.h"

namespace omega::ui
{
OmegaLookAndFeel::OmegaLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, colour::window);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1c1c1f));
    setColour (juce::PopupMenu::textColourId, colour::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff3a3b41));
}

namespace
{
juce::Point<float> onCircle (juce::Point<float> centre, float angle, float radius)
{
    return { centre.x + std::sin (angle) * radius, centre.y - std::cos (angle) * radius };
}

// The big knobs: printed tick ring, a fluted black skirt and a brushed metal cap.
void drawCappedKnob (juce::Graphics& g, juce::Point<float> centre, float outer, float angle, float startAngle,
                     float endAngle, bool bipolar)
{
    for (int i = 0; i <= 10; ++i)
    {
        const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
        const bool major = bipolar && i == 5;
        g.setColour (colour::text);
        g.drawLine ({ onCircle (centre, a, outer * (major ? 0.80f : 0.86f)), onCircle (centre, a, outer) }, major ? 2.2f : 1.4f);
    }

    const float skirt = outer * (outer < 40.0f ? 0.78f : 0.72f); // a smaller knob gets proportionally more body
    g.setColour (juce::Colours::black);
    g.fillEllipse (centre.x - skirt, centre.y - skirt, skirt * 2.0f, skirt * 2.0f);

    // Flutes: fine radial grooves round the skirt.
    g.setColour (juce::Colour (0xff2a2a2d));
    for (int i = 0; i < 48; ++i)
    {
        const float a = (float) i / 48.0f * juce::MathConstants<float>::twoPi;
        g.drawLine ({ onCircle (centre, a, skirt * 0.80f), onCircle (centre, a, skirt * 0.98f) }, 1.0f);
    }
    g.setColour (colour::knobRim);
    g.drawEllipse (centre.x - skirt, centre.y - skirt, skirt * 2.0f, skirt * 2.0f, 1.2f);

    const float cap = skirt * 0.66f;
    g.setColour (juce::Colour (0xff000000).withAlpha (0.6f));
    g.fillEllipse (centre.x - cap - 1.5f, centre.y - cap + 1.5f, cap * 2.0f + 3.0f, cap * 2.0f + 3.0f);

    // Brushed metal: alternating light and dark wedges, softened by a centre highlight.
    for (int i = 0; i < 12; ++i)
    {
        juce::Path wedge;
        const float a0 = (float) i / 12.0f * juce::MathConstants<float>::twoPi;
        wedge.addPieSegment (centre.x - cap, centre.y - cap, cap * 2.0f, cap * 2.0f, a0,
                             a0 + juce::MathConstants<float>::twoPi / 12.0f, 0.0f);
        const bool light = (i % 3) != 1;
        g.setColour ((light ? colour::capLight : colour::capDark).withAlpha (i % 2 ? 0.92f : 1.0f));
        g.fillPath (wedge);
    }
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.35f), centre.x - cap * 0.3f, centre.y - cap * 0.4f,
                                             juce::Colours::black.withAlpha (0.35f), centre.x + cap, centre.y + cap, true));
    g.fillEllipse (centre.x - cap, centre.y - cap, cap * 2.0f, cap * 2.0f);
    g.setColour (juce::Colour (0xff1c1c1e));
    g.drawEllipse (centre.x - cap, centre.y - cap, cap * 2.0f, cap * 2.0f, 1.2f);

    // The setting: a white dot on the skirt, with a short mark outside it.
    g.setColour (colour::pointer);
    const auto dot = onCircle (centre, angle, skirt * 0.89f);
    g.fillEllipse (dot.x - 2.4f, dot.y - 2.4f, 4.8f, 4.8f);
}

// The small knobs: a plain black knob with a white pointer line.
void drawSmallKnob (juce::Graphics& g, juce::Point<float> centre, float outer, float angle, float startAngle,
                    float endAngle, bool bipolar)
{
    // Knobs big enough to read a scale carry the printed tick ring too, as the originals do.
    float r = outer * 0.92f;
    if (outer >= 17.0f)
    {
        for (int i = 0; i <= 10; ++i)
        {
            const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
            const bool major = bipolar && i == 5;
            g.setColour (colour::text);
            g.drawLine ({ onCircle (centre, a, outer * (major ? 0.80f : 0.84f)), onCircle (centre, a, outer) }, major ? 2.0f : 1.2f);
        }
        r = outer * 0.72f;
    }
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff35363a), centre.x - r * 0.5f, centre.y - r * 0.7f,
                                             juce::Colour (0xff070708), centre.x + r * 0.6f, centre.y + r * 0.8f, false));
    g.fillEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
    g.setColour (colour::knobRim);
    g.drawEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, 1.0f);
    g.setColour (colour::pointer);
    g.drawLine ({ onCircle (centre, angle, r * 0.22f), onCircle (centre, angle, r * 0.92f) }, 2.2f);
}
} // namespace

void OmegaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float position,
                                         float startAngle, float endAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    const auto centre = bounds.getCentre();
    const float outer = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float angle = startAngle + position * (endAngle - startAngle);

    if (width >= 62)
        drawCappedKnob (g, centre, outer, angle, startAngle, endAngle, slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0);
    else
        drawSmallKnob (g, centre, outer, angle, startAngle, endAngle, slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0);
}

void OmegaLookAndFeel::drawToggleSwitch (juce::Graphics& g, juce::Point<float> c, int positions, int position)
{
    const juce::Point<float> shadow (size::shadowDx, size::shadowDy);
    const auto outline = juce::Colours::black.withAlpha (strength::nutOutline);
    const auto circle = [] (juce::Point<float> at, float r) { return juce::Rectangle<float> (at.x - r, at.y - r, 2.0f * r, 2.0f * r); };

    // Shadow under the nut, then the hex nut (smaller than a jack's) and the round bushing on it.
    g.setColour (juce::Colours::black.withAlpha (strength::dropShadow));
    g.fillEllipse (circle (c + shadow, size::switchNutRadius));

    juce::Path nut;
    nut.addPolygon (c, 6, size::switchNutRadius, juce::MathConstants<float>::pi / 6.0f);
    const float n = size::switchNutRadius;
    g.setGradientFill (juce::ColourGradient (colour::jackNut, c.x - n, c.y - n, colour::jackNutDark, c.x + n, c.y + n, false));
    g.fillPath (nut);
    g.setColour (outline);
    g.strokePath (nut, juce::PathStrokeType (1.0f));

    const float b = size::switchBushingRadius;
    g.setGradientFill (juce::ColourGradient (colour::capDark, c.x - b, c.y - b, colour::jackNutDark, c.x + b, c.y + b, false));
    g.fillEllipse (circle (c, b));
    g.setColour (outline);
    g.drawEllipse (circle (c, b), 1.0f);

    // The ball on the end of the bat, lit from the top left.
    const auto drawTip = [&g, &circle] (juce::Point<float> at, float r)
    {
        const juce::Point<float> highlight (at.x - r / 3.0f, at.y - r / 3.0f);
        g.setGradientFill (juce::ColourGradient (colour::capLight, highlight.x, highlight.y, colour::capDark, at.x + r, at.y + r, true));
        g.fillEllipse (circle (at, r));
        g.setColour (colour::knobBody);
        g.drawEllipse (circle (at, r), 1.0f);
    };

    const bool middle = positions == 3 && position == 1;
    if (middle)
    {
        const float r = size::switchTipRadius * size::switchMiddleScale;
        g.setColour (juce::Colours::black.withAlpha (strength::dropShadow));
        g.fillEllipse (circle (c + shadow, r));
        drawTip (c, r);
        return;
    }

    // An end position: a tapered bat from the bushing to the tip, narrow at the base.
    const float direction = position == 0 ? -1.0f : 1.0f;
    const juce::Point<float> tip (c.x, c.y + direction * size::switchPitch);
    juce::Path bat;
    bat.startNewSubPath (c.x - size::switchBatBase, c.y);
    bat.lineTo (tip.x - size::switchBatTip, tip.y);
    bat.lineTo (tip.x + size::switchBatTip, tip.y);
    bat.lineTo (c.x + size::switchBatBase, c.y);
    bat.closeSubPath();

    g.setColour (juce::Colours::black.withAlpha (strength::dropShadow));
    g.fillPath (bat, juce::AffineTransform::translation (shadow));
    g.fillEllipse (circle (tip + shadow, size::switchTipRadius));

    g.setGradientFill (juce::ColourGradient (colour::capLight, c.x - size::switchBatTip, c.y, colour::capDark, c.x + size::switchBatTip, c.y, false));
    g.fillPath (bat);
    drawTip (tip, size::switchTipRadius);
}

void OmegaLookAndFeel::drawWoodCheek (juce::Graphics& g, juce::Rectangle<float> r, bool leftSide, float yOrigin)
{
    juce::Graphics::ScopedSaveState saved (g);
    g.reduceClipRegion (r.toNearestIntEdges());

    // A rounded end: darker at both edges, lightest a little in from the outside, where the light
    // (up and left) catches it.
    const float outer = leftSide ? r.getX() : r.getRight(), inner = leftSide ? r.getRight() : r.getX();
    juce::ColourGradient body (colour::woodDeep, outer, 0.0f, colour::woodDeep.darker (0.3f), inner, 0.0f, false);
    body.addColour (0.18, colour::woodLight.brighter (leftSide ? 0.12f : 0.0f));
    body.addColour (0.55, colour::woodLight.interpolatedWith (colour::woodDark, 0.45f));
    body.addColour (0.85, colour::woodDark);
    g.setGradientFill (body);
    g.fillRect (r);

    // Grain: long lines that wander a little, the same for a given side whatever is drawn where, and
    // placed by the height on the window (yOrigin + y), so cheeks stacked one under another join up.
    const int side = leftSide ? 0 : 1;
    const float top = r.getY(), bottom = r.getBottom(), w = r.getWidth();
    constexpr float step = 8.0f;
    // Broad soft bands first (the figure), then the fine grain over them.
    // One generator per side, read in turn: generators seeded with nearby numbers start out alike,
    // which piled every line into the same place.
    juce::Random line (0x5a17 + 7919 * side);
    for (int i = 0; i < 30; ++i)
    {
        const bool band = i < 5;
        const float across = 0.04f + 0.92f * line.nextFloat();
        const float phase = line.nextFloat() * juce::MathConstants<float>::twoPi;
        const float wave = 0.003f + 0.012f * line.nextFloat();
        const float sway = band ? 1.5f + 2.0f * line.nextFloat() : 0.4f + 1.6f * line.nextFloat();
        const bool light = ! band && i % 4 == 0;
        juce::Colour ink;
        float thickness;
        if (band)
        {
            ink = (i % 2 == 0 ? colour::woodDeep : colour::woodLight.brighter (0.2f)).withAlpha (0.18f + 0.1f * line.nextFloat());
            thickness = 2.5f + 3.0f * line.nextFloat();
        }
        else if (light)
        {
            ink = colour::woodLight.brighter (0.5f).withAlpha (0.18f + 0.12f * line.nextFloat());
            thickness = 0.5f + 0.4f * line.nextFloat();
        }
        else
        {
            ink = colour::woodDeep.darker (0.4f).withAlpha (0.35f + 0.4f * line.nextFloat());
            thickness = 0.5f + 1.4f * line.nextFloat();
        }
        g.setColour (ink);

        juce::Path path;
        const float startY = std::floor ((top + yOrigin) / step) * step - yOrigin;
        for (float y = startY; y <= bottom + step; y += step)
        {
            const float a = (y + yOrigin) * wave + phase;
            const float x = r.getX() + across * w + sway * std::sin (a) + 0.5f * std::sin (a * 2.7f + 1.3f);
            if (y == startY)
                path.startNewSubPath (x, y);
            else
                path.lineTo (x, y);
        }
        g.strokePath (path, juce::PathStrokeType (thickness, juce::PathStrokeType::curved));
    }

    // The edge against the panel in shadow, the outer edge just catching the light.
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRect (juce::Rectangle<float> (leftSide ? r.getRight() - 1.0f : r.getX(), top, 1.0f, r.getHeight()));
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.fillRect (juce::Rectangle<float> (leftSide ? r.getX() : r.getRight() - 1.0f, top, 1.0f, r.getHeight()));
}

void OmegaLookAndFeel::drawPanelBackdrop (juce::Graphics& g, int width, int height, int cheek, bool withScrews)
{
    const auto h = (float) height;
    const juce::Rectangle<float> body ((float) cheek, 0.0f, (float) (width - 2 * cheek), h);
    g.setGradientFill (juce::ColourGradient (colour::panelTop, 0.0f, 0.0f, colour::panelBottom, 0.0f, h, false));
    g.fillRect (body);
    g.setColour (juce::Colours::white.withAlpha (strength::panelEdge));
    g.drawRect (body, 1.0f);

    // Walnut cheeks.
    drawWoodCheek (g, { 0.0f, 0.0f, (float) cheek, h }, true, 0.0f);
    drawWoodCheek (g, { (float) (width - cheek), 0.0f, (float) cheek, h }, false, 0.0f);

    // Four screws on a full panel, two on the centre line of a low one.
    if (! withScrews)
        return;
    const float left = size::screwInset, right = (float) width - size::screwInset;
    if (height >= 100)
    {
        for (const float y : { size::screwEdge, h - size::screwEdge })
            for (const float x : { left, right })
                drawScrew (g, { x, y }, size::screwRadius);
    }
    else
        for (const float x : { left, right })
            drawScrew (g, { x, h * 0.5f }, size::screwRadius);
}

void OmegaLookAndFeel::drawPanelTitle (juce::Graphics& g, const juce::String& title, const juce::String& subTop,
                                       const juce::String& subBottom, juce::Point<int> at, int markX, int markY)
{
    g.setColour (colour::text);
    const auto font = panelFont (size::panelTitleFont);
    g.setFont (font);
    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText (font, title, 0.0f, 0.0f);
    const int titleWidth = juce::roundToInt (glyphs.getBoundingBox (0, -1, true).getWidth()) + 6;
    g.drawText (title, at.x, at.y, titleWidth, 28, juce::Justification::centredLeft, false);
    const float ruleX = (float) (at.x + titleWidth + 8);
    g.drawLine (ruleX, (float) at.y + 2.0f, ruleX, (float) at.y + 26.0f, 1.4f);
    // Each line as wide as its text, so none is ever cut off.
    const auto subFont = panelFont (size::panelSubtitleFont);
    g.setFont (subFont);
    const auto widthOf = [&subFont] (const juce::String& text)
    {
        juce::GlyphArrangement line;
        line.addLineOfText (subFont, text, 0.0f, 0.0f);
        return juce::roundToInt (line.getBoundingBox (0, -1, true).getWidth()) + 6;
    };
    g.drawText (subTop, (int) ruleX + 12, at.y, widthOf (subTop), 14, juce::Justification::centredLeft, false);
    g.drawText (subBottom, (int) ruleX + 12, at.y + 14, widthOf (subBottom), 14, juce::Justification::centredLeft, false);

    g.setFont (markFont());
    g.drawText ("omega", markX - 100, markY - 8, 200, 46, juce::Justification::centred, false);
}

void OmegaLookAndFeel::drawScrew (juce::Graphics& g, juce::Point<float> c, float radius)
{
    g.setColour (colour::screwHead);
    g.fillEllipse (c.x - radius, c.y - radius, 2.0f * radius, 2.0f * radius);
    g.setColour (colour::screwRim);
    g.drawEllipse (c.x - radius, c.y - radius, 2.0f * radius, 2.0f * radius, 1.2f);
    g.setColour (colour::screwSlot);
    const float slot = radius * 0.5f, thickness = 1.0f + radius * 0.12f;
    g.drawLine (c.x - slot, c.y, c.x + slot, c.y, thickness);
    g.drawLine (c.x, c.y - slot, c.x, c.y + slot, thickness);
}
} // namespace omega::ui
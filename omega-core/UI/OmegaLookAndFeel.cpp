#include "UI/OmegaLookAndFeel.h"
#include "UI/PanelArt.h"
#include "UI/Theme.h"

namespace omega::ui
{
OmegaLookAndFeel::OmegaLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, colour::window);
    setColour (juce::PopupMenu::backgroundColourId, colour::menuBack);
    setColour (juce::PopupMenu::textColourId, colour::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colour::menuHighlight);
    setColour (inkColourId, colour::text);
    setColour (paperColourId, juce::Colours::black);
    setColour (readoutColourId, colour::accent);
    setColour (pointerColourId, colour::pointer);
}

namespace
{
juce::Point<float> onCircle (juce::Point<float> centre, float angle, float radius)
{
    return { centre.x + std::sin (angle) * radius, centre.y - std::cos (angle) * radius };
}

using Scale = OmegaLookAndFeel::Scale;

// How a knob of a given size is built: a wide one is the big fluted knob with a metal cap, the rest are
// the small plain one. The printed scale round it takes what the knob leaves of the space.
struct KnobShape
{
    KnobShape (float outer, Scale wanted)
        : big (outer >= 27.5f), scale (wanted != Scale::automatic ? wanted : big ? Scale::fine : Scale::none),
          radius (outer * (scale == Scale::ring ? 0.79f : 0.76f))
    {
    }
    bool big;
    Scale scale;
    float radius;
};

using Body = OmegaLookAndFeel::Body;
// Its skirt nearly fills the space, as nothing is printed round it.
constexpr float skirtedFill = 0.93f;

Scale scaleOf (const juce::Slider& slider) { return (Scale) (int) slider.getProperties().getWithDefault (OmegaLookAndFeel::scaleProperty, (int) Scale::automatic); }

// The printed scale round a knob: eleven marks over its travel.
void drawScale (juce::Graphics& g, juce::Point<float> centre, float outer, const KnobShape& knob, float startAngle, float endAngle, bool bipolar, juce::Colour ink)
{
    g.setColour (ink);
    const float thick = knob.big ? size::scaleMark : size::scaleMark * 0.8f, thin = knob.big ? size::scaleFine : size::scaleFine * 0.8f;
    if (knob.scale == Scale::none)
    {
        if (bipolar) // only its middle is marked
            g.drawLine ({ onCircle (centre, 0.0f, outer * 0.84f), onCircle (centre, 0.0f, outer) }, thick);
        return;
    }
    constexpr int marks = 10, between = 6;
    const bool fine = knob.scale == Scale::fine, ring = knob.scale == Scale::ring;
    for (int i = 0; i <= marks * between; ++i)
    {
        const bool mark = i % between == 0;
        if (! mark && ! fine)
            continue;
        const float a = startAngle + (float) i / (float) (marks * between) * (endAngle - startAngle);
        const float inner = ring ? 0.87f : 0.81f, end = mark ? (ring ? 0.975f : 1.0f) : 0.89f;
        g.drawLine ({ onCircle (centre, a, outer * inner), onCircle (centre, a, outer * end) }, mark ? thick : thin);
    }
    if (ring)
        g.drawEllipse (juce::Rectangle<float> (outer * 1.95f, outer * 1.95f).withCentre (centre), thick);
}
} // namespace

void OmegaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float position,
                                         float startAngle, float endAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    const auto centre = bounds.getCentre();
    const float outer = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float angle = startAngle + position * (endAngle - startAngle);

    const auto body = bodyIn (slider);
    if (body == Body::facet)
        return art::facetKnob (g, centre, outer * skirtedFill, angle);
    if (body == Body::bar)
        return art::barKnob (g, centre, outer * skirtedFill, angle);
    if (body == Body::silver || body == Body::silverBar)
        return art::silverKnob (g, centre, outer * skirtedFill, angle, body == Body::silverBar);
    if (body == Body::facetRed || body == Body::barRed)
    {
        // The black ones with a small red block where they point.
        const float r = outer * skirtedFill / 40.0f;
        body == Body::facetRed ? art::facetKnob (g, centre, 40.0f * r, angle) : art::barKnob (g, centre, 40.0f * r, angle);
        const auto turned = juce::AffineTransform::rotation (angle).translated (centre);
        juce::Path block;
        block.addRoundedRectangle (-2.4f * r, -37.0f * r, 4.8f * r, 9.5f * r, 0.8f * r);
        g.setGradientFill ({ juce::Colour (0xffe0342a), centre.x - 30.0f * r, centre.y - 30.0f * r, juce::Colour (0xff9c1a14), centre.x + 30.0f * r, centre.y + 30.0f * r, false });
        return g.fillPath (block, turned);
    }
    if (body == Body::ringed || body == Body::endless)
        return drawRingedKnob (g, centre, outer * skirtedFill, body == Body::ringed ? std::optional (angle) : std::nullopt, slider.findColour (pointerColourId, true));
    if (body == Body::dial) // a line on its flat top, and its end again on the skirt below
    {
        const float r = outer * skirtedFill;
        art::dialKnob (g, centre, r);
        g.setColour (slider.findColour (pointerColourId, true));
        const auto along = [&] (float from, float to) { return juce::Line<float> (onCircle (centre, angle, r * from), onCircle (centre, angle, r * to)); };
        juce::Path line;
        line.addLineSegment (along (0.08f, 0.55f), 0.1f);
        g.strokePath (line, juce::PathStrokeType (r * 0.12f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); // round at its inner end
        g.drawLine (along (0.5f, 0.70f), r * 0.12f);
        g.drawLine (along (0.80f, 0.97f), r * 0.12f);
        return;
    }
    if (body == Body::capped || body == Body::clear || body == Body::pointer || body == Body::greyDrum || body == Body::blackDrum)
    {
        const auto colourOf = [&slider] (const juce::Identifier& id) { return juce::Colour ((juce::uint32) (juce::int64) slider.getProperties()[id]); };
        if (body == Body::pointer)
            return art::pointerKnob (g, centre, outer * skirtedFill, angle, colourOf (capProperty));
        if (body != Body::capped && body != Body::clear)
            return drawDrumKnob (g, centre, outer * skirtedFill, angle, colourOf (capLineProperty), body == Body::blackDrum);
        return drawCappedKnob (g, centre, outer * skirtedFill, angle, colourOf (capProperty), colourOf (capLineProperty), body == Body::clear);
    }
    if (body == Body::skirted)
    {
        // One white line, over the top, down the side and out across the skirt.
        const float r = outer * skirtedFill;
        art::skirtedKnob (g, centre, r);
        g.setColour (colour::pointer.withMultipliedBrightness (0.72f));
        g.drawLine ({ onCircle (centre, angle, r * 0.60f), onCircle (centre, angle, r * 0.97f) }, r * 0.10f);
        g.setColour (colour::pointer);
        g.drawLine ({ onCircle (centre, angle, r * 0.12f), onCircle (centre, angle, r * 0.68f) }, r * 0.13f);
        return;
    }

    const KnobShape knob (outer, scaleOf (slider));
    drawScale (g, centre, outer, knob, startAngle, endAngle, slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0, ink (slider));

    if (knob.big)
    {
        // The setting: a white dot on the body and one on the skirt.
        art::bigKnob (g, centre, knob.radius, angle);
        g.setColour (colour::pointer);
        const float dot = knob.radius * 0.14f;
        for (const float at : { 0.71f, 0.92f })
            g.fillEllipse (juce::Rectangle<float> (dot, dot).withCentre (onCircle (centre, angle, knob.radius * at)));
    }
    else
    {
        art::smallKnob (g, centre, knob.radius);
        g.setColour (colour::pointer);
        g.drawLine ({ onCircle (centre, angle, knob.radius * 0.45f), onCircle (centre, angle, knob.radius * 0.95f) }, knob.radius * 0.17f);
    }
}

void OmegaLookAndFeel::drawRingedKnob (juce::Graphics& g, juce::Point<float> centre, float r, std::optional<float> angle, juce::Colour lineColour)
{
    art::ringedKnob (g, centre, r);
    if (! angle)
        return;
    juce::Path line;
    line.startNewSubPath (onCircle (centre, *angle, r * 0.22f));
    line.lineTo (onCircle (centre, *angle, r * 0.80f));
    g.setColour (lineColour);
    g.strokePath (line, juce::PathStrokeType (r * 0.135f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void OmegaLookAndFeel::drawCappedKnob (juce::Graphics& g, juce::Point<float> centre, float r, float angle, juce::Colour cap, juce::Colour line, bool clear)
{
    clear ? art::clearKnob (g, centre, r, cap) : art::cappedKnob (g, centre, r, cap);
    g.setColour (line);
    g.drawLine ({ onCircle (centre, angle, r * 0.34f), onCircle (centre, angle, r * 0.76f) }, r * 0.12f);
}

void OmegaLookAndFeel::drawDrumKnob (juce::Graphics& g, juce::Point<float> centre, float r, std::optional<float> angle, juce::Colour mark, bool black)
{
    art::drumKnob (g, centre, r, black);
    if (! angle)
        return;
    // An inlay from the cap's edge inwards, its lower side in the light's shadow.
    const auto cap = art::drumKnobCap (centre, r);
    const auto inlay = [&] (float wide) { return juce::Rectangle<float> (r * wide, r * 0.27f).withCentre (cap.translated (0.0f, r * -0.70f)); };
    const juce::Graphics::ScopedSaveState saved (g);
    g.addTransform (juce::AffineTransform::rotation (*angle, cap.x, cap.y));
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (inlay (0.21f), r * 0.04f);
    g.setColour (mark);
    g.fillRoundedRectangle (inlay (0.155f), r * 0.03f);
}

void OmegaLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float position, float, float,
                                         juce::Slider::SliderStyle, juce::Slider& slider)
{
    const bool upright = slider.isVertical();
    const auto middle = juce::Rectangle<int> (x, y, width, height).toFloat().getCentre();
    if (bodyIn (slider) == Body::block)
    {
        // A black block standing on its rail: a shadow, the sides, a satin top that slopes away at both ends, and the stripe.
        const auto at = middle.withY (position);
        const auto stripe = juce::Colour ((juce::uint32) (juce::int64) slider.getProperties().getWithDefault (capProperty, (juce::int64) 0xffffffff));
        const auto cap = juce::Rectangle<float> (34.0f, size::blockFaderCapAlong).withCentre (at);
        for (int i = 5; i > 0; --i)
        {
            g.setColour (juce::Colours::black.withAlpha (0.13f));
            g.fillRoundedRectangle (cap.expanded ((float) i * 0.9f).translated (0.0f, 3.0f), 2.0f + (float) i);
        }
        g.setColour (juce::Colour (0xff050506));
        g.fillRoundedRectangle (cap.expanded (0.8f), 2.4f);
        const auto top = cap.reduced (0.6f);
        juce::ColourGradient face (juce::Colour (0xff4a4a50), 0.0f, top.getY(), juce::Colour (0xff101012), 0.0f, top.getBottom(), false);
        face.addColour (0.10, juce::Colour (0xff2b2b30));
        face.addColour (0.33, juce::Colour (0xff1b1b1f));
        face.addColour (0.36, juce::Colour (0xff34343a));
        face.addColour (0.64, juce::Colour (0xff26262b));
        face.addColour (0.67, juce::Colour (0xff17171a));
        g.setGradientFill (face);
        g.fillRoundedRectangle (top, 1.8f);
        const auto line = juce::Rectangle<float> (top.getWidth(), 5.0f).withCentre (at);
        juce::ColourGradient lit (stripe.brighter (0.35f), 0.0f, line.getY(), stripe.darker (0.35f), 0.0f, line.getBottom(), false);
        g.setGradientFill (lit);
        g.fillRect (line);
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.drawRoundedRectangle (top.reduced (0.4f), 1.6f, 0.7f);
    }
    else if (const auto body = bodyIn (slider); body == Body::slim || body == Body::chrome)
    {
        const auto at = middle.withY (position);
        const auto light = juce::Colour ((juce::uint32) (juce::int64) slider.getProperties().getWithDefault (capProperty, 0));
        const bool lit = slider.getProperties().getWithDefault (litProperty, false);
        if (lit)
            art::glow (g, at, 15.0f, light);
        art::metalFaderCap (g, at, body == Body::chrome);
        if (! light.isTransparent()) // a lit window in the cap, brightest in its middle
        {
            const auto window = juce::Rectangle<float> (6.0f, 11.0f).withCentre (at);
            const auto shown = lit ? light : light.withMultipliedBrightness (0.62f);
            juce::ColourGradient through (shown.brighter (lit ? 1.6f : 0.25f), at.x, at.y, shown, at.x, window.getBottom(), true);
            g.setGradientFill (through);
            g.fillRoundedRectangle (window, 1.6f);
        }
    }
    else
        art::faderCap (g, upright ? middle.withY (position) : middle.withX (position), upright);
}

void OmegaLookAndFeel::drawKnobShadow (juce::Graphics& g, juce::Point<float> centre, float outer, const juce::Slider& slider)
{
    const KnobShape knob (outer, scaleOf (slider));
    const auto body = bodyIn (slider);
    if (body == Body::facet || body == Body::bar || body == Body::facetRed || body == Body::barRed || body == Body::silver || body == Body::silverBar)
        art::facetKnobShadow (g, centre, outer * skirtedFill);
    else if (body == Body::ringed || body == Body::endless)
        art::ringedKnobShadow (g, centre, outer * skirtedFill);
    else if (body == Body::capped || body == Body::clear || body == Body::pointer)
        art::cappedKnobShadow (g, centre, outer * skirtedFill);
    else if (body == Body::dial)
        art::dialKnobShadow (g, centre, outer * skirtedFill);
    else if (body == Body::greyDrum || body == Body::blackDrum)
        art::drumKnobShadow (g, centre, outer * skirtedFill);
    else if (body == Body::skirted)
        art::skirtedKnobShadow (g, centre, outer * skirtedFill);
    else if (knob.big)
        art::bigKnobShadow (g, centre, knob.radius);
    else
        art::smallKnobShadow (g, centre, knob.radius);
}

namespace
{
void drawWalnutEnds (juce::Graphics& g, int width, int height, int cheek)
{
    const auto h = (float) height;
    const juce::Rectangle<float> face ((float) cheek, 0.0f, (float) (width - 2 * cheek), h);

    // The walnut ends stand above the panel: the left one shades it, the right one only darkens the join.
    const auto shade = [&g, h] (float from, float to, float amount)
    {
        juce::ColourGradient fade (juce::Colours::black.withAlpha (amount), from, 0.0f, juce::Colours::transparentBlack, to, 0.0f, false);
        fade.addColour (0.4, juce::Colours::black.withAlpha (amount * 0.45f));
        g.setGradientFill (fade);
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (std::min (from, to), 0.0f, std::max (from, to), h));
    };
    shade (face.getX(), face.getX() + size::woodShadowLeft, strength::woodShadow);
    shade (face.getRight(), face.getRight() - size::woodShadowRight, strength::woodShadow);

    art::wood (g, { 0.0f, 0.0f, (float) cheek, h }, true, 0.0f);
    art::wood (g, { (float) (width - cheek), 0.0f, (float) cheek, h }, false, 0.0f);
}
} // namespace

void OmegaLookAndFeel::drawPanelFace (juce::Graphics& g, const art::Face& face, int width, int height, int cheek)
{
    art::face (g, face, { (float) cheek, 0.0f, (float) (width - 2 * cheek), (float) height });
    drawWalnutEnds (g, width, height, cheek);
}

void OmegaLookAndFeel::drawRail (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setGradientFill (juce::ColourGradient (colour::railTop, 0.0f, r.getY(), colour::railBottom, 0.0f, r.getBottom(), false));
    g.fillRect (r);
    g.setColour (colour::railEdge);
    g.drawHorizontalLine ((int) r.getY(), r.getX(), r.getRight());
    if (r.getHeight() >= 20.0f)
        for (const float x : { r.getX() + size::railScrewInset, r.getRight() - size::railScrewInset })
            art::screw (g, { x, r.getCentreY() }, size::railScrewRadius);
}

void OmegaLookAndFeel::drawPanelBackdrop (juce::Graphics& g, int width, int height, int cheek, bool withScrews)
{
    const auto h = (float) height;
    const juce::Rectangle<float> face ((float) cheek, 0.0f, (float) (width - 2 * cheek), h);

    // Black satin painted metal, lit from the top left.
    juce::ColourGradient light (colour::panelLit, face.getX() + face.getWidth() * 0.22f, 0.0f, colour::panelShade, face.getRight(), h, true);
    light.addColour (0.5, colour::panelFace);
    g.setGradientFill (light);
    g.fillRect (face);
    art::paintTexture (g, face);

    // The case's lip along the top and bottom, a groove between it and the panel. The top one catches the light.
    const auto strip = [&g, &face] (float y, float thickness, juce::Colour c)
    {
        g.setColour (c);
        g.fillRect (face.withY (y).withHeight (thickness));
    };
    const float lip = size::caseLip;
    strip (0.0f, lip, colour::caseLip);
    strip (0.0f, 1.0f, juce::Colours::white.withAlpha (strength::panelEdgeLit));
    strip (lip, 1.5f, juce::Colours::black.withAlpha (strength::panelEdgeShade));
    strip (lip + 1.5f, 1.0f, juce::Colours::white.withAlpha (strength::panelEdgeLit * 0.4f));
    strip (h - lip, lip, colour::caseLip.darker (0.3f));
    strip (h - lip - 1.5f, 1.5f, juce::Colours::black.withAlpha (strength::panelEdgeShade));
    strip (h - lip, 1.0f, juce::Colours::white.withAlpha (strength::panelEdgeLit * 0.6f));
    strip (h - 1.0f, 1.0f, juce::Colours::black.withAlpha (strength::panelEdgeShade));

    drawWalnutEnds (g, width, height, cheek);

    // Four screws on a full panel, two on the centre line of a low one.
    if (! withScrews)
        return;
    const float left = size::screwInset, right = (float) width - size::screwInset;
    if (height >= 100)
    {
        for (const float y : { size::screwEdge, h - size::screwEdge })
            for (const float x : { left, right })
                art::screw (g, { x, y }, size::screwRadius);
    }
    else
        for (const float x : { left, right })
            art::screw (g, { x, h * 0.5f }, size::screwRadius);
}

void OmegaLookAndFeel::drawPanelTitle (juce::Graphics& g, const juce::String& title, const juce::String& subTop,
                                       const juce::String& subBottom, juce::Point<int> at, int markX, int markY, juce::Colour ink)
{
    g.setColour (ink);
    const auto font = panelFont (size::panelTitleFont);
    g.setFont (font);
    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText (font, title, 0.0f, 0.0f);
    const int titleWidth = juce::roundToInt (glyphs.getBoundingBox (0, -1, true).getWidth()) + 6;
    g.drawText (title, at.x, at.y, titleWidth, 28, juce::Justification::centredLeft, false);
    if (subTop.isEmpty() && subBottom.isEmpty())
    {
        g.setFont (markFont());
        g.drawText ("omega", markX - 100, markY - 8, 200, 46, juce::Justification::centred, false);
        return;
    }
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
} // namespace omega::ui

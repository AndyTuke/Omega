#include "UI/PanelArt.h"
#include "UI/Theme.h"

#include <PanelArtData.h>

#include <map>

namespace omega::ui::art
{
namespace
{
constexpr float partScale = 3.0f, shadowScale = 2.0f; // picture pixels per reference pixel, as in render.py

// A picture and its half, quarter ... sizes. Drawing from the size just above the one needed keeps
// small parts smooth instead of sparkling.
struct Picture
{
    std::vector<juce::Image> sizes;
};

juce::Image halved (const juce::Image& source)
{
    const int sw = source.getWidth(), sh = source.getHeight();
    juce::Image result (juce::Image::ARGB, (sw + 1) / 2, (sh + 1) / 2, true);
    const juce::Image::BitmapData from (source, juce::Image::BitmapData::readOnly);
    juce::Image::BitmapData to (result, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < result.getHeight(); ++y)
        for (int x = 0; x < result.getWidth(); ++x)
        {
            int a = 0, r = 0, g = 0, b = 0;
            for (int dy = 0; dy < 2; ++dy)
                for (int dx = 0; dx < 2; ++dx)
                    if (2 * x + dx < sw && 2 * y + dy < sh)
                    {
                        const auto& p = *(const juce::PixelARGB*) from.getPixelPointer (2 * x + dx, 2 * y + dy);
                        a += p.getAlpha(); r += p.getRed(); g += p.getGreen(); b += p.getBlue();
                    }
            const auto mean = [] (int sum) { return (juce::uint8) ((sum + 2) / 4); };
            ((juce::PixelARGB*) to.getPixelPointer (x, y))->setARGB (mean (a), mean (r), mean (g), mean (b));
        }
    return result;
}

Picture withSizes (juce::Image image)
{
    Picture p;
    p.sizes.push_back (std::move (image));
    while (std::min (p.sizes.back().getWidth(), p.sizes.back().getHeight()) > 16)
        p.sizes.push_back (halved (p.sizes.back()));
    return p;
}

// Every picture used so far, shared by all the editors in this process and freed with JUCE's GUI.
class Store : private juce::DeletedAtShutdown
{
public:
    JUCE_DECLARE_SINGLETON_INLINE (Store, false)
    ~Store() override { clearSingletonInstance(); }

    const Picture& plain (const juce::String& name)
    {
        auto& p = pictures[name];
        if (p.sizes.empty())
            p = withSizes (load (name));
        return p;
    }

    // <name>-body in a colour (its pictured brightness times gain), with <name>-shine added over it.
    const Picture& tinted (const juce::String& name, juce::Colour colour, float gain)
    {
        auto& p = pictures[name + colour.toString() + juce::String (gain, 2)];
        if (! p.sizes.empty())
            return p;

        auto body = load (name + "-body");
        const auto shine = load (name + "-shine");
        jassert (body.getBounds() == shine.getBounds());
        {
            juce::Image::BitmapData to (body, juce::Image::BitmapData::readWrite);
            const juce::Image::BitmapData from (shine, juce::Image::BitmapData::readOnly);
            const float red = colour.getFloatRed() * gain, green = colour.getFloatGreen() * gain, blue = colour.getFloatBlue() * gain;
            for (int y = 0; y < body.getHeight(); ++y)
                for (int x = 0; x < body.getWidth(); ++x)
                {
                    auto& b = *(juce::PixelARGB*) to.getPixelPointer (x, y);
                    const auto& s = *(const juce::PixelARGB*) from.getPixelPointer (x, y);
                    const int a = std::max (b.getAlpha(), s.getAlpha());
                    const auto mix = [a] (float base, int added) { return (juce::uint8) std::min (a, juce::roundToInt (base) + added); };
                    b.setARGB ((juce::uint8) a, mix (red * b.getRed(), s.getRed()), mix (green * b.getGreen(), s.getGreen()),
                               mix (blue * b.getBlue(), s.getBlue()));
                }
        }
        p = withSizes (std::move (body));
        return p;
    }

    // A product's own; its data stay where they are for as long as the program runs, so where that is tells them apart.
    const Picture& whole (const Face& f)
    {
        auto& p = faces[f.data];
        if (p.sizes.empty())
            p = withSizes (decoded (f.data, f.size));
        return p;
    }

private:
    static juce::Image decoded (const char* data, int size)
    {
        return juce::ImageFileFormat::loadFrom (data, (size_t) size).convertedToFormat (juce::Image::ARGB);
    }

    static juce::Image load (const juce::String& name)
    {
        int size = 0;
        const auto* data = omega_panel_art::getNamedResource ((name.removeCharacters ("-") + "_webp").toRawUTF8(), size);
        jassert (data != nullptr);
        return decoded (data, size);
    }

    std::map<juce::String, Picture> pictures;
    std::map<const char*, Picture> faces;
};

// Draws a picture made at `pixels` per reference pixel, `scale` times its natural size, turned a little.
void place (juce::Graphics& g, const Picture& picture, float pixels, juce::Point<float> centre, float scale, float turn = 0.0f)
{
    const float screenPixels = scale * g.getInternalContext().getPhysicalPixelScaleFactor();
    size_t level = 0;
    float levelPixels = pixels;
    while (level + 1 < picture.sizes.size() && levelPixels * 0.5f >= screenPixels * 0.98f)
    {
        ++level;
        levelPixels *= 0.5f;
    }
    const auto& full = picture.sizes.front();
    const float half = levelPixels / pixels * 0.5f;
    juce::Graphics::ScopedSaveState saved (g);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.setOpacity (1.0f);
    g.drawImageTransformed (picture.sizes[level],
                            juce::AffineTransform::translation (-half * (float) full.getWidth(), -half * (float) full.getHeight())
                                .rotated (turn)
                                .scaled (scale / levelPixels)
                                .translated (centre));
}

void part (juce::Graphics& g, const juce::String& name, juce::Point<float> centre, float scale, float turn = 0.0f)
{
    place (g, Store::getInstance()->plain (name), partScale, centre, scale, turn);
}

// A picture whose outer `border` (across, down) stays as it is while its middle is stretched to fill r.
void stretched (juce::Graphics& g, const juce::String& name, juce::Rectangle<float> r, juce::Point<float> border)
{
    const auto& picture = Store::getInstance()->plain (name);
    const float screenPixels = g.getInternalContext().getPhysicalPixelScaleFactor();
    size_t level = 0;
    float pixels = partScale;
    for (; level + 1 < picture.sizes.size() && pixels * 0.5f >= screenPixels * 0.98f; ++level)
        pixels *= 0.5f;
    const auto& image = picture.sizes[level];
    const int edgeX = juce::roundToInt (border.x * pixels), edgeY = juce::roundToInt (border.y * pixels);
    const int from[2][4] = { { 0, edgeX, image.getWidth() - edgeX, image.getWidth() }, { 0, edgeY, image.getHeight() - edgeY, image.getHeight() } };
    const float to[2][4] = { { r.getX(), r.getX() + border.x, r.getRight() - border.x, r.getRight() }, { r.getY(), r.getY() + border.y, r.getBottom() - border.y, r.getBottom() } };

    juce::Graphics::ScopedSaveState saved (g);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.setOpacity (1.0f);
    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 3; ++x)
        {
            const juce::Rectangle<int> source (from[0][x], from[1][y], from[0][x + 1] - from[0][x], from[1][y + 1] - from[1][y]);
            const juce::Rectangle<float> target (to[0][x], to[1][y], to[0][x + 1] - to[0][x], to[1][y + 1] - to[1][y]);
            if (source.isEmpty() || target.isEmpty())
                continue;
            g.drawImageTransformed (image.getClippedImage (source), juce::AffineTransform::scale (target.getWidth() / (float) source.getWidth(), target.getHeight() / (float) source.getHeight())
                                                                        .translated (target.getX(), target.getY()));
        }
}

void shadow (juce::Graphics& g, const juce::String& name, juce::Point<float> centre, float scale)
{
    place (g, Store::getInstance()->plain ("shadow-" + name), shadowScale, centre, scale);
}

// The radii the models were built with (render.py).
constexpr float bigKnobRadius = 40.0f, smallKnobRadius = 17.0f, skirtedKnobRadius = 23.0f, screwRadius = 8.0f, buttonRadius = 10.0f, padRadius = 22.0f,
                lensRadius = 8.0f, jackNutRadius = 17.6f, plugCollarRadius = 10.0f, boardLength = 640.0f, boardWidth = 22.0f, domeRadius = 31.0f;
const juce::Point<float> drumCap { -4.0f, -7.6f }; // from a drum knob's middle
constexpr float switchScale = size::switchNutRadius / 13.0f;
constexpr float jackScale = size::jackNutRadius / jackNutRadius, plugScale = size::plugRadius / plugCollarRadius;

// A knob repeats itself every few degrees, and is pictured at steps between, so its ridges turn while
// the light on it stays put; the picture nearest the angle is turned the last degree or so.
void knob (juce::Graphics& g, const char* name, int repeats, int frames, juce::Point<float> centre, float scale, float angle)
{
    const float step = juce::MathConstants<float>::twoPi / (float) (repeats * frames);
    const int nearest = juce::roundToInt (angle / step);
    part (g, name + juce::String (juce::negativeAwareModulo (nearest, frames)), centre, scale, angle - (float) nearest * step);
}

void button (juce::Graphics& g, const char* name, juce::Point<float> centre, float scale, juce::Colour colour, bool lit, float litRadius)
{
    place (g, Store::getInstance()->tinted (name, colour, lit ? strength::litGain : strength::unlitGain), partScale, centre, scale);
    if (! lit)
        return;
    // Lit from inside: brightest in the middle.
    juce::ColourGradient core (colour.interpolatedWith (juce::Colours::white, 0.75f).withAlpha (strength::litCore), centre.x, centre.y,
                               colour.withAlpha (0.0f), centre.x + litRadius, centre.y, true);
    g.setGradientFill (core);
    g.fillEllipse (juce::Rectangle<float> (2.0f * litRadius, 2.0f * litRadius).withCentre (centre));
}

int nutAngle (int which) { return juce::negativeAwareModulo (which * 7 + which / 3, 4); }

struct KeyPicture { const char* name; float width, height; };
KeyPicture keyPicture (Key k)
{
    switch (k)
    {
        case Key::wide: return { "key-wide", 36.0f, 20.0f };
        case Key::tall: return { "key-tall", 30.0f, 52.0f };
        case Key::broad: return { "key-broad", 52.0f, 30.0f };
        case Key::block: return { "key-block", 52.0f, 52.0f };
        case Key::soft: return { "key-soft", 58.0f, 56.0f };
        case Key::framedPad: return { "frame-pad", 58.0f, 58.0f };
        case Key::framedSquare: return { "frame-square", 58.0f, 58.0f };
        case Key::framedSmall: return { "frame-small", 42.0f, 27.0f };
        case Key::framedMini: return { "frame-mini", 27.0f, 27.0f };
        case Key::framedWide: return { "frame-wide", 73.0f, 27.0f };
        case Key::framedBroad: return { "frame-broad", 73.0f, 58.0f };
        case Key::framedOblong: return { "frame-oblong", 90.0f, 50.0f };
        case Key::step: return { "key-step", 42.0f, 58.0f };
        case Key::lamped: return { "key-lamped", 52.0f, 52.0f };
        case Key::lettering: return { nullptr, 94.0f, 27.0f };
        case Key::touch: return { nullptr, 64.0f, 78.0f };
        case Key::left: return { "key-left", 20.0f, 20.0f };
        case Key::right: return { "key-right", 20.0f, 20.0f };
        case Key::square: break;
    }
    return { "key", 20.0f, 18.0f };
}

// The dark well an oblong framed key stands in, its lower lip catching the light; lit, the key's light falls into it, most below.
void keyWell (juce::Graphics& g, juce::Rectangle<float> frame, juce::Colour colour, bool lit)
{
    const auto well = frame.expanded (frame.getHeight() * 0.13f, frame.getHeight() * 0.11f);
    const float corner = frame.getHeight() * 0.22f;
    g.setGradientFill ({ juce::Colours::black, 0.0f, well.getY() + well.getHeight() * 0.7f, juce::Colours::white.withAlpha (strength::wellLip), 0.0f, well.getBottom() + 1.0f, false });
    g.drawRoundedRectangle (well.expanded (0.5f), corner, 1.2f);
    g.setColour (colour::keyWell);
    g.fillRoundedRectangle (well, corner);
    if (! lit)
        return;
    const auto under = colour.withMultipliedSaturation (1.2f);
    g.setColour (under.withAlpha (strength::wellGlow * 0.35f));
    g.fillRoundedRectangle (well, corner);
    for (const bool top : { true, false })
    {
        const juce::Point<float> from { well.getCentreX(), top ? frame.getY() : frame.getBottom() };
        juce::Graphics::ScopedSaveState saved (g);
        juce::Path shape;
        shape.addRoundedRectangle (well, corner);
        g.reduceClipRegion (shape);
        g.addTransform (juce::AffineTransform::scale (1.0f, 0.16f, from.x, from.y)); // wide and flat
        g.setGradientFill ({ under.withAlpha (strength::wellGlow * (top ? 0.6f : 1.0f)), from, under.withAlpha (0.0f), from.translated (well.getWidth() * 0.5f, 0.0f), true });
        g.fillEllipse (juce::Rectangle<float> (well.getWidth(), well.getWidth()).withCentre (from));
    }
}

// The light a lit frame throws: out over the panel, and a little in over the key.
void frameGlow (juce::Graphics& g, juce::Rectangle<float> frame, juce::Colour colour, bool outside, float corner = 3.0f)
{
    const float reach = outside ? 3.0f + frame.getHeight() * 0.11f : 5.0f, start = outside ? 0.0f : -3.0f;
    for (float d = 0.5f; d < reach; d += 1.0f)
    {
        const float fade = 1.0f - d / reach;
        g.setColour (colour.withAlpha ((outside ? 0.55f : 0.22f) * fade * fade));
        const auto ring = frame.expanded (outside ? d : start - d);
        g.drawRoundedRectangle (ring, std::max (0.5f, corner + (outside ? d : start)), 1.3f);
    }
}

const char* batName (Bat bat) { return bat == Bat::up ? "toggle-up" : bat == Bat::down ? "toggle-down" : "toggle-middle"; }

void addShadows (juce::Graphics& g, const juce::Component& parent)
{
    for (auto* child : parent.getChildren())
    {
        if (! child->isVisible() || child->getAlpha() <= 0.0f)
            continue;
        juce::Graphics::ScopedSaveState saved (g);
        const bool dimmed = child->getAlpha() < 1.0f; // its shadow goes with it
        if (dimmed)
            g.beginTransparencyLayer (child->getAlpha());
        g.setOrigin (child->getPosition());
        if (const auto* caster = dynamic_cast<const ShadowCaster*> (child))
            if (g.clipRegionIntersects (child->getLocalBounds().expanded (shadowReach)))
                caster->paintShadow (g);
        addShadows (g, *child);
        if (dimmed)
            g.endTransparencyLayer();
    }
}
} // namespace

void bigKnob (juce::Graphics& g, juce::Point<float> c, float r, float angle) { knob (g, "knob-big-", 8, 10, c, r / bigKnobRadius, angle); }
void smallKnob (juce::Graphics& g, juce::Point<float> c, float r) { part (g, "knob-small", c, r / smallKnobRadius); }
void skirtedKnob (juce::Graphics& g, juce::Point<float> c, float r) { part (g, "knob-skirted", c, r / skirtedKnobRadius); }
void skirtedKnobShadow (juce::Graphics& g, juce::Point<float> c, float r) { shadow (g, "knob-skirted", c, r / skirtedKnobRadius); }
void facetKnob (juce::Graphics& g, juce::Point<float> c, float r, float angle) { knob (g, "knob-facet-", 1, 36, c, r / bigKnobRadius, angle); }
void barKnob (juce::Graphics& g, juce::Point<float> c, float r, float angle) { knob (g, "knob-bar-", 1, 24, c, r / bigKnobRadius, angle); }
void silverKnob (juce::Graphics& g, juce::Point<float> c, float r, float angle, bool bar) { knob (g, bar ? "knob-slab-" : "knob-silver-", 1, bar ? 24 : 36, c, r / bigKnobRadius, angle); }
void ringedKnob (juce::Graphics& g, juce::Point<float> c, float r) { part (g, "knob-ringed", c, r / bigKnobRadius); }
void ringedKnobShadow (juce::Graphics& g, juce::Point<float> c, float r) { shadow (g, "knob-ringed", c, r / bigKnobRadius); }
void cappedKnob (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour cap) { place (g, Store::getInstance()->tinted ("knob-capped", cap, 1.0f), partScale, c, r / bigKnobRadius); }
void pointerKnob (juce::Graphics& g, juce::Point<float> c, float r, float angle, juce::Colour cap)
{
    // As knob(), in the cap's colour: the light on it stays put as it turns.
    constexpr int frames = 24;
    constexpr float step = juce::MathConstants<float>::twoPi / (float) frames;
    const int nearest = juce::roundToInt (angle / step);
    place (g, Store::getInstance()->tinted ("knob-pointer-" + juce::String (juce::negativeAwareModulo (nearest, frames)), cap, 1.0f), partScale, c, r / bigKnobRadius, angle - (float) nearest * step);
}
void clearKnob (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour light) { place (g, Store::getInstance()->tinted ("knob-clear", light, 1.0f), partScale, c, r / bigKnobRadius); }
void cappedKnobShadow (juce::Graphics& g, juce::Point<float> c, float r) { shadow (g, "knob-capped", c, r / bigKnobRadius); }
void dialKnob (juce::Graphics& g, juce::Point<float> c, float r) { part (g, "knob-dial", c, r / bigKnobRadius); }
void dialKnobShadow (juce::Graphics& g, juce::Point<float> c, float r) { shadow (g, "knob-dial", c, r / bigKnobRadius); }
void drumKnob (juce::Graphics& g, juce::Point<float> c, float r, bool black) { part (g, black ? "knob-drum-black" : "knob-drum-grey", c, r / bigKnobRadius); }
juce::Point<float> drumKnobCap (juce::Point<float> c, float r) { return c + drumCap * (r / bigKnobRadius); }
void drumKnobShadow (juce::Graphics& g, juce::Point<float> c, float r) { shadow (g, "knob-drum", c, r / bigKnobRadius); }
void facetKnobShadow (juce::Graphics& g, juce::Point<float> c, float r) { shadow (g, "knob-facet", c, r / bigKnobRadius); }
void bigKnobShadow (juce::Graphics& g, juce::Point<float> c, float r) { shadow (g, "knob-big", c, r / bigKnobRadius); }
void smallKnobShadow (juce::Graphics& g, juce::Point<float> c, float r) { shadow (g, "knob-small", c, r / smallKnobRadius); }

void jack (juce::Graphics& g, juce::Point<float> c, int which) { part (g, "jack-" + juce::String (nutAngle (which)), c, jackScale); }
void jackShadow (juce::Graphics& g, juce::Point<float> c, int which) { shadow (g, "jack-" + juce::String (nutAngle (which)), c, jackScale); }

void roundJack (juce::Graphics& g, juce::Point<float> c) { part (g, "jack-round", c, 1.0f); }
void roundJackShadow (juce::Graphics& g, juce::Point<float> c) { shadow (g, "jack-round", c, 1.0f); }

void midiSocket (juce::Graphics& g, juce::Point<float> c)
{
    g.setColour (juce::Colour (0xff050505)); // its face lies behind the panel, where the picture lets it through
    g.fillEllipse (juce::Rectangle<float> (51.0f, 51.0f).withCentre (c));
    part (g, "socket-midi", c, 1.0f);
}

void lever (juce::Graphics& g, juce::Point<float> c, bool up) { part (g, up ? "lever-up" : "lever-down", c, 1.0f); }
void leverShadow (juce::Graphics& g, juce::Point<float> c, bool up) { shadow (g, up ? "lever-up" : "lever-down", c, 1.0f); }
void slideCap (juce::Graphics& g, juce::Point<float> c)
{
    shadow (g, "slide-cap", c, 1.0f);
    part (g, "slide-cap", c, 1.0f);
}

void steelLever (juce::Graphics& g, juce::Point<float> c, bool across, int place, int places)
{
    const bool least = place == 0, most = place == places - 1;
    const juce::String name = juce::String ("lever-steel-") + (least ? (across ? "left" : "down") : most ? (across ? "right" : "up") : "middle");
    shadow (g, name, c, 1.0f);
    part (g, name, c, 1.0f);
}

void roundToggle (juce::Graphics& g, juce::Point<float> c, int place, int places)
{
    const juce::String name = juce::String ("toggle-round-") + (place == 0 ? "left" : place == places - 1 ? "right" : "middle");
    shadow (g, name, c, 1.0f);
    part (g, name, c, 1.0f);
}

void toggle (juce::Graphics& g, juce::Point<float> c, Bat bat) { part (g, batName (bat), c, switchScale); }
void toggleShadow (juce::Graphics& g, juce::Point<float> c, Bat bat) { shadow (g, batName (bat), c, switchScale); }

void faderSlot (juce::Graphics& g, float x, float top, float bottom)
{
    // The picture is 14 x 60: the slot in the middle, and bare panel round it.
    const float over = size::faderSlotOver + 1.3f;
    stretched (g, "fader-slot", { x - 7.0f, top - over, 14.0f, bottom - top + 2.0f * over }, { 6.0f, 20.0f });
}
void meterWindow (juce::Graphics& g, juce::Rectangle<float> r) { stretched (g, "meter-window", r.expanded (1.0f), { 6.0f, 6.0f }); }

void faderCap (juce::Graphics& g, juce::Point<float> c, bool upright)
{
    const juce::String name = upright ? "fader-up" : "fader-across";
    shadow (g, name, c, 1.0f);
    glow (g, c, size::faderGlow, colour::faderLight);
    part (g, name, c, 1.0f);
}

void metalFaderCap (juce::Graphics& g, juce::Point<float> c, bool wide)
{
    const juce::String name = wide ? "fader-chrome" : "fader-slim";
    shadow (g, name, c, 1.0f);
    part (g, name, c, 1.0f);
}

void screw (juce::Graphics& g, juce::Point<float> c, float r)
{
    shadow (g, "screw", c, r / screwRadius);
    // Turned to one of three angles, the same each time for a given place.
    part (g, "screw-" + juce::String (juce::negativeAwareModulo (juce::roundToInt (c.x) * 7 + juce::roundToInt (c.y), 3)), c, r / screwRadius);
}

void blackButton (juce::Graphics& g, juce::Point<float> c, float r) { part (g, "button-black", c, r / buttonRadius); }
void colouredButton (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour colour, bool lit) { button (g, "cap", c, r / buttonRadius, colour, lit, r); }
void pad (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour colour, bool lit) { button (g, "pad", c, r / padRadius, colour, lit, r); }
void domeButton (juce::Graphics& g, juce::Point<float> c, float r) { part (g, "button-dome", c, r / domeRadius); }
void domeButtonShadow (juce::Graphics& g, juce::Point<float> c, float r) { shadow (g, "button-dome", c, r / domeRadius); }
void blackButtonShadow (juce::Graphics& g, juce::Point<float> c, float r) { shadow (g, "button-black", c, r / buttonRadius); }
void colouredButtonShadow (juce::Graphics& g, juce::Point<float> c, float r) { shadow (g, "cap", c, r / buttonRadius); }
void padShadow (juce::Graphics& g, juce::Point<float> c, float r) { shadow (g, "pad", c, r / padRadius); }

float keyWidth (Key k, float height)
{
    const auto p = keyPicture (k);
    return p.width * height / p.height;
}
void key (juce::Graphics& g, juce::Point<float> c, float height, Key k, juce::Colour colour, bool lit)
{
    const auto p = keyPicture (k);
    if (k == Key::step || k == Key::lamped) // they have a lamp, and never light themselves
    {
        place (g, Store::getInstance()->tinted (p.name, colour, k == Key::lamped ? 1.0f : 1.2f), partScale, c, height / p.height);
        if (k == Key::step) // glossy: the room's light in its lower half, and shade under the ridge
        {
            const auto face = juce::Rectangle<float> (keyWidth (k, height) - 6.0f * height / p.height, height * 0.66f).withCentre ({ c.x, c.y + height * 0.125f });
            juce::ColourGradient sheen (juce::Colours::black.withAlpha (0.26f), 0.0f, face.getY(), juce::Colours::white.withAlpha (0.34f), 0.0f, face.getBottom(), false);
            sheen.addColour (0.45, juce::Colours::transparentBlack);
            sheen.addColour (0.55, juce::Colours::transparentWhite);
            g.setGradientFill (sheen);
            g.fillRoundedRectangle (face, 1.5f);
        }
        return;
    }
    if (k == Key::soft && lit) // the light comes through it and out round it
        frameGlow (g, juce::Rectangle<float> (keyWidth (k, height), height).withCentre (c), colour, true, 8.0f);
    if (! isFramed (k))
        return button (g, p.name, c, height / p.height, colour, lit, height * 0.5f);
    const auto frame = juce::Rectangle<float> (keyWidth (k, height), height).withCentre (c);
    const float corner = 3.6f * height / p.height; // as the frame's own
    if (k == Key::framedOblong)
        keyWell (g, frame, colour, lit);
    else if (lit)
        frameGlow (g, frame, colour, true, corner);
    place (g, Store::getInstance()->tinted (p.name, colour, lit ? strength::litGain : strength::frameGain), partScale, c, height / p.height);
    if (lit && k != Key::framedOblong)
        frameGlow (g, frame, colour, false, corner);
}
void keyShadow (juce::Graphics& g, juce::Point<float> c, float height, Key k)
{
    const auto p = keyPicture (k);
    if (p.name != nullptr) // lettering casts none
        shadow (g, p.name, c, height / p.height);
}

void glow (juce::Graphics& g, juce::Point<float> c, float radius, juce::Colour colour)
{
    juce::ColourGradient light (colour.withAlpha (strength::glow), c.x, c.y, colour.withAlpha (0.0f), c.x + radius, c.y, true);
    light.addColour (0.55, colour.withAlpha (strength::glow * 0.75f));
    g.setGradientFill (light);
    g.fillEllipse (juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (c));
}

void lens (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour colour, bool lit, float glowRadius)
{
    shadow (g, "lens", c, r / lensRadius);
    if (lit)
        glow (g, c, glowRadius, colour);
    button (g, "lens", c, r / lensRadius, colour, lit, r);
}

void plug (juce::Graphics& g, juce::Point<float> c, juce::Colour colour)
{
    shadow (g, "plug", c, plugScale);
    part (g, "plug-collar", c, plugScale);
    place (g, Store::getInstance()->tinted ("plug", colour, 1.0f), partScale, c, plugScale);
}

void wood (juce::Graphics& g, juce::Rectangle<float> r, bool leftSide, float yOrigin)
{
    juce::Graphics::ScopedSaveState saved (g);
    g.reduceClipRegion (r.toNearestIntEdges());
    const auto clip = g.getClipBounds().toFloat();

    // One board after another, every second one upside down, so each starts with the grain the last ended on.
    const auto& picture = Store::getInstance()->plain (leftSide ? "wood-left" : "wood-right");
    const int first = (int) std::floor ((clip.getY() + yOrigin) / boardLength), last = (int) std::floor ((clip.getBottom() + yOrigin) / boardLength);
    for (int i = first; i <= last; ++i)
    {
        juce::Graphics::ScopedSaveState board (g);
        const float middle = ((float) i + 0.5f) * boardLength - yOrigin;
        g.addTransform (juce::AffineTransform::scale (r.getWidth() / boardWidth, i % 2 != 0 ? -1.0f : 1.0f, r.getCentreX(), middle));
        place (g, picture, partScale, { r.getCentreX(), middle }, 1.0f);
    }
}

void face (juce::Graphics& g, const Face& f, juce::Rectangle<float> r)
{
    const auto& picture = Store::getInstance()->whole (f);
    place (g, picture, (float) picture.sizes.front().getWidth() / r.getWidth(), r.getCentre(), 1.0f);
}

void paintTexture (juce::Graphics& g, juce::Rectangle<float> r)
{
    juce::Graphics::ScopedSaveState saved (g);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    const auto& tile = Store::getInstance()->plain ("paint").sizes.front();
    g.setFillType (juce::FillType (tile, juce::AffineTransform::scale (size::paintTexturePixel)));
    g.fillRect (r);
}

void paintShadows (juce::Graphics& g, const juce::Component& panel) { addShadows (g, panel); }
} // namespace omega::ui::art

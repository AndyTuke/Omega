#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <map>
#include <vector>

namespace omega::tests
{
// Draws a window while noting every piece of lettering in it: what it says, where its ink landed, its colour, and how much
// of it was cut off at the edge it was drawn in. tests/scripts/check-panels.py reads the list and finds lettering that
// touches or runs under something else.
class TextMap : public juce::LowLevelGraphicsSoftwareRenderer
{
public:
    explicit TextMap (const juce::Image& image)
        : LowLevelGraphicsSoftwareRenderer (image), mask (juce::Image::SingleChannel, image.getWidth(), image.getHeight(), true)
    {
    }

    // The window at `scale`, as a picture (window.png), its lettering alone (.mask.png) and the list (.txt).
    static void write (juce::Component& window, float scale, const juce::File& to)
    {
        juce::Image image (juce::Image::ARGB, juce::roundToInt ((float) window.getWidth() * scale), juce::roundToInt ((float) window.getHeight() * scale), true);
        TextMap map (image);
        {
            juce::Graphics g (map);
            g.addTransform (juce::AffineTransform::scale (scale));
            window.paintEntireComponent (g, true);
        }
        save (image, to);
        save (map.mask.convertedToFormat (juce::Image::RGB), to.getSiblingFile (to.getFileNameWithoutExtension() + ".mask.png"));
        to.withFileExtension ("txt").replaceWithText (map.lines.joinIntoString ("\n"));
    }

    void setOrigin (juce::Point<int> o) override
    {
        place = juce::AffineTransform::translation (o).followedBy (place);
        LowLevelGraphicsSoftwareRenderer::setOrigin (o);
    }
    void addTransform (const juce::AffineTransform& t) override
    {
        place = t.followedBy (place);
        LowLevelGraphicsSoftwareRenderer::addTransform (t);
    }
    void saveState() override
    {
        saved.push_back ({ place, colour });
        LowLevelGraphicsSoftwareRenderer::saveState();
    }
    void restoreState() override
    {
        if (! saved.empty())
        {
            std::tie (place, colour) = saved.back();
            saved.pop_back();
        }
        LowLevelGraphicsSoftwareRenderer::restoreState();
    }
    void setFill (const juce::FillType& f) override
    {
        colour = f.colour;
        LowLevelGraphicsSoftwareRenderer::setFill (f);
    }

    void drawGlyphs (juce::Span<const uint16_t> glyphs, juce::Span<const juce::Point<float>> at, const juce::AffineTransform& t) override
    {
        const auto font = getFont();
        const auto face = font.getTypefacePtr();
        const float height = font.getHeightInPoints();
        juce::Path ink;
        juce::String text;
        for (size_t i = 0; i < glyphs.size(); ++i)
        {
            juce::Path one;
            face->getOutlineForGlyph (glyphs[i], one);
            one.applyTransform (juce::AffineTransform::scale (height * font.getHorizontalScale(), height).translated (at[i]).followedBy (t).followedBy (place));
            ink.addPath (one);
            text << letter (*face, glyphs[i]);
        }
        const auto box = ink.getBounds();
        if (! box.isEmpty() && ! colour.isTransparent())
        {
            const auto shown = getClipBounds().toFloat().transformedBy (place);
            const auto cut = std::max ({ shown.getX() - box.getX(), shown.getY() - box.getY(), box.getRight() - shown.getRight(), box.getBottom() - shown.getBottom(), 0.0f });
            juce::Graphics (mask).fillPath (ink);
            lines.add (juce::String (box.getX(), 1) + "\t" + juce::String (box.getY(), 1) + "\t" + juce::String (box.getWidth(), 1) + "\t" + juce::String (box.getHeight(), 1)
                       + "\t" + colour.toString() + "\t" + juce::String (cut, 1) + "\t" + text);
        }
        LowLevelGraphicsSoftwareRenderer::drawGlyphs (glyphs, at, t);
    }

private:
    static void save (const juce::Image& image, const juce::File& to)
    {
        to.deleteFile();
        juce::FileOutputStream out (to);
        juce::PNGImageFormat().writeImageToStream (image, out);
    }

    // Which character a glyph stands for, by asking the face about each printable one.
    juce::String letter (juce::Typeface& face, uint16_t glyph)
    {
        auto& known = letters[&face];
        if (known.empty())
            for (juce::juce_wchar c = 32; c < 0x2700; ++c)
                if (const auto g = face.getNominalGlyphForCodepoint (c))
                    known.emplace ((uint16_t) *g, c);
        const auto found = known.find (glyph);
        return found != known.end() ? juce::String::charToString (found->second) : juce::String ("?");
    }

    juce::Image mask;
    juce::StringArray lines;
    juce::AffineTransform place;
    juce::Colour colour;
    std::vector<std::pair<juce::AffineTransform, juce::Colour>> saved;
    std::map<const juce::Typeface*, std::map<uint16_t, juce::juce_wchar>> letters;
};
} // namespace omega::tests

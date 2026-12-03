#include "PluginEditor.h"
#include <BinaryData.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <string>

namespace
{
juce::Rectangle<int> knownFairchildArtworkBounds(const juce::String& entryName)
{
    // Exact alpha bounds from the original PSD export. CI checks these bounds;
    // this avoids scanning 5 million mostly-transparent pixels per GUI layer.
    static const std::map<std::string, juce::Rectangle<int>> bounds =
    {
        { "IMPUT/IMPUT_GAIN_L.png", { 1145, 218, 434, 436 } },
        { "IMPUT/IMPUT_GAIN_R.png", { 1145, 1036, 435, 438 } },
        { "AC_THRESHOLD/AC_THRESHOLD_L.png", { 1579, 217, 435, 436 } },
        { "AC_THRESHOLD/AC_THRESHOLD_R.png", { 1577, 1035, 435, 437 } },
        { "DC_TRESHOLD/dc_treshold_L.png", { 2091, 177, 273, 320 } },
        { "DC_TRESHOLD/dc_treshold_R.png", { 2091, 995, 273, 318 } },
        { "SC_FILTER/SC_FILTER_L.png", { 2290, 394, 284, 296 } },
        { "SC_FILTER/SC_FILTER_R.png", { 2299, 1215, 280, 299 } },
        { "TIME_CONST/TIME_CONST_L.png", { 2530, 177, 272, 316 } },
        { "TIME_CONST/TIME_CONST_R.png", { 2530, 999, 273, 315 } },
        { "METERING/metering_L.png", { 826, 221, 333, 448 } },
        { "METERING/metering_R.png", { 826, 1043, 333, 455 } },
        { "vu/FONDO_VU/fondo_vu_L.png", { 311, 247, 358, 241 } },
        { "vu/FONDO_VU/fondo_vu_R.png", { 262, 1065, 407, 368 } },
        { "vu/DIBUJO_VU_L__GROUP.png", { 320, 303, 344, 112 } },
        { "vu/DIBUJO_VU_R__GROUP.png", { 320, 1122, 344, 112 } },
        { "vu/AGUJA/aguja_L.png", { 319, 385, 162, 138 } },
        { "vu/AGUJA/aguja_R.png", { 318, 1203, 164, 140 } },
        { "vu/TAPA_vU/tapa_Vu_L.png", { 196, 124, 602, 627 } },
        { "vu/TAPA_vU/tapa_Vu_R.png", { 196, 942, 602, 627 } },
        { "luz_POWER/luz_power_OFF.png", { 260, 717, 257, 258 } },
        { "luz_POWER/luz_power_ON.png", { 260, 717, 257, 258 } },
        { "PALANCA/palanca_oFF.png", { 498, 736, 224, 232 } },
        { "PALANCA/palanca_ON.png", { 498, 736, 224, 232 } },
        { "link_vert_lat_vert_link_ind/link_vert_lat_vert_link_ind.png", { 2413, 707, 294, 287 } }
    };
    const auto it = bounds.find(entryName.toStdString());
    return it != bounds.end() ? it->second : juce::Rectangle<int>();
}

juce::Image loadFairchildArtwork(const juce::String& entryName)
{
    static std::map<std::string, juce::Image> cache;
    const auto key = entryName.toStdString();
    if (const auto it = cache.find(key); it != cache.end())
        return it->second;

    juce::MemoryInputStream memory(BinaryData::PanelArtwork_zip,
                                   static_cast<size_t>(BinaryData::PanelArtwork_zipSize), false);
    juce::ZipFile archive(&memory, false);
    const int index = archive.getIndexOfFileName(entryName);
    if (index < 0)
        return {};

    std::unique_ptr<juce::InputStream> input(archive.createStreamForEntry(index));
    if (!input)
        return {};

    auto full = juce::ImageFileFormat::loadFrom(*input);
    if (!full.isValid())
        return {};

    auto cropBounds = knownFairchildArtworkBounds(entryName);
    if (cropBounds.getWidth() <= 0 || cropBounds.getHeight() <= 0)
    {
        // Fallback for any future artwork not in the fixed PSD manifest.
        int minX = full.getWidth(), minY = full.getHeight();
        int maxX = -1, maxY = -1;
        for (int y = 0; y < full.getHeight(); ++y)
            for (int x = 0; x < full.getWidth(); ++x)
                if (full.getPixelAt(x, y).getAlpha() > 8)
                {
                    minX = std::min(minX, x);
                    minY = std::min(minY, y);
                    maxX = std::max(maxX, x);
                    maxY = std::max(maxY, y);
                }
        if (maxX < minX || maxY < minY)
            return {};
        cropBounds = { minX, minY, maxX - minX + 1, maxY - minY + 1 };
    }

    if (cropBounds.getX() < 0 || cropBounds.getY() < 0
        || cropBounds.getRight() > full.getWidth()
        || cropBounds.getBottom() > full.getHeight())
        return {};

    auto cropped = full.getClippedImage(cropBounds);
    cache.emplace(key, cropped);
    return cropped;
}

juce::Image loadCraychildBackground()
{
    // The user's original full-panel artwork is embedded in the VST3 binary.
    // Decode it once and reuse the cached image for every editor repaint.
    static const juce::Image background = juce::ImageCache::getFromMemory(
        BinaryData::fondo_craychild_png, static_cast<size_t>(BinaryData::fondo_craychild_pngSize));
    return background;
}

juce::String artworkForControl(const juce::Slider& slider)
{
    const auto name = slider.getName();
    if (name == "INPUT_GAIN_L")        return "IMPUT/IMPUT_GAIN_L.png";
    if (name == "INPUT_GAIN_R")        return "IMPUT/IMPUT_GAIN_R.png";
    if (name == "THRESHOLD_L")         return "AC_THRESHOLD/AC_THRESHOLD_L.png";
    if (name == "THRESHOLD_R")         return "AC_THRESHOLD/AC_THRESHOLD_R.png";
    if (name == "TIME_CONSTANT_L")     return "TIME_CONST/TIME_CONST_L.png";
    if (name == "TIME_CONSTANT_R")     return "TIME_CONST/TIME_CONST_R.png";
    if (name == "METERING_SELECTOR_L") return "METERING/metering_L.png";
    if (name == "METERING_SELECTOR_R") return "METERING/metering_R.png";
    return {};
}
}

using namespace juce;

void Fairchild670Editor::HardwareLookAndFeel::drawRotarySlider(Graphics& g, int x, int y, int w, int h,
                                                               float proportion, float start, float end, Slider& slider)
{
    const float cx = x + w * 0.5f, cy = y + h * 0.48f;
    const float radius = std::min(w, h) * (slider.getName().startsWith("TIME_CONSTANT") ? 0.27f : 0.36f);
    const float referenceHeight = slider.getName().startsWith("METERING_SELECTOR") ? 88.0f
                                : slider.getName() == "MODE_SELECTOR" ? 145.0f
                                : radius < 25.0f ? 38.0f : 120.0f;
    const float fontScale = h / referenceHeight;
    const float angle = start + proportion * (end - start);

    // Render the actual PSD-exported mechanical artwork for the main channel
    // controls. The original white index is rotated with the current parameter.
    const auto artworkName = artworkForControl(slider);
    if (artworkName.isNotEmpty())
    {
        const auto artwork = loadFairchildArtwork(artworkName);
        if (artwork.isValid())
        {
            const float fit = 0.90f * std::min(w / static_cast<float>(artwork.getWidth()),
                                                h / static_cast<float>(artwork.getHeight()));
            const float drawW = artwork.getWidth() * fit;
            const float drawH = artwork.getHeight() * fit;
            const Rectangle<float> destination(cx - drawW * 0.5f, cy - drawH * 0.5f, drawW, drawH);
            const bool isMeterSelector = slider.getName().startsWith("METERING_SELECTOR");
            const float rotation = isMeterSelector ? (proportion - 0.5f) * 0.85f
                                                   : (proportion - 0.5f) * 4.45f;
            Graphics::ScopedSaveState save(g);
            g.addTransform(AffineTransform::rotation(rotation, cx, cy));
            g.drawImage(artwork, destination);
            return;
        }
    }

    // The original BAL / ZERO / BAL selector is a three-position rotary switch,
    // visually distinct from the continuously variable audio controls.
    if (slider.getName().startsWith("METERING_SELECTOR"))
    {
        const float r = std::min(w, h) * 0.25f;
        const float sx = x + w * 0.5f, sy = y + h * 0.48f;
        g.setColour(Colour(0xff080a0b));
        g.fillEllipse(sx - r - 3.0f, sy - r + 2.0f, (r + 3.0f) * 2.0f, (r + 3.0f) * 2.0f);
        ColourGradient shell(Colour(0xff4b5051), sx-r, sy-r, Colour(0xff080a0b), sx+r, sy+r, false);
        g.setGradientFill(shell);
        g.fillEllipse(sx-r, sy-r, r*2.0f, r*2.0f);
        g.setColour(Colour(0xffece8dc));
        g.drawEllipse(sx-r, sy-r, r*2.0f, r*2.0f, 1.2f);
        for (int i=0;i<3;++i)
        {
            const float a = MathConstants<float>::pi * (7.0f / 6.0f + i / 3.0f);
            const float tx = sx + std::cos(a) * (r + 10.0f);
            const float ty = sy + std::sin(a) * (r + 10.0f);
            g.setColour(Colour(0xffded9cb));
            g.setFont(Font(8.5f * fontScale, Font::bold));
            g.drawText(i==1 ? "ZERO" : "BAL",
                       Rectangle<int>(roundToInt(tx-21), roundToInt(ty-6), 42, 12),
                       Justification::centred, false);
        }
        const int selectedPosition = jlimit(0, 2, roundToInt(proportion * 2.0f));
        const float selected = MathConstants<float>::pi * (7.0f / 6.0f + selectedPosition / 3.0f);
        g.setColour(Colour(0xffe0ddd2));
        g.drawLine(sx, sy, sx + std::cos(selected) * r * 0.72f,
                   sy + std::sin(selected) * r * 0.72f, 4.0f);
        g.setColour(Colour(0xfff0eee4));
        g.fillEllipse(sx-4.0f, sy-4.0f, 8.0f, 8.0f);
        return;
    }

    if (slider.getName() == "MODE_SELECTOR")
    {
        const float r = std::min(w, h) * 0.22f;
        const float sx = x + w * 0.5f, sy = y + h * 0.42f;
        g.setColour(Colour(0xff080a0b));
        g.fillEllipse(sx-r-4.0f, sy-r+3.0f, (r+4.0f)*2.0f, (r+4.0f)*2.0f);
        ColourGradient base(Colour(0xff4b5051), sx-r, sy-r, Colour(0xff080a0b), sx+r, sy+r, false);
        g.setGradientFill(base);
        g.fillEllipse(sx-r, sy-r, r*2.0f, r*2.0f);
        g.setColour(Colour(0xffece8dc));
        g.drawEllipse(sx-r, sy-r, r*2.0f, r*2.0f, 1.2f);
        const float a = MathConstants<float>::pi * (5.0f / 4.0f + (proportion >= 0.5f ? 1.0f/2.0f : 0.0f));
        g.setColour(Colour(0xffd9d5c9));
        g.drawLine(sx, sy, sx + std::cos(a)*r*1.25f, sy + std::sin(a)*r*1.25f, 5.0f);
        g.setColour(Colour(0xffd8d5ca));
        g.fillEllipse(sx + std::cos(a)*r*1.25f - 5.0f, sy + std::sin(a)*r*1.25f - 5.0f, 10.0f, 10.0f);
        g.setColour(Colour(0xffded9cb));
        g.setFont(Font(9.0f * fontScale, Font::bold));
        g.drawFittedText("LEFT RIGHT", x+1, y+h-20, w/2-2, 14, Justification::centred, 1);
        g.drawFittedText("LAT VERT", x+w/2, y+h-20, w/2-1, 14, Justification::centred, 1);
        return;
    }

    // Small BALANCE / ZERO screwdriver trims are drawn as slotted calibration screws.
    if (radius < 25.0f)
    {
        g.setColour(Colour(0x99000000));
        g.fillEllipse(cx - radius - 1.5f, cy - radius + 1.5f, (radius + 1.5f) * 2.0f, (radius + 1.5f) * 2.0f);
        ColourGradient screw(Colour(0xffd7d4ca), cx - radius, cy - radius,
                             Colour(0xff34393a), cx + radius, cy + radius, false);
        g.setGradientFill(screw);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(Colour(0xfff0ede2));
        g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.0f);
        g.setColour(Colour(0xff202527));
        g.drawLine(cx - std::cos(angle) * radius * 0.62f, cy - std::sin(angle) * radius * 0.62f,
                   cx + std::cos(angle) * radius * 0.62f, cy + std::sin(angle) * radius * 0.62f, 2.8f);
        g.setColour(Colour(0xffd8d5ca));
        g.drawLine(cx - std::cos(angle) * radius * 0.55f, cy - std::sin(angle) * radius * 0.55f,
                   cx + std::cos(angle) * radius * 0.55f, cy + std::sin(angle) * radius * 0.55f, 0.8f);
        return;
    }

    g.setColour(Colour(0x99000000));
    g.fillEllipse(cx - radius - 3.0f, cy - radius + 2.0f, (radius + 3.0f) * 2.0f, (radius + 3.0f) * 2.0f);

    ColourGradient body(Colour(0xff555a5c), cx - radius, cy - radius,
                        Colour(0xff080a0b), cx + radius, cy + radius, false);
    body.addColour(0.48, Colour(0xff252a2c));
    g.setGradientFill(body);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    g.setColour(Colour(0xffe6e3d8));
    g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.4f);
    g.setColour(Colour(0xff16191b));
    g.drawEllipse(cx - radius + 4.0f, cy - radius + 4.0f, (radius - 4.0f) * 2.0f, (radius - 4.0f) * 2.0f, 1.0f);

    const bool isTime = slider.getName().startsWith("TIME_CONSTANT");
    const int tickIntervals = isTime ? 5 : 10;
    for (int i = 0; i <= tickIntervals; ++i)
    {
        const float a = start + (end - start) * (float(i) / float(tickIntervals));
        const float r1 = radius + 5.0f;
        const float r2 = radius + 12.0f;
        g.setColour(Colour(0xffe0d9c8));
        g.drawLine(cx + std::cos(a) * r1, cy + std::sin(a) * r1,
                   cx + std::cos(a) * r2, cy + std::sin(a) * r2, 1.5f);
    }

    // Engraved scale values reproduce the manual's 0-20 / 0-10 / 1-6 markings.
    const int labels = isTime ? 6 : 11;
    g.setColour(Colour(0xffd9d4c8));
    g.setFont(Font(8.5f * fontScale, Font::bold));
    for (int i = 0; i < labels; ++i)
    {
        const float t = float(i) / float(labels - 1);
        const float a = start + (end - start) * t;
        const int value = roundToInt(slider.getMinimum() + (slider.getMaximum() - slider.getMinimum()) * t);
        const String text = isTime ? String(value + 1) : String(value);
        const float labelRadius = radius + 20.0f;
        const int tx = roundToInt(cx + std::cos(a) * labelRadius - 10.0f);
        const int ty = roundToInt(cy + std::sin(a) * labelRadius - 6.0f);
        g.drawFittedText(text, Rectangle<int>(tx, ty, 20, 12), Justification::centred, 1);
    }

    g.setColour(Colour(0xff111416));
    g.drawLine(cx, cy, cx + std::cos(angle) * radius * 0.76f,
               cy + std::sin(angle) * radius * 0.76f, 4.0f);
    g.setColour(Colour(0xfff0eee4));
    g.drawLine(cx, cy, cx + std::cos(angle) * radius * 0.76f - 1.0f,
               cy + std::sin(angle) * radius * 0.76f - 1.0f, 1.2f);
    g.setColour(Colour(0xff202426));
    g.fillEllipse(cx - 5.0f, cy - 5.0f, 10.0f, 10.0f);
    g.setColour(Colour(0xffbfc0b8));
    g.drawEllipse(cx - 5.0f, cy - 5.0f, 10.0f, 10.0f, 1.0f);
}

void Fairchild670Editor::HardwareLookAndFeel::drawToggleButton(Graphics& g, ToggleButton& b,
                                                               bool highlighted, bool down)
{
    const bool on = b.getToggleState();

    if (b.getName() == "POWER")
    {
        const auto lamp = loadFairchildArtwork(on ? "luz_POWER/luz_power_ON.png"
                                                  : "luz_POWER/luz_power_OFF.png");
        const auto lever = loadFairchildArtwork(on ? "PALANCA/palanca_ON.png"
                                                    : "PALANCA/palanca_oFF.png");
        const auto r = b.getLocalBounds().toFloat().reduced(2.0f);
        const float side = std::min(r.getHeight() - 2.0f, r.getWidth() * 0.56f);
        if (lamp.isValid())
            g.drawImage(lamp, Rectangle<float>(r.getX(), r.getCentreY() - side * 0.5f, side, side));
        if (lever.isValid())
            g.drawImage(lever, Rectangle<float>(r.getRight() - side, r.getCentreY() - side * 0.5f, side, side));
        g.setColour(Colour(0xffd6d2c5));
        g.setFont(Font(9.0f, Font::bold));
        g.drawText("POWER", Rectangle<int>(roundToInt(r.getX() + side + 3.0f),
                                            roundToInt(r.getY() + 4.0f),
                                            roundToInt(std::max(0.0f, r.getWidth() - 2.0f * side - 6.0f)),
                                            roundToInt(r.getHeight() - 8.0f)),
                   Justification::centred, false);
        return;
    }

    if (b.getName() == "LINK_LR")
    {
        const auto artwork = loadFairchildArtwork("link_vert_lat_vert_link_ind/link_vert_lat_vert_link_ind.png");
        const auto r = b.getLocalBounds().toFloat().reduced(2.0f);
        if (artwork.isValid())
        {
            const float side = std::min(r.getHeight() - 18.0f, r.getWidth() * 0.72f);
            g.drawImage(artwork, Rectangle<float>(r.getCentreX() - side * 0.5f,
                                                   r.getY(), side, side));
        }
        g.setColour(Colour(0xffd6d2c5));
        g.setFont(Font(9.0f, Font::bold));
        g.drawText("LINK L/R", Rectangle<int>(roundToInt(r.getX()), roundToInt(r.getBottom() - 17.0f),
                                              roundToInt(r.getWidth()), 15),
                   Justification::centred, false);
        return;
    }

    auto r = b.getLocalBounds().toFloat().reduced(2.0f);
    g.setColour(Colour(0xff07090a));
    g.fillRoundedRectangle(r.translated(0.0f, 2.0f), 4.0f);
    ColourGradient plate(Colour(0xff4b5051), r.getX(), r.getY(),
                         Colour(0xff171b1c), r.getX(), r.getBottom(), false);
    g.setGradientFill(plate);
    g.fillRoundedRectangle(r, 4.0f);
    g.setColour(highlighted ? Colour(0xffd7c6a0) : Colour(0xff777d7b));
    g.drawRoundedRectangle(r, 4.0f, 1.0f);

    const float cx = r.getX() + 21.0f, cy = r.getCentreY();
    g.setColour(Colour(0xff090b0c));
    g.fillEllipse(cx - 12.0f, cy - 12.0f, 24.0f, 24.0f);
    g.setColour(Colour(0xffaeb0a7));
    g.drawEllipse(cx - 12.0f, cy - 12.0f, 24.0f, 24.0f, 1.0f);
    const float leverAngle = on ? -0.95f : 0.95f;
    g.setColour(Colour(0xff171a1b));
    g.drawLine(cx, cy, cx + std::sin(leverAngle) * 10.0f,
               cy - std::cos(leverAngle) * 10.0f, 5.0f);
    g.setColour(Colour(0xffd9d5c9));
    g.fillEllipse(cx + std::sin(leverAngle) * 10.0f - 3.5f,
                  cy - std::cos(leverAngle) * 10.0f - 3.5f, 7.0f, 7.0f);

    g.setColour(Colour(0xffe6e1d5));
    g.setFont(Font(11.0f * (r.getHeight() / 34.0f), Font::bold));
    const bool isLink = b.getName() == "LINK_LR";
    g.drawText(isLink ? "LINK L/R" : "ON",
               Rectangle<int>((int)r.getX() + 43, (int)r.getY() + 3,
                              (int)r.getWidth() - 76, (int)r.getHeight() - 6),
               Justification::centredLeft, false);

    auto lamp = Rectangle<float>(r.getRight() - 22.0f, cy - 6.0f, 12.0f, 12.0f);
    g.setColour(on ? Colour(0xffffa33b) : Colour(0xff302a21));
    g.fillEllipse(lamp);
    g.setColour(Colour(0xffd5c6a5));
    g.drawEllipse(lamp, 1.0f);
    if (on)
    {
        g.setColour(Colour(0x66ff9a30));
        g.fillEllipse(lamp.expanded(3.0f));
    }
    if (down)
    {
        g.setColour(Colour(0x22000000));
        g.fillRoundedRectangle(r, 4.0f);
    }
}

void Fairchild670Editor::MeterView::paint(Graphics& g)
{
    // The full faceplate already contains the original VU housing, cream dial,
    // printed scale and glass. Draw ONLY the live GR needle here; redrawing
    // the static PSD layers created the obvious doubled-meter appearance.
    const auto bounds = getLocalBounds().toFloat();
    if (bounds.isEmpty()) return;
    constexpr float sourceW = 602.0f, sourceH = 627.0f;
    const float sx = bounds.getWidth() / sourceW;
    const float sy = bounds.getHeight() / sourceH;
    const float scale = std::min(sx, sy);
    const float ox = bounds.getX() + (bounds.getWidth() - sourceW * scale) * 0.5f;
    const float oy = bounds.getY() + (bounds.getHeight() - sourceH * scale) * 0.5f;
    const float pivotSourceX = leftChannel ? 481.0f - 196.0f : 482.0f - 196.0f;
    const float pivotSourceY = leftChannel ? 523.0f - 124.0f : 1343.0f - 942.0f;
    const float restTipSourceX = 551.0f - 196.0f;
    const float restTipSourceY = leftChannel ? 332.0f - 124.0f : 1141.0f - 942.0f;
    const float maxTipSourceX = 320.0f - 196.0f;
    const float maxTipSourceY = leftChannel ? 391.0f - 124.0f : 1210.0f - 942.0f;
    const Point<float> pivot(ox + pivotSourceX * scale, oy + pivotSourceY * scale);
    const Point<float> restTip(ox + restTipSourceX * scale, oy + restTipSourceY * scale);
    const Point<float> maxTip(ox + maxTipSourceX * scale, oy + maxTipSourceY * scale);
    const float grDb = jlimit(0.0f, 20.0f, gainReduction.load(std::memory_order_relaxed));
    const float restAngle = std::atan2(restTip.y - pivot.y, restTip.x - pivot.x);
    const float maxAngle = std::atan2(maxTip.y - pivot.y, maxTip.x - pivot.x);
    static constexpr float grMarks[] = { 0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 7.0f, 10.0f, 20.0f };
    static constexpr float angleMarksDeg[] = { -69.8725f, -71.8f, -79.3f, -84.1f, -93.1f, -105.9f, -116.3f, -133.5f, -140.7f };
    const float angleOffset = restAngle - degreesToRadians(angleMarksDeg[0]);
    float angle = restAngle;
    for (int i = 0; i < 8; ++i)
    {
        if (grDb <= grMarks[i + 1])
        {
            const float t = (grDb - grMarks[i]) / (grMarks[i + 1] - grMarks[i]);
            angle = degreesToRadians(angleMarksDeg[i]) + angleOffset;
            angle += (degreesToRadians(angleMarksDeg[i + 1]) - degreesToRadians(angleMarksDeg[i])) * t;
            break;
        }
    }
    if (grDb >= 20.0f) angle = maxAngle;
    const float radius = pivot.getDistanceFrom(restTip);
    const float tipRadius = radius + (pivot.getDistanceFrom(maxTip) - radius) *
        jlimit(0.0f, 1.0f, std::abs((angle - restAngle) / (maxAngle - restAngle)));
    const Point<float> tip(pivot.x + std::cos(angle) * tipRadius, pivot.y + std::sin(angle) * tipRadius);
    const Point<float> axis = tip - pivot;
    const Point<float> normal(-axis.y, axis.x);
    const float n = std::max(0.001f, normal.getDistanceFromOrigin());
    const Point<float> unitNormal(normal.x / n, normal.y / n);
    const float halfWidth = std::max(0.65f, 2.0f * scale);
    Path needle;
    needle.startNewSubPath(tip);
    needle.lineTo(pivot + unitNormal * halfWidth);
    needle.lineTo(pivot - unitNormal * halfWidth);
    needle.closeSubPath();
    g.setColour(Colour(0x88000000));
    g.strokePath(needle, PathStrokeType(std::max(1.0f, 2.0f * scale)));
    g.setColour(Colour(0xff171311));
    g.fillPath(needle);
    g.setColour(Colour(0xffb7a58b));
    g.drawLine(pivot.x + unitNormal.x * halfWidth * 0.35f, pivot.y + unitNormal.y * halfWidth * 0.35f,
               tip.x, tip.y, std::max(0.45f, 0.7f * scale));
    const float hub = std::max(2.1f, 5.0f * scale);
    g.setColour(Colour(0xff171311));
    g.fillEllipse(pivot.x - hub, pivot.y - hub, hub * 2.0f, hub * 2.0f);
    g.setColour(Colour(0xffc7b99f));
    g.drawEllipse(pivot.x - hub, pivot.y - hub, hub * 2.0f, hub * 2.0f, std::max(0.6f, scale));
}

Fairchild670Editor::Fairchild670Editor(Fairchild670Processor& p)
    : AudioProcessorEditor(&p), processor(p), meterLeft(p.meterL, p.gainReductionL, true), meterRight(p.meterR, p.gainReductionR, false)
{
    setSize(1200, 673);
    setResizable(true, true);
    setResizeLimits(960, 539, 1800, 1010);
    getConstrainer()->setFixedAspectRatio(1200.0 / 673.0);

    auto setupDial = [this](Slider& s, double min, double max, double step, double initial)
    {
        configureDial(s, min, max, step, initial);
        s.setLookAndFeel(&hardwareLook);
        addAndMakeVisible(s);
    };

    setupDial(meterSelL, 0, 2, 1, 1);
    meterSelL.setName("METERING_SELECTOR_L");
    setupDial(balanceTrimL, 0, 1, 0.001, 0.5);
    setupDial(zeroTrimL, 0, 1, 0.001, 0.383);
    setupDial(inputGainL, 0, 20, 1, 13); inputGainL.setName("INPUT_GAIN_L");
    setupDial(thresholdL, 0, 10, 0.01, 10); thresholdL.setName("THRESHOLD_L");
    setupDial(timeConstantL, 0, 5, 1, 2); timeConstantL.setName("TIME_CONSTANT_L");

    setupDial(meterSelR, 0, 2, 1, 1);
    meterSelR.setName("METERING_SELECTOR_R");
    setupDial(balanceTrimR, 0, 1, 0.001, 0.5);
    setupDial(zeroTrimR, 0, 1, 0.001, 0.383);
    setupDial(inputGainR, 0, 20, 1, 13); inputGainR.setName("INPUT_GAIN_R");
    setupDial(thresholdR, 0, 10, 0.01, 10); thresholdR.setName("THRESHOLD_R");
    setupDial(timeConstantR, 0, 5, 1, 2); timeConstantR.setName("TIME_CONSTANT_R");
    setupDial(modeSelector, 0, 1, 1, 0); modeSelector.setName("MODE_SELECTOR");

    powerButton.setName("POWER");
    powerButton.setLookAndFeel(&hardwareLook);
    powerButton.setClickingTogglesState(true);
    addAndMakeVisible(powerButton);

    // Independent front-panel LINK L/R switch. LEFT is master when enabled.
    // Meter selectors and calibration trims remain independent per channel.
    linkButton.setName("LINK_LR");
    linkButton.setButtonText("LINK L/R");
    linkButton.setLookAndFeel(&hardwareLook);
    linkButton.setClickingTogglesState(true);
    addAndMakeVisible(linkButton);
    // LINK uses LEFT as the single master, matching the audio-thread parameter
    // policy. The right-hand controls are disabled while linked to prevent a
    // misleading UI state in which edits appear to work but are overridden by DSP.
    auto applyLinkState = [this]
    {
        const bool linked = linkButton.getToggleState();
        inputGainR.setEnabled(!linked);
        thresholdR.setEnabled(!linked);
        timeConstantR.setEnabled(!linked);

        if (linked)
        {
            syncingLinkedControls = true;
            inputGainR.setValue(inputGainL.getValue(), sendNotificationSync);
            thresholdR.setValue(thresholdL.getValue(), sendNotificationSync);
            timeConstantR.setValue(timeConstantL.getValue(), sendNotificationSync);
            syncingLinkedControls = false;
        }
    };
    linkButton.onClick = applyLinkState;

    // Restore the original mechanical DC-threshold and sidechain-filter artwork.
    // These are intentionally visual overlays until their DSP parameters are exposed.
    dcThresholdLArtwork.setImage(loadFairchildArtwork("DC_TRESHOLD/dc_treshold_L.png"));
    dcThresholdRArtwork.setImage(loadFairchildArtwork("DC_TRESHOLD/dc_treshold_R.png"));
    scFilterLArtwork.setImage(loadFairchildArtwork("SC_FILTER/SC_FILTER_L.png"));
    scFilterRArtwork.setImage(loadFairchildArtwork("SC_FILTER/SC_FILTER_R.png"));
    for (auto* artwork : { &dcThresholdLArtwork, &dcThresholdRArtwork, &scFilterLArtwork, &scFilterRArtwork })
    {
        artwork->setImagePlacement(RectanglePlacement::stretchToFit);
        artwork->setInterceptsMouseClicks(false, false);
        addAndMakeVisible(*artwork);
    }

    auto linkPair = [this](Slider& left, Slider& right)
    {
        auto* leftControl = &left;
        auto* rightControl = &right;
        left.onValueChange = [this, leftControl, rightControl]
        {
            if (linkButton.getToggleState() && !syncingLinkedControls)
            {
                syncingLinkedControls = true;
                rightControl->setValue(leftControl->getValue(), sendNotificationSync);
                syncingLinkedControls = false;
            }
        };
    };
    linkPair(inputGainL, inputGainR);
    linkPair(thresholdL, thresholdR);
    linkPair(timeConstantL, timeConstantR);

    addAndMakeVisible(meterLeft);
    addAndMakeVisible(meterRight);

    auto& state = processor.apvts;
    meterSelLAttachment = std::make_unique<SliderAttachment>(state, "meterL", meterSelL);
    balanceTrimLAttachment = std::make_unique<SliderAttachment>(state, "balanceL", balanceTrimL);
    zeroTrimLAttachment = std::make_unique<SliderAttachment>(state, "zeroL", zeroTrimL);
    inputGainLAttachment = std::make_unique<SliderAttachment>(state, "inGainL", inputGainL);
    thresholdLAttachment = std::make_unique<SliderAttachment>(state, "acThrL", thresholdL);
    timeConstantLAttachment = std::make_unique<SliderAttachment>(state, "timeCL", timeConstantL);
    meterSelRAttachment = std::make_unique<SliderAttachment>(state, "meterR", meterSelR);
    balanceTrimRAttachment = std::make_unique<SliderAttachment>(state, "balanceR", balanceTrimR);
    zeroTrimRAttachment = std::make_unique<SliderAttachment>(state, "zeroR", zeroTrimR);
    inputGainRAttachment = std::make_unique<SliderAttachment>(state, "inGainR", inputGainR);
    thresholdRAttachment = std::make_unique<SliderAttachment>(state, "acThrR", thresholdR);
    timeConstantRAttachment = std::make_unique<SliderAttachment>(state, "timeCR", timeConstantR);
    modeAttachment = std::make_unique<SliderAttachment>(state, "mode", modeSelector);
    powerAttachment = std::make_unique<ButtonAttachment>(state, "power", powerButton);
    linkAttachment = std::make_unique<ButtonAttachment>(state, "linkLR", linkButton);

    // Restore the linked channel relationship when an editor is reopened with LINK enabled.
    const bool linkedAtOpen = linkButton.getToggleState();
    inputGainR.setEnabled(!linkedAtOpen);
    thresholdR.setEnabled(!linkedAtOpen);
    timeConstantR.setEnabled(!linkedAtOpen);
    if (linkedAtOpen)
    {
        syncingLinkedControls = true;
        inputGainR.setValue(inputGainL.getValue(), sendNotificationSync);
        thresholdR.setValue(thresholdL.getValue(), sendNotificationSync);
        timeConstantR.setValue(timeConstantL.getValue(), sendNotificationSync);
        syncingLinkedControls = false;
    }

    startTimerHz(30);
}

Fairchild670Editor::~Fairchild670Editor()
{
    stopTimer();
    for (auto* s : { &meterSelL, &balanceTrimL, &zeroTrimL, &inputGainL, &thresholdL, &timeConstantL,
                     &meterSelR, &balanceTrimR, &zeroTrimR, &inputGainR, &thresholdR, &timeConstantR, &modeSelector })
        s->setLookAndFeel(nullptr);
    powerButton.setLookAndFeel(nullptr);
    linkButton.setLookAndFeel(nullptr);
}

void Fairchild670Editor::configureDial(Slider& s, double min, double max, double step, double initial)
{
    s.setSliderStyle(Slider::RotaryVerticalDrag);
    s.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
    s.setRange(min, max, step);
    s.setValue(initial, dontSendNotification);
    s.setMouseDragSensitivity(180);
    s.setVelocityBasedMode(false);
    s.setScrollWheelEnabled(false);
    s.setPopupDisplayEnabled(false, false, this);
    s.setDoubleClickReturnValue(true, initial);
}

void Fairchild670Editor::paint(Graphics& g)
{
    // Draw the exact background supplied by the user. The original panel art
    // is the complete static faceplate; interactive controls and live meters
    // are separate JUCE components layered above it.
    g.fillAll(juce::Colour(0xff111111));
    const auto background = loadCraychildBackground();
    if (background.isValid())
    {
        g.drawImage(background, juce::Rectangle<float>(0.0f, 0.0f, 1200.0f, 673.0f));
    }
}
void Fairchild670Editor::resized()
{
    const float scale = std::min(getWidth() / 1200.0f, getHeight() / 673.0f);
    const float ox = (getWidth() - 1200.0f * scale) * 0.5f;
    const float oy = (getHeight() - 673.0f * scale) * 0.5f;
    auto place = [scale, ox, oy](Component& component, float x, float y, float w, float h)
    {
        component.setBounds(roundToInt(ox + x * scale), roundToInt(oy + y * scale),
                            roundToInt(w * scale), roundToInt(h * scale));
    };
    constexpr float k = 0.4f; // 3000 x 1683 PSD -> 1200 x 673 editor
    place(powerButton, 260*k, 717*k, 462*k, 258*k);
    place(meterLeft, 196*k, 124*k, 602*k, 627*k);
    place(meterRight, 196*k, 942*k, 602*k, 627*k);
    place(meterSelL, 826*k, 221*k, 333*k, 448*k);
    place(zeroTrimL, 820*k, 570*k, 42*k, 42*k);
    place(balanceTrimL, 1050*k, 570*k, 42*k, 42*k);
    place(inputGainL, 1145*k, 218*k, 434*k, 436*k);
    place(thresholdL, 1579*k, 217*k, 435*k, 436*k);
    place(timeConstantL, 2530*k, 177*k, 272*k, 316*k);
    place(meterSelR, 826*k, 1043*k, 333*k, 455*k);
    place(balanceTrimR, 1050*k, 1388*k, 42*k, 42*k);
    place(zeroTrimR, 820*k, 1388*k, 42*k, 42*k);
    place(inputGainR, 1145*k, 1036*k, 435*k, 438*k);
    place(thresholdR, 1577*k, 1035*k, 435*k, 437*k);
    place(timeConstantR, 2530*k, 999*k, 273*k, 315*k);
    place(dcThresholdLArtwork, 2091*k, 177*k, 273*k, 320*k);
    place(dcThresholdRArtwork, 2091*k, 995*k, 273*k, 318*k);
    place(scFilterLArtwork, 2290*k, 394*k, 284*k, 296*k);
    place(scFilterRArtwork, 2299*k, 1215*k, 280*k, 299*k);
    place(modeSelector, 2413*k, 707*k, 294*k, 287*k);
    linkButton.setVisible(false); // The original faceplate has one central mode/link selector.
}

void Fairchild670Editor::timerCallback()
{
    processor.updateMeterReadings();
    const int leftMode = roundToInt(processor.apvts.getRawParameterValue("meterL")->load());
    const int rightMode = roundToInt(processor.apvts.getRawParameterValue("meterR")->load());
    meterLeft.setSelector(leftMode);
    meterRight.setSelector(rightMode);
}

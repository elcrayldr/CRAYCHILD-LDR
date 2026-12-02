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
        { "IMPUT/IMPUT_GAIN_L.png", { 1162, 234, 401, 404 } },
        { "IMPUT/IMPUT_GAIN_R.png", { 1162, 1053, 401, 405 } },
        { "AC_THRESHOLD/AC_THRESHOLD_L.png", { 1596, 233, 402, 403 } },
        { "AC_THRESHOLD/AC_THRESHOLD_R.png", { 1594, 1052, 401, 404 } },
        { "TIME_CONST/TIME_CONST_L.png", { 2547, 201, 237, 271 } },
        { "TIME_CONST/TIME_CONST_R.png", { 2548, 1022, 237, 271 } },
        { "METERING/metering_L.png", { 843, 250, 299, 401 } },
        { "METERING/metering_R.png", { 843, 1072, 299, 408 } },
        { "vu/FONDO_VU/fondo_vu_L.png", { 311, 247, 358, 241 } },
        { "vu/FONDO_VU/fondo_vu_R.png", { 262, 1065, 407, 368 } },
        { "vu/DIBUJO_VU_L__GROUP.png", { 320, 303, 344, 112 } },
        { "vu/DIBUJO_VU_R__GROUP.png", { 320, 1122, 344, 112 } },
        { "vu/AGUJA/aguja_L.png", { 319, 385, 162, 138 } },
        { "vu/AGUJA/aguja_R.png", { 318, 1203, 164, 140 } },
        { "vu/TAPA_vU/tapa_Vu_L.png", { 211, 139, 572, 597 } },
        { "vu/TAPA_vU/tapa_Vu_R.png", { 211, 957, 572, 597 } },
        { "luz_POWER/luz_power_OFF.png", { 278, 736, 221, 220 } },
        { "luz_POWER/luz_power_ON.png", { 273, 733, 226, 223 } },
        { "PALANCA/palanca_oFF.png", { 518, 755, 184, 191 } },
        { "PALANCA/palanca_ON.png", { 518, 760, 184, 191 } },
        { "link_vert_lat_vert_link_ind/link_vert_lat_vert_link_ind.png", { 2430, 725, 255, 248 } }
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
        const float side = std::min(r.getHeight() - 20.0f, r.getWidth() * 0.38f);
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
    auto bounds = getLocalBounds().toFloat().reduced(1.0f);

    // Rebuild each meter from the original PSD layers: recessed dial, original
    // scale artwork, live needle, then the transparent front bezel.
    const auto suffix = leftChannel ? String("L") : String("R");
    const auto fondo = loadFairchildArtwork("vu/FONDO_VU/fondo_vu_" + suffix + ".png");
    const auto dial = loadFairchildArtwork("vu/DIBUJO_VU_" + suffix + "__GROUP.png");
    const auto needle = loadFairchildArtwork("vu/AGUJA/aguja_" + suffix + ".png");
    const auto cover = loadFairchildArtwork("vu/TAPA_vU/tapa_Vu_" + suffix + ".png");

    if (fondo.isValid() && dial.isValid() && needle.isValid() && cover.isValid())
    {
        constexpr float housingWidth = 572.0f;
        constexpr float housingHeight = 597.0f;
        const int housingX = 211;
        const int housingY = leftChannel ? 139 : 957;
        const int fondoX = leftChannel ? 311 : 262;
        const int fondoY = leftChannel ? 247 : 1065;
        const int dialX = 320;
        const int dialY = leftChannel ? 303 : 1122;
        const int needleX = leftChannel ? 319 : 318;
        const int needleY = leftChannel ? 385 : 1203;

        const float scale = std::min(bounds.getWidth() / housingWidth,
                                     bounds.getHeight() / housingHeight);
        const float originX = bounds.getX() + (bounds.getWidth() - housingWidth * scale) * 0.5f;
        const float originY = bounds.getY() + (bounds.getHeight() - housingHeight * scale) * 0.5f;

        auto destinationFor = [=](int sourceX, int sourceY, const Image& image)
        {
            return Rectangle<float>(originX + (sourceX - housingX) * scale,
                                     originY + (sourceY - housingY) * scale,
                                     image.getWidth() * scale, image.getHeight() * scale);
        };

        g.drawImage(fondo, destinationFor(fondoX, fondoY, fondo));
        g.drawImage(dial, destinationFor(dialX, dialY, dial));

        const float grDb = jlimit(0.0f, 20.0f, gainReduction.load(std::memory_order_relaxed));
        const auto needleBounds = destinationFor(needleX, needleY, needle);
        const float pivotX = needleBounds.getX();
        const float pivotY = needleBounds.getY();
        {
            Graphics::ScopedSaveState save(g);
            const float sweep = (0.5f - grDb / 20.0f) * 0.9f;
            g.addTransform(AffineTransform::rotation(sweep, pivotX, pivotY));
            g.drawImage(needle, needleBounds);
        }

        g.drawImage(cover, destinationFor(housingX, housingY, cover));

        // Numeric GR remains explicit because the PSD's factory meter scale is
        // not yet calibrated to the modeled plate-current transfer.
        g.setColour(Colour(0xfff0e2c6));
        g.setFont(Font(std::max(8.0f, 12.0f * scale), Font::bold));
        g.drawFittedText("GR " + String(grDb, 1) + " dB",
                         Rectangle<int>(roundToInt(originX + 105.0f * scale),
                                        roundToInt(originY + 520.0f * scale),
                                        roundToInt(360.0f * scale),
                                        roundToInt(30.0f * scale)),
                         Justification::centred, 1);
        return;
    }

    g.setColour(Colour(0xff050607));
    g.fillRoundedRectangle(bounds.translated(0.0f, 3.0f), 5.0f);

    ColourGradient housing(Colour(0xff4a4e4e), bounds.getX(), bounds.getY(),
                           Colour(0xff090b0c), bounds.getRight(), bounds.getBottom(), false);
    g.setGradientFill(housing);
    g.fillRoundedRectangle(bounds, 5.0f);
    g.setColour(Colour(0xffb7b4a9));
    g.drawRoundedRectangle(bounds, 5.0f, 1.4f);

    // Original-style cream meter face, black scale and mechanical needle.
    const float meterScale = bounds.getHeight() / 156.0f;
    auto face = bounds.reduced(10.0f, 9.0f);
    ColourGradient paper(Colour(0xffffe6a3), face.getX(), face.getY(),
                         Colour(0xffb77a35), face.getRight(), face.getBottom(), false);
    paper.addColour(0.42, Colour(0xffffd17a));
    g.setGradientFill(paper);
    g.fillRoundedRectangle(face, 2.0f);
    // Restrained amber backlight halo, contained within the meter window.
    g.setColour(Colour(0x24ffad42));
    g.fillRoundedRectangle(face.reduced(2.0f), 2.0f);
    g.setColour(Colour(0xff4b4438));
    g.drawRoundedRectangle(face, 2.0f, 0.9f);

    const float cx = face.getCentreX();
    const float cy = face.getBottom() - 24.0f;
    const float radius = std::min(face.getWidth() * 0.43f, face.getHeight() * 0.73f);
    const float start = MathConstants<float>::pi * (200.0f / 180.0f);
    const float finish = MathConstants<float>::pi * (340.0f / 180.0f);

    Path scaleArc;
    for (int i = 0; i <= 64; ++i)
    {
        const float t = float(i) / 64.0f;
        const float angle = start + (finish - start) * t;
        const Point<float> p(cx + std::cos(angle) * radius,
                             cy + std::sin(angle) * radius * 0.82f);
        if (i == 0) scaleArc.startNewSubPath(p); else scaleArc.lineTo(p);
    }
    g.setColour(Colour(0xff28251f));
    g.strokePath(scaleArc, PathStrokeType(1.3f));

    // Fine graduation marks; no invented VU/dB scale is printed because the
    // original meter movement calibration has not yet been reconstructed.
    for (int i = 0; i <= 20; ++i)
    {
        const float t = float(i) / 20.0f;
        const float angle = start + (finish - start) * t;
        const bool major = (i % 5) == 0;
        const float rOuter = radius - 1.0f;
        const float rInner = radius - (major ? 11.0f : 6.0f);
        g.setColour(Colour(0xff28251f));
        g.drawLine(cx + std::cos(angle) * rOuter,
                   cy + std::sin(angle) * rOuter * 0.82f,
                   cx + std::cos(angle) * rInner,
                   cy + std::sin(angle) * rInner * 0.82f,
                   major ? 1.35f : 0.7f);
        if (major)
        {
            // The needle rests at the right stop at 0 dB GR and moves left
            // as reduction increases, so the printed scale must run 20 -> 0.
            const int db = 20 - i;
            const float labelRadius = radius - 22.0f;
            const int tx = roundToInt(cx + std::cos(angle) * labelRadius - 7.0f);
            const int ty = roundToInt(cy + std::sin(angle) * labelRadius * 0.82f - 5.0f);
            g.setFont(Font(7.0f * meterScale, Font::bold));
            g.drawText(String(db), tx, ty, 14, 10, Justification::centred, false);
        }
    }

    const float grDb = jlimit(0.0f, 20.0f, gainReduction.load(std::memory_order_relaxed));
    // 0 dB GR at the right stop; increasing reduction sweeps the needle left.
    const float t = 1.0f - grDb / 20.0f;
    const float needleAngle = start + (finish - start) * t;
    g.setColour(Colour(0xff24201b));
    g.drawLine(cx + 1.0f, cy + 1.0f,
               cx + std::cos(needleAngle) * radius * 0.88f,
               cy + std::sin(needleAngle) * radius * 0.72f, 2.0f);
    g.setColour(Colour(0xffa52f24));
    g.fillEllipse(cx - 3.2f, cy - 3.2f, 6.4f, 6.4f);
    g.setColour(Colour(0xffeee0c2));
    g.drawEllipse(cx - 3.2f, cy - 3.2f, 6.4f, 6.4f, 0.8f);

    g.setColour(Colour(0xff51483a));
    g.setFont(Font(7.5f * meterScale, Font::bold));
    g.drawFittedText("CRAY LDR",
                     Rectangle<int>((int)face.getX() + 4, (int)face.getY() + 4,
                                    (int)face.getWidth() - 8, 11),
                     Justification::centred, 1);
    g.setColour(Colour(0xff8f2d20));
    g.setFont(Font(10.0f * meterScale, Font::bold));
    g.drawFittedText("GR " + String(grDb, 1) + " dB",
                     Rectangle<int>((int)face.getX() + 4, (int)face.getY() + 17,
                                    (int)face.getWidth() - 8, 14),
                     Justification::centred, 1);

    // Keep the original three-position meter selector visibly functional while
    // the primary needle remains dedicated to the user's requested GR display.
    const String meterMode = selector == 0 ? "BAL A" : selector == 1 ? "ZERO" : "BAL B";
    g.setColour(Colour(0xff51483a));
    g.setFont(Font(6.5f * meterScale, Font::bold));
    g.drawFittedText("METER " + meterMode,
                     Rectangle<int>((int)face.getX() + 4, (int)face.getBottom() - 13,
                                    (int)face.getWidth() - 8, 10),
                     Justification::centred, 1);
}

Fairchild670Editor::Fairchild670Editor(Fairchild670Processor& p)
    : AudioProcessorEditor(&p), processor(p), meterLeft(p.meterL, p.gainReductionL, true), meterRight(p.meterR, p.gainReductionR, false)
{
    setSize(1200, 640);
    setResizable(true, true);
    setResizeLimits(960, 512, 1800, 960);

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
    const float scale = std::min(getWidth() / 1200.0f, getHeight() / 640.0f);
    const float ox = (getWidth() - 1200.0f * scale) * 0.5f;
    const float oy = (getHeight() - 640.0f * scale) * 0.5f;
    g.fillAll(Colour(0xff25292b));
    g.addTransform(AffineTransform(scale, 0.0f, ox, 0.0f, scale, oy));
    const float sx = 1.0f, sy = 1.0f;

    auto chassis = Rectangle<float>(0.0f, 0.0f, 1200.0f, 640.0f).reduced(12.0f);
    ColourGradient metal(Colour(0xff8e9290), chassis.getX(), chassis.getY(),
                         Colour(0xff33383a), chassis.getRight(), chassis.getBottom(), false);
    metal.addColour(0.42, Colour(0xff555b5d));
    g.setGradientFill(metal);
    g.fillRoundedRectangle(chassis, 12.0f * std::min(sx, sy));
    g.setColour(Colour(0xffc5c6bf));
    g.drawRoundedRectangle(chassis, 12.0f * std::min(sx, sy), 1.5f);

    auto panel = chassis.reduced(10.0f * std::min(sx, sy));
    // The reference unit uses a flat, nearly black silk-screened control plate,
    // not a glossy gradient or brushed-aluminium face.
    g.setColour(Colour(0xff171717));
    g.fillRect(panel);
    g.setColour(Colour(0xff080808));
    g.drawRect(panel, 2.0f);

    // Rack ears and elongated mounting slots.
    g.setColour(Colour(0xff050505));
    for (int y : { 74, 286, 498 })
    {
        g.fillRoundedRectangle(19.0f, (float)y, 27.0f, 18.0f, 8.0f);
        g.fillRoundedRectangle(1154.0f, (float)y, 27.0f, 18.0f, 8.0f);
        g.setColour(Colour(0xffc7c7c1));
        g.drawRoundedRectangle(19.0f, (float)y, 27.0f, 18.0f, 8.0f, 1.0f);
        g.drawRoundedRectangle(1154.0f, (float)y, 27.0f, 18.0f, 8.0f, 1.0f);
        g.setColour(Colour(0xff050505));
    }

    // Recessed panel fasteners, matching the six visible front-plate screws.
    auto drawFastener = [&g](float x, float y)
    {
        g.setColour(Colour(0xff070707));
        g.fillEllipse(x - 9.0f, y - 9.0f, 18.0f, 18.0f);
        g.setColour(Colour(0xff777873));
        g.drawEllipse(x - 8.0f, y - 8.0f, 16.0f, 16.0f, 1.0f);
        g.setColour(Colour(0xff343635));
        g.fillEllipse(x - 3.0f, y - 3.0f, 6.0f, 6.0f);
        g.setColour(Colour(0xffb0b0a8));
        g.drawLine(x - 2.5f, y + 2.5f, x + 2.5f, y - 2.5f, 0.8f);
    };
    for (auto p : { Point<float>(78, 88), Point<float>(78, 540), Point<float>(1122, 88),
                    Point<float>(1122, 540), Point<float>(470, 48), Point<float>(730, 592) })
        drawFastener(p.x, p.y);

    auto label = [&g, sx, sy](int x, int titleY, const String& title)
    {
        g.setColour(Colour(0xffd6d2c5));
        g.setFont(Font(8.5f * sy, Font::bold));
        g.drawFittedText(title, roundToInt(x*sx), roundToInt(titleY*sy), roundToInt(135*sx), roundToInt(14*sy),
                         Justification::centred, 1);
    };

    // Engraved model legend and subtle channel separation.
    g.setColour(Colour(0xffc9c4b8));
    g.setFont(Font(15.0f * sy, Font::bold));
    g.drawFittedText("STEREO LIMITER / COMPRESSOR", 410, 62, 390, 22,
                     Justification::centred, 1);
    g.setColour(Colour(0xff55514a));
    g.drawLine(245.0f, 116.0f, 850.0f, 116.0f, 1.0f);
    g.drawLine(245.0f, 338.0f, 850.0f, 338.0f, 1.0f);
    g.drawLine(870.0f, 116.0f, 870.0f, 530.0f, 1.0f);

    g.setColour(Colour(0xffd6d2c5));
    g.setFont(Font(9.5f * sy, Font::bold));
    const bool latVertMode = processor.apvts.getRawParameterValue("mode")->load() > 0.5f;
    g.drawFittedText(latVertMode ? "LEFT-LAT METERING" : "LEFT METERING",
                     roundToInt(255*sx), roundToInt(130*sy), roundToInt(135*sx), roundToInt(14*sy),
                     Justification::centred, 1);
    g.setColour(Colour(0xffd6d2c5));
    g.setFont(Font(8.0f * sy, Font::bold));
    g.drawFittedText("ZERO", roundToInt(265*sx), roundToInt(285*sy), roundToInt(50*sx), roundToInt(12*sy), Justification::centred, 1);
    g.drawFittedText("BAL", roundToInt(327*sx), roundToInt(285*sy), roundToInt(50*sx), roundToInt(12*sy), Justification::centred, 1);
    label(405, 130, "LEFT CHANNEL INPUT GAIN");
    label(555, 130, latVertMode ? "LEFT-LAT THRESHOLD" : "LEFT THRESHOLD");
    label(705, 130, latVertMode ? "LEFT-LAT TIME CONSTANT" : "LEFT TIME CONSTANT");

    g.setColour(Colour(0xffd6d2c5));
    g.setFont(Font(9.5f * sy, Font::bold));
    g.drawFittedText(latVertMode ? "RIGHT-VERT METERING" : "RIGHT METERING",
                     roundToInt(255*sx), roundToInt(352*sy), roundToInt(135*sx), roundToInt(14*sy),
                     Justification::centred, 1);
    g.setColour(Colour(0xffd6d2c5));
    g.setFont(Font(8.0f * sy, Font::bold));
    g.drawFittedText("ZERO", roundToInt(265*sx), roundToInt(507*sy), roundToInt(50*sx), roundToInt(12*sy), Justification::centred, 1);
    g.drawFittedText("BAL", roundToInt(327*sx), roundToInt(507*sy), roundToInt(50*sx), roundToInt(12*sy), Justification::centred, 1);
    label(405, 352, "RIGHT CHANNEL INPUT GAIN");
    label(555, 352, latVertMode ? "RIGHT-VERT THRESHOLD" : "RIGHT THRESHOLD");
    label(705, 352, latVertMode ? "RIGHT-VERT TIME CONSTANT" : "RIGHT TIME CONSTANT");

    g.setColour(Colour(0xffd7d2c5));
    g.setFont(Font(10.5f * sy, Font::bold));
    g.drawFittedText("AGC", roundToInt(935*sx), roundToInt(230*sy), roundToInt(165*sx), roundToInt(18*sy),
                     Justification::centred, 1);

    // Replace the original Fairchild wordmark in its lower-panel position.
    g.setColour(Colour(0xffc54a38));
    g.setFont(Font(23.0f * sy, Font::bold | Font::italic));
    g.drawFittedText("CRAY LDR", roundToInt(485*sx), roundToInt(565*sy), roundToInt(205*sx), roundToInt(30*sy),
                     Justification::centred, 1);
    g.drawFittedText("MODEL 670", roundToInt(905*sx), roundToInt(576*sy), roundToInt(130*sx), roundToInt(14*sy),
                     Justification::centred, 1);
}

void Fairchild670Editor::resized()
{
    const float scale = std::min(getWidth() / 1200.0f, getHeight() / 640.0f);
    const float ox = (getWidth() - 1200.0f * scale) * 0.5f;
    const float oy = (getHeight() - 640.0f * scale) * 0.5f;
    auto place = [scale, ox, oy](Component& c, int x, int y, int w, int h)
    {
        c.setBounds(roundToInt(ox + x * scale), roundToInt(oy + y * scale),
                    roundToInt(w * scale), roundToInt(h * scale));
    };

    place(powerButton, 48, 35, 185, 95);
    place(meterLeft, 42, 118, 190, 198);
    place(meterRight, 42, 354, 190, 198);

    place(meterSelL, 255, 145, 135, 88);
    place(zeroTrimL, 265, 247, 50, 38);
    place(balanceTrimL, 327, 247, 50, 38);
    place(inputGainL, 405, 145, 135, 120);
    place(thresholdL, 555, 145, 135, 120);
    place(timeConstantL, 705, 145, 135, 120);

    place(meterSelR, 255, 367, 135, 88);
    place(balanceTrimR, 327, 469, 50, 38);
    place(zeroTrimR, 265, 469, 50, 38);
    place(inputGainR, 405, 367, 135, 120);
    place(thresholdR, 555, 367, 135, 120);
    place(timeConstantR, 705, 367, 135, 120);

    place(modeSelector, 950, 250, 145, 145);
    place(linkButton, 950, 410, 145, 110);
}

void Fairchild670Editor::timerCallback()
{
    processor.updateMeterReadings();
    const int leftMode = roundToInt(processor.apvts.getRawParameterValue("meterL")->load());
    const int rightMode = roundToInt(processor.apvts.getRawParameterValue("meterR")->load());
    meterLeft.setSelector(leftMode);
    meterRight.setSelector(rightMode);
}

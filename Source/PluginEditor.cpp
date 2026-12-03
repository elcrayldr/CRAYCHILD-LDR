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
    if (name == "DC_THRESHOLD_L")       return "DC_TRESHOLD/dc_treshold_L.png";
    if (name == "DC_THRESHOLD_R")       return "DC_TRESHOLD/dc_treshold_R.png";
    if (name == "SC_FILTER_L")          return "SC_FILTER/SC_FILTER_L.png";
    if (name == "SC_FILTER_R")          return "SC_FILTER/SC_FILTER_R.png";
    if (name == "METERING_SELECTOR_L") return "METERING/metering_L.png";
    if (name == "METERING_SELECTOR_R") return "METERING/metering_R.png";
    return {};
}
}

using namespace juce;

void Fairchild670Editor::HardwareLookAndFeel::drawRotarySlider(Graphics& g, int x, int y, int w, int h,
                                                               float proportion, float start, float end, Slider& slider)
{
    const auto name = slider.getName();
    const float cx = x + w * 0.5f, cy = y + h * 0.5f;
    const float radius = std::min(w, h) * 0.36f;
    const float angle = start + proportion * (end - start);

    // The background PNG already contains the engraved scales. The exported
    // knob PNGs are full-panel PSD layers cropped to their exact alpha bounds.
    // Draw them at 1:1 scale against those bounds and rotate around the actual
    // white centre of the printed hub, not around the component rectangle.
    const auto artworkName = artworkForControl(slider);
    if (artworkName.isNotEmpty())
    {
        const auto artwork = loadFairchildArtwork(artworkName);
        if (artwork.isValid())
        {
            float pivotX = w * 0.5f, pivotY = h * 0.5f;
            float rotation = 0.0f;

            if (name == "INPUT_GAIN_L")      { pivotX = w * (214.0f / 434.0f); pivotY = h * (201.0f / 436.0f); }
            if (name == "INPUT_GAIN_R")      { pivotX = w * (215.0f / 435.0f); pivotY = h * (203.0f / 438.0f); }
            if (name == "THRESHOLD_L")       { pivotX = w * (212.0f / 435.0f); pivotY = h * (202.0f / 436.0f); }
            if (name == "THRESHOLD_R")       { pivotX = w * (213.0f / 435.0f); pivotY = h * (203.0f / 437.0f); }
            if (name == "TIME_CONSTANT_L")  { pivotX = w * (132.0f / 272.0f); pivotY = h * (140.0f / 316.0f); }
            if (name == "TIME_CONSTANT_R")  { pivotX = w * (133.0f / 273.0f); pivotY = h * (130.0f / 315.0f); }
            if (name == "METERING_SELECTOR_L") { pivotX = w * (162.0f / 333.0f); pivotY = h * (199.0f / 448.0f); }
            if (name == "METERING_SELECTOR_R") { pivotX = w * (164.0f / 333.0f); pivotY = h * (197.0f / 455.0f); }

            if (name.startsWith("INPUT_GAIN"))
            {
                // Printed scale: 0 at lower-right, 10 at 12 o'clock, 20 lower-left.
                // Angles are measured from the actual numeral/tick positions in fondo_craychild.png.
                static constexpr float marks[] = { 50.0f, 30.0f, 0.0f, -30.0f, -60.0f, -90.0f,
                                                    -120.0f, -150.0f, -180.0f, -205.0f, -230.0f };
                const float v = jlimit(0.0f, 20.0f, static_cast<float>(slider.getValue())) * 0.5f;
                const int i = jlimit(0, 9, static_cast<int>(std::floor(v)));
                const float t = v - static_cast<float>(i);
                const float pointerAngle = marks[i] + (marks[i + 1] - marks[i]) * t;
                rotation = degreesToRadians(pointerAngle + 90.0f); // PSD pointer rests at -90 degrees.
            }
            else if (name.startsWith("THRESHOLD"))
            {
                // Printed scale: 0 lower-left -> 5 top -> 10 lower-right.
                static constexpr float marks[] = { 135.0f, 150.0f, 165.0f, 195.0f, 225.0f, 270.0f,
                                                    300.0f, 330.0f, 360.0f, 390.0f, 420.0f };
                const float v = jlimit(0.0f, 10.0f, static_cast<float>(slider.getValue()));
                const int i = jlimit(0, 9, static_cast<int>(std::floor(v)));
                const float t = v - static_cast<float>(i);
                const float pointerAngle = marks[i] + (marks[i + 1] - marks[i]) * t;
                rotation = degreesToRadians(pointerAngle + 90.0f);
            }
            else if (name.startsWith("TIME_CONSTANT"))
            {
                // Six actual engraved positions 1..6; the artwork pointer starts at -60 degrees.
                static constexpr float positions[] = { 200.0f, 230.0f, 270.0f, 300.0f, 330.0f, 355.0f };
                const int index = jlimit(0, 5, roundToInt(slider.getValue()));
                rotation = degreesToRadians(positions[index] + 60.0f);
            }
            else if (name.startsWith("DC_THRESHOLD"))
            {
                static constexpr float marks[] = { 135.0f, 150.0f, 165.0f, 195.0f, 225.0f, 270.0f,
                                                    300.0f, 330.0f, 360.0f, 390.0f, 420.0f };
                const float v = jlimit(0.0f, 10.0f, static_cast<float>(slider.getValue()));
                const int i = jlimit(0, 9, static_cast<int>(std::floor(v)));
                const float t = v - static_cast<float>(i);
                rotation = degreesToRadians(marks[i] + (marks[i + 1] - marks[i]) * t + 90.0f);
            }
            else if (name.startsWith("SC_FILTER"))
            {
                // Artwork is a rotary control; 0 Hz is detector bypass, then
                // the useful 20..300 Hz range is logarithmic.
                const float hz = jlimit(0.0f, 300.0f, static_cast<float>(slider.getValue()));
                const float p = hz <= 0.0f ? 0.0f : std::log(hz / 20.0f) / std::log(15.0f);
                rotation = degreesToRadians(-135.0f + 270.0f * jlimit(0.0f, 1.0f, p) + 90.0f);
            }
            else if (name.startsWith("METERING_SELECTOR"))
            {
                // BAL / ZERO / BAL. ZERO is the artwork's unrotated 12 o'clock position.
                static constexpr float positions[] = { 233.0f, 270.0f, 307.0f };
                const int index = jlimit(0, 2, roundToInt(slider.getValue()));
                rotation = degreesToRadians(positions[index] + 90.0f);
            }

            Graphics::ScopedSaveState save(g);
            g.addTransform(AffineTransform::rotation(rotation, x + pivotX, y + pivotY));
            g.drawImage(artwork, Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(w), static_cast<float>(h)));
            return;
        }
    }

    // Remaining controls retain their existing drawing path until their own
    // original PSD layers and indexed switch states are wired.
    const float referenceHeight = name == "MODE_SELECTOR" ? 145.0f
                                : radius < 25.0f ? 38.0f : 120.0f;
    const float fontScale = h / referenceHeight;

    if (name.startsWith("METERING_SELECTOR"))
    {
        const float r = std::min(w, h) * 0.25f;
        g.setColour(Colour(0xff080a0b));
        g.fillEllipse(cx-r-3.0f, cy-r+2.0f, (r+3.0f)*2.0f, (r+3.0f)*2.0f);
        ColourGradient shell(Colour(0xff4b5051), cx-r, cy-r, Colour(0xff080a0b), cx+r, cy+r, false);
        g.setGradientFill(shell);
        g.fillEllipse(cx-r, cy-r, r*2.0f, r*2.0f);
        g.setColour(Colour(0xffece8dc));
        g.drawEllipse(cx-r, cy-r, r*2.0f, r*2.0f, 1.2f);
        const int selected = jlimit(0, 2, roundToInt(proportion * 2.0f));
        const float selectedAngle = degreesToRadians(210.0f + selected * 60.0f);
        g.setColour(Colour(0xffe0ddd2));
        g.drawLine(cx, cy, cx + std::cos(selectedAngle)*r*0.72f,
                   cy + std::sin(selectedAngle)*r*0.72f, 4.0f);
        return;
    }

    if (name == "MODE_SELECTOR")
    {
        const float r = std::min(w, h) * 0.22f;
        g.setColour(Colour(0xff080a0b));
        g.fillEllipse(cx-r-4.0f, cy-r+3.0f, (r+4.0f)*2.0f, (r+4.0f)*2.0f);
        ColourGradient base(Colour(0xff4b5051), cx-r, cy-r, Colour(0xff080a0b), cx+r, cy+r, false);
        g.setGradientFill(base);
        g.fillEllipse(cx-r, cy-r, r*2.0f, r*2.0f);
        g.setColour(Colour(0xffece8dc));
        g.drawEllipse(cx-r, cy-r, r*2.0f, r*2.0f, 1.2f);
        const float a = degreesToRadians(225.0f + (proportion >= 0.5f ? 90.0f : 0.0f));
        g.setColour(Colour(0xffd9d5c9));
        g.drawLine(cx, cy, cx + std::cos(a)*r*1.25f, cy + std::sin(a)*r*1.25f, 5.0f);
        return;
    }

    if (radius < 25.0f)
    {
        g.setColour(Colour(0x99000000));
        g.fillEllipse(cx-radius-1.5f, cy-radius+1.5f, (radius+1.5f)*2.0f, (radius+1.5f)*2.0f);
        ColourGradient screw(Colour(0xffd7d4ca), cx-radius, cy-radius,
                             Colour(0xff34393a), cx+radius, cy+radius, false);
        g.setGradientFill(screw);
        g.fillEllipse(cx-radius, cy-radius, radius*2.0f, radius*2.0f);
        g.setColour(Colour(0xfff0ede2));
        g.drawEllipse(cx-radius, cy-radius, radius*2.0f, radius*2.0f, 1.0f);
        g.setColour(Colour(0xff202527));
        g.drawLine(cx-std::cos(angle)*radius*0.62f, cy-std::sin(angle)*radius*0.62f,
                   cx+std::cos(angle)*radius*0.62f, cy+std::sin(angle)*radius*0.62f, 2.8f);
        return;
    }

    g.setColour(Colour(0xff111416));
    g.drawLine(cx, cy, cx + std::cos(angle)*radius*0.76f,
               cy + std::sin(angle)*radius*0.76f, 4.0f);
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
    auto bounds = getLocalBounds().toFloat().reduced(1.0f);

    // Rebuild each meter from the original PSD layers: recessed dial, original
    // scale artwork, live needle, then the transparent front bezel.
    const auto suffix = leftChannel ? String("L") : String("R");
    const auto fondo = loadFairchildArtwork("vu/FONDO_VU/fondo_vu_" + suffix + ".png");
    const auto dial = loadFairchildArtwork("vu/DIBUJO_VU_" + suffix + "__GROUP.png");
    const auto cover = loadFairchildArtwork("vu/TAPA_vU/tapa_Vu_" + suffix + ".png");

    if (fondo.isValid() && dial.isValid() && cover.isValid())
    {
        constexpr float housingWidth = 602.0f;
        constexpr float housingHeight = 627.0f;
        const int housingX = 196;
        const int housingY = leftChannel ? 124 : 942;
        const int fondoX = leftChannel ? 311 : 262;
        const int fondoY = leftChannel ? 247 : 1065;
        const int dialX = 320;
        const int dialY = leftChannel ? 303 : 1122;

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

        // The PSD scale runs from -20 dB at the far left to +3 dB in red
        // at the far right. At zero gain reduction the needle rests exactly
        // at the beginning of the red +1 segment, then travels left as GR rises.
        // Coordinates are taken from the original artwork's red scale and
        // the lower-right end of the supplied needle layer (the mechanical pivot).
        const float pivotSourceX = leftChannel ? 481.0f : 482.0f;
        const float pivotSourceY = leftChannel ? 523.0f : 1343.0f;
        const float restTipSourceX = 551.0f;
        const float restTipSourceY = leftChannel ? 332.0f : 1141.0f;
        const float maxTipSourceX = 320.0f;
        const float maxTipSourceY = leftChannel ? 391.0f : 1210.0f;

        const Point<float> pivot(originX + (pivotSourceX - housingX) * scale,
                                 originY + (pivotSourceY - housingY) * scale);
        const Point<float> restTip(originX + (restTipSourceX - housingX) * scale,
                                   originY + (restTipSourceY - housingY) * scale);
        const Point<float> maxTip(originX + (maxTipSourceX - housingX) * scale,
                                  originY + (maxTipSourceY - housingY) * scale);

        const float grDb = jlimit(0.0f, 20.0f, gainReduction.load(std::memory_order_relaxed));
        const float restAngle = std::atan2(restTip.y - pivot.y, restTip.x - pivot.x);
        const float maxAngle = std::atan2(maxTip.y - pivot.y, maxTip.x - pivot.x);

        // Follow the printed non-linear scale instead of sweeping linearly:
        // 0 GR -> +1/red start; 1 -> 0; 2 -> -1; 3 -> -2; 4 -> -3;
        // 5 -> -5; 7 -> -7; 10 -> -10; 20 -> -20.
        static constexpr float grMarks[] = { 0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 7.0f, 10.0f, 20.0f };
        static constexpr float angleMarksDeg[] = { -69.8725f, -71.8f, -79.3f, -84.1f,
                                                    -93.1f, -105.9f, -116.3f, -133.5f, -140.7f };
        const float angleOffset = restAngle - degreesToRadians(angleMarksDeg[0]);
        float angle = restAngle;
        for (int i = 0; i < 8; ++i)
        {
            if (grDb <= grMarks[i + 1])
            {
                const float segment = (grDb - grMarks[i]) / (grMarks[i + 1] - grMarks[i]);
                const float a0 = degreesToRadians(angleMarksDeg[i]) + angleOffset;
                const float a1 = degreesToRadians(angleMarksDeg[i + 1]) + angleOffset;
                angle = a0 + (a1 - a0) * segment;
                break;
            }
        }
        if (grDb >= 20.0f)
            angle = maxAngle;

        const float restRadius = pivot.getDistanceFrom(restTip);
        const float maxRadius = pivot.getDistanceFrom(maxTip);
        const float angularSpan = maxAngle - restAngle;
        const float amount = std::abs(angularSpan) > 0.0001f
                           ? jlimit(0.0f, 1.0f, (angle - restAngle) / angularSpan)
                           : 0.0f;
        const float needleLength = restRadius + (maxRadius - restRadius) * amount;
        const Point<float> tip(pivot.x + std::cos(angle) * needleLength,
                               pivot.y + std::sin(angle) * needleLength);
        const Point<float> axis = tip - pivot;
        const Point<float> normal(-axis.y, axis.x);
        const float normalLength = std::max(0.001f, normal.getDistanceFromOrigin());
        const Point<float> unitNormal(normal.x / normalLength, normal.y / normalLength);
        const float halfWidth = std::max(0.65f, 2.0f * scale);

        Path needleShape;
        needleShape.startNewSubPath(tip);
        needleShape.lineTo(pivot + unitNormal * halfWidth);
        needleShape.lineTo(pivot - unitNormal * halfWidth);
        needleShape.closeSubPath();

        g.setColour(Colour(0x88000000));
        g.strokePath(needleShape, PathStrokeType(std::max(1.0f, 2.0f * scale)));
        g.setColour(Colour(0xff171311));
        g.fillPath(needleShape);
        g.setColour(Colour(0xffb7a58b));
        g.drawLine(pivot.x + unitNormal.x * halfWidth * 0.35f,
                   pivot.y + unitNormal.y * halfWidth * 0.35f,
                   tip.x, tip.y, std::max(0.45f, 0.7f * scale));

        const float hubRadius = std::max(2.1f, 5.0f * scale);
        g.setColour(Colour(0xff171311));
        g.fillEllipse(pivot.x - hubRadius, pivot.y - hubRadius,
                      hubRadius * 2.0f, hubRadius * 2.0f);
        g.setColour(Colour(0xffc7b99f));
        g.drawEllipse(pivot.x - hubRadius, pivot.y - hubRadius,
                      hubRadius * 2.0f, hubRadius * 2.0f, std::max(0.6f, scale));
        g.setColour(Colour(0xff5d5143));
        g.fillEllipse(pivot.x - hubRadius * 0.32f, pivot.y - hubRadius * 0.32f,
                      hubRadius * 0.64f, hubRadius * 0.64f);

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
    setupDial(dcThresholdL, 0, 10, 0.01, 5); dcThresholdL.setName("DC_THRESHOLD_L");
    setupDial(scFilterL, 0, 300, 1, 0); scFilterL.setName("SC_FILTER_L");
    setupDial(dcThresholdR, 0, 10, 0.01, 5); dcThresholdR.setName("DC_THRESHOLD_R");
    setupDial(scFilterR, 0, 300, 1, 0); scFilterR.setName("SC_FILTER_R");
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
        dcThresholdR.setEnabled(!linked);
        scFilterR.setEnabled(!linked);

        if (linked)
        {
            syncingLinkedControls = true;
            inputGainR.setValue(inputGainL.getValue(), sendNotificationSync);
            thresholdR.setValue(thresholdL.getValue(), sendNotificationSync);
            timeConstantR.setValue(timeConstantL.getValue(), sendNotificationSync);
            syncingLinkedControls = false;
        }
    };
    linkButton.onClick = [applyLinkState, this]
    {
        applyLinkState();
        lastAppliedLinkState = linkButton.getToggleState();
    };

    // DC threshold and sidechain filter are now real rotary controls,
    // drawn with the supplied PSD artwork and attached to DSP parameters.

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
    linkPair(dcThresholdL, dcThresholdR);
    linkPair(scFilterL, scFilterR);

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
    dcThresholdLAttachment = std::make_unique<SliderAttachment>(state, "dcThrL", dcThresholdL);
    scFilterLAttachment = std::make_unique<SliderAttachment>(state, "scFiltL", scFilterL);
    dcThresholdRAttachment = std::make_unique<SliderAttachment>(state, "dcThrR", dcThresholdR);
    scFilterRAttachment = std::make_unique<SliderAttachment>(state, "scFiltR", scFilterR);
    modeAttachment = std::make_unique<SliderAttachment>(state, "mode", modeSelector);
    powerAttachment = std::make_unique<ButtonAttachment>(state, "power", powerButton);
    linkAttachment = std::make_unique<ButtonAttachment>(state, "linkLR", linkButton);

    // Restore the linked channel relationship when an editor is reopened with LINK enabled.
    const bool linkedAtOpen = linkButton.getToggleState();
    lastAppliedLinkState = linkedAtOpen;
    inputGainR.setEnabled(!linkedAtOpen);
    thresholdR.setEnabled(!linkedAtOpen);
    timeConstantR.setEnabled(!linkedAtOpen);
    dcThresholdR.setEnabled(!linkedAtOpen);
    scFilterR.setEnabled(!linkedAtOpen);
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
    for (auto* s : { &meterSelL, &balanceTrimL, &zeroTrimL, &inputGainL, &thresholdL, &timeConstantL, &dcThresholdL, &scFilterL,
                     &meterSelR, &balanceTrimR, &zeroTrimR, &inputGainR, &thresholdR, &timeConstantR, &dcThresholdR, &scFilterR, &modeSelector })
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
        g.drawImage(background, getLocalBounds().toFloat());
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
    place(dcThresholdL, 2091*k, 177*k, 273*k, 320*k);
    place(dcThresholdR, 2091*k, 995*k, 273*k, 318*k);
    place(scFilterL, 2290*k, 394*k, 284*k, 296*k);
    place(scFilterR, 2299*k, 1215*k, 280*k, 299*k);
    place(modeSelector, 2413*k, 707*k, 294*k, 287*k);
    // LINK L/R is an independent utility control. Keep the original two-position
    // LEFT-RIGHT / LAT-VERT selector intact and expose LINK beside it.
    place(linkButton, 2700*k, 880*k, 280*k, 120*k);
    linkButton.setVisible(true);
}

void Fairchild670Editor::timerCallback()
{
    // Keep the UI state coherent when LINK is changed by host automation or
    // restored from a project while the editor remains open.
    const bool linked = linkButton.getToggleState();
    if (linked != lastAppliedLinkState)
    {
        lastAppliedLinkState = linked;
        inputGainR.setEnabled(!linked);
        thresholdR.setEnabled(!linked);
        timeConstantR.setEnabled(!linked);
        dcThresholdR.setEnabled(!linked);
        scFilterR.setEnabled(!linked);
        if (linked)
        {
            syncingLinkedControls = true;
            inputGainR.setValue(inputGainL.getValue(), sendNotificationSync);
            thresholdR.setValue(thresholdL.getValue(), sendNotificationSync);
            timeConstantR.setValue(timeConstantL.getValue(), sendNotificationSync);
            dcThresholdR.setValue(dcThresholdL.getValue(), sendNotificationSync);
            scFilterR.setValue(scFilterL.getValue(), sendNotificationSync);
            syncingLinkedControls = false;
        }
    }
    processor.updateMeterReadings();
    const int leftMode = roundToInt(processor.apvts.getRawParameterValue("meterL")->load());
    const int rightMode = roundToInt(processor.apvts.getRawParameterValue("meterR")->load());
    meterLeft.setSelector(leftMode);
    meterRight.setSelector(rightMode);
}

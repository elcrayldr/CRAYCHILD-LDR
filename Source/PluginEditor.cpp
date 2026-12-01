#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

using namespace juce;

void Fairchild670Editor::HardwareLookAndFeel::drawRotarySlider(Graphics& g, int x, int y, int w, int h,
                                                               float proportion, float start, float end, Slider& slider)
{
    const float cx = x + w * 0.5f, cy = y + h * 0.48f;
    const float radius = std::min(w, h) * 0.36f;
    const float angle = start + proportion * (end - start);

    // The original BAL / ZERO / BAL selector is a three-position rotary switch,
    // visually distinct from the continuously variable audio controls.
    if (slider.getName() == "METERING_SELECTOR")
    {
        const float r = std::min(w, h) * 0.25f;
        const float sx = x + w * 0.5f, sy = y + h * 0.43f;
        g.setColour(Colour(0xff080a0b));
        g.fillEllipse(sx - r - 3.0f, sy - r + 2.0f, (r + 3.0f) * 2.0f, (r + 3.0f) * 2.0f);
        ColourGradient shell(Colour(0xffc7c5ba), sx-r, sy-r, Colour(0xff343a3b), sx+r, sy+r, false);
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
            g.drawText(i==1 ? "ZERO" : "BAL",
                       Rectangle<int>(roundToInt(tx-21), roundToInt(ty-6), 42, 12),
                       Justification::centred, false);
        }
        const int selectedPosition = jlimit(0, 2, roundToInt(proportion * 2.0f));
        const float selected = MathConstants<float>::pi * (7.0f / 6.0f + selectedPosition / 3.0f);
        g.setColour(Colour(0xff171b1d));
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
        ColourGradient base(Colour(0xffc7c5ba), sx-r, sy-r, Colour(0xff343a3b), sx+r, sy+r, false);
        g.setGradientFill(base);
        g.fillEllipse(sx-r, sy-r, r*2.0f, r*2.0f);
        g.setColour(Colour(0xffece8dc));
        g.drawEllipse(sx-r, sy-r, r*2.0f, r*2.0f, 1.2f);
        const float a = MathConstants<float>::pi * (5.0f / 4.0f + (proportion >= 0.5f ? 1.0f/2.0f : 0.0f));
        g.setColour(Colour(0xff171b1d));
        g.drawLine(sx, sy, sx + std::cos(a)*r*1.25f, sy + std::sin(a)*r*1.25f, 5.0f);
        g.setColour(Colour(0xffd8d5ca));
        g.fillEllipse(sx + std::cos(a)*r*1.25f - 5.0f, sy + std::sin(a)*r*1.25f - 5.0f, 10.0f, 10.0f);
        g.setColour(Colour(0xffded9cb));
        g.setFont(Font(9.0f, Font::bold));
        g.drawFittedText("L / R", x+3, y+h-20, w/2-4, 14, Justification::centred, 1);
        g.drawFittedText("LAT / VERT", x+w/2, y+h-20, w/2-3, 14, Justification::centred, 1);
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

    ColourGradient body(Colour(0xffd5d4cb), cx - radius, cy - radius,
                        Colour(0xff292d30), cx + radius, cy + radius, false);
    body.addColour(0.48, Colour(0xff777b7b));
    g.setGradientFill(body);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    g.setColour(Colour(0xffe6e3d8));
    g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.4f);
    g.setColour(Colour(0xff16191b));
    g.drawEllipse(cx - radius + 4.0f, cy - radius + 4.0f, (radius - 4.0f) * 2.0f, (radius - 4.0f) * 2.0f, 1.0f);

    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (end - start) * (float(i) / 10.0f);
        const float r1 = radius + 5.0f, r2 = radius + (i % 5 == 0 ? 13.0f : 9.0f);
        g.setColour(i % 5 == 0 ? Colour(0xffe0d9c8) : Colour(0xff8e918f));
        g.drawLine(cx + std::cos(a) * r1, cy + std::sin(a) * r1,
                   cx + std::cos(a) * r2, cy + std::sin(a) * r2, i % 5 == 0 ? 1.8f : 1.0f);
    }

    // Engraved scale values around the original hardware-style controls.
    const bool isTime = slider.getName().startsWith("TIME_CONSTANT");
    const bool isThreshold = slider.getName().startsWith("THRESHOLD");
    const int labels = (isTime || isThreshold) ? 6 : 5;
    g.setColour(Colour(0xffd9d4c8));
    g.setFont(Font(8.5f, Font::bold));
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
    auto r = b.getLocalBounds().toFloat().reduced(2.0f);
    g.setColour(Colour(0xff07090a));
    g.fillRoundedRectangle(r.translated(0.0f, 2.0f), 4.0f);
    ColourGradient plate(Colour(0xff4b5051), r.getX(), r.getY(),
                         Colour(0xff171b1c), r.getX(), r.getBottom(), false);
    g.setGradientFill(plate);
    g.fillRoundedRectangle(r, 4.0f);
    g.setColour(highlighted ? Colour(0xffd7c6a0) : Colour(0xff777d7b));
    g.drawRoundedRectangle(r, 4.0f, 1.0f);

    const bool on = b.getToggleState();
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
    g.setFont(Font(11.0f, Font::bold));
    g.drawText("POWER", Rectangle<int>((int)r.getX() + 43, (int)r.getY() + 3,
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
    auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    g.setColour(Colour(0xff050607));
    g.fillRoundedRectangle(bounds.translated(0.0f, 3.0f), 5.0f);

    ColourGradient housing(Colour(0xff4a4e4e), bounds.getX(), bounds.getY(),
                           Colour(0xff090b0c), bounds.getRight(), bounds.getBottom(), false);
    g.setGradientFill(housing);
    g.fillRoundedRectangle(bounds, 5.0f);
    g.setColour(Colour(0xffb7b4a9));
    g.drawRoundedRectangle(bounds, 5.0f, 1.4f);

    // Original-style cream meter face, black scale and mechanical needle.
    auto face = bounds.reduced(10.0f, 9.0f);
    ColourGradient paper(Colour(0xfffff1cf), face.getX(), face.getY(),
                         Colour(0xffcbbd9e), face.getRight(), face.getBottom(), false);
    g.setGradientFill(paper);
    g.fillRoundedRectangle(face, 2.0f);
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
    }

    const float raw = value.load(std::memory_order_relaxed);
    const float t = selector == 1 ? jlimit(0.0f, 1.0f, 0.5f + raw * 0.5f)
                                  : jlimit(0.0f, 1.0f, raw);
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
    g.setFont(Font(7.5f, Font::bold));
    g.drawFittedText("CRAY LDR",
                     Rectangle<int>((int)face.getX() + 4, (int)face.getY() + 4,
                                    (int)face.getWidth() - 8, 11),
                     Justification::centred, 1);
    g.setColour(Colour(0xff29251e));
    g.setFont(Font(8.0f, Font::bold));
    const String meterLabel = selector == 1 ? "ZERO NULL"
                              : (selector == 0 ? "BANK A CURRENT" : "BANK B CURRENT");
    g.drawFittedText(meterLabel,
                     Rectangle<int>((int)face.getX() + 4, (int)face.getBottom() - 17,
                                    (int)face.getWidth() - 8, 11),
                     Justification::centred, 1);
}

Fairchild670Editor::Fairchild670Editor(Fairchild670Processor& p)
    : AudioProcessorEditor(&p), processor(p), meterLeft(p.meterL), meterRight(p.meterR)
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
    meterSelL.setName("METERING_SELECTOR");
    setupDial(balanceTrimL, -50, 50, 0.1, 0);
    setupDial(zeroTrimL, -1, 1, 0.001, 0);
    setupDial(inputGainL, 0, 20, 1, 13); inputGainL.setName("INPUT_GAIN_L");
    setupDial(thresholdL, 0, 10, 0.01, 10); thresholdL.setName("THRESHOLD_L");
    setupDial(timeConstantL, 0, 5, 1, 2); timeConstantL.setName("TIME_CONSTANT_L");

    setupDial(meterSelR, 0, 2, 1, 1);
    meterSelR.setName("METERING_SELECTOR");
    setupDial(balanceTrimR, -50, 50, 0.1, 0);
    setupDial(zeroTrimR, -1, 1, 0.001, 0);
    setupDial(inputGainR, 0, 20, 1, 13); inputGainR.setName("INPUT_GAIN_R");
    setupDial(thresholdR, 0, 10, 0.01, 10); thresholdR.setName("THRESHOLD_R");
    setupDial(timeConstantR, 0, 5, 1, 2); timeConstantR.setName("TIME_CONSTANT_R");
    setupDial(modeSelector, 0, 1, 1, 0); modeSelector.setName("MODE_SELECTOR");

    powerButton.setLookAndFeel(&hardwareLook);
    powerButton.setClickingTogglesState(true);
    addAndMakeVisible(powerButton);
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

    startTimerHz(30);
}

Fairchild670Editor::~Fairchild670Editor()
{
    stopTimer();
    for (auto* s : { &meterSelL, &balanceTrimL, &zeroTrimL, &inputGainL, &thresholdL, &timeConstantL,
                     &meterSelR, &balanceTrimR, &zeroTrimR, &inputGainR, &thresholdR, &timeConstantR, &modeSelector })
        s->setLookAndFeel(nullptr);
    powerButton.setLookAndFeel(nullptr);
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

String Fairchild670Editor::meterModeText(int v) const
{
    return v == 0 ? "BAL A" : (v == 1 ? "ZERO" : "BAL B");
}

String Fairchild670Editor::channelValueText(const Slider& gain, const Slider& threshold,
                                            const Slider& time, const Slider& meter) const
{
    return "GAIN STEP " + String(roundToInt(gain.getValue()))
         + "    THR " + String(threshold.getValue(), 1)
         + "    TC " + String(roundToInt(time.getValue()) + 1)
         + "    METER " + meterModeText(roundToInt(meter.getValue()));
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
    ColourGradient face(Colour(0xff111517), panel.getX(), panel.getY(),
                        Colour(0xff303638), panel.getRight(), panel.getBottom(), false);
    face.addColour(0.5, Colour(0xff1d2224));
    g.setGradientFill(face);
    g.fillRoundedRectangle(panel, 7.0f * std::min(sx, sy));
    g.setColour(Colour(0xff050708));
    g.drawRoundedRectangle(panel, 7.0f * std::min(sx, sy), 2.0f);

    // Fine brushed-metal highlights, deliberately restrained.
    g.setColour(Colour(0x16ffffff));
    for (int x = 26; x < 1170; x += 7)
        g.drawVerticalLine(roundToInt(x * sx), roundToInt(22 * sy), roundToInt(616 * sy));

    g.setColour(Colour(0xffd8d5ca));
    g.setFont(Font(25.0f * sy, Font::bold));
    g.drawFittedText("CRAY LDR", roundToInt(440*sx), roundToInt(27*sy), roundToInt(300*sx), roundToInt(34*sy),
                     Justification::centred, 1);
    g.setColour(Colour(0xffb8b8af));
    g.setFont(Font(11.0f * sy, Font::bold));
    g.drawFittedText("FAIRCHILD 670  /  STEREO LIMITING AMPLIFIER",
                     roundToInt(360*sx), roundToInt(61*sy), roundToInt(460*sx), roundToInt(20*sy),
                     Justification::centred, 1);

    g.setColour(Colour(0xffb7b6ac));
    g.setFont(Font(13.0f * sy, Font::bold));
    g.drawFittedText("LEFT-LAT", roundToInt(260*sx), roundToInt(113*sy), roundToInt(600*sx), roundToInt(20*sy),
                     Justification::centredLeft, 1);
    g.drawFittedText("RIGHT-VERT", roundToInt(260*sx), roundToInt(337*sy), roundToInt(600*sx), roundToInt(20*sy),
                     Justification::centredLeft, 1);
    g.setColour(Colour(0xff656d6e));
    g.drawHorizontalLine(roundToInt(132*sy), roundToInt(250*sx), roundToInt(875*sx));
    g.drawHorizontalLine(roundToInt(356*sy), roundToInt(250*sx), roundToInt(875*sx));

    auto label = [&g, sx, sy](int x, int titleY, int valueY, const String& title, const String& value)
    {
        g.setColour(Colour(0xffd6d2c5));
        g.setFont(Font(8.5f * sy, Font::bold));
        g.drawFittedText(title, roundToInt(x*sx), roundToInt(titleY*sy), roundToInt(135*sx), roundToInt(14*sy),
                         Justification::centred, 1);
        g.setColour(Colour(0xff9fa39f));
        g.setFont(Font(9.0f * sy));
        g.drawFittedText(value, roundToInt(x*sx), roundToInt(valueY*sy), roundToInt(135*sx), roundToInt(15*sy),
                         Justification::centred, 1);
    };

    g.setColour(Colour(0xffd6d2c5));
    g.setFont(Font(9.5f * sy, Font::bold));
    g.drawFittedText("LEFT-LAT METERING", roundToInt(255*sx), roundToInt(130*sy), roundToInt(135*sx), roundToInt(14*sy), Justification::centred, 1);
    g.setColour(Colour(0xffaeb2ac));
    g.setFont(Font(8.5f * sy));
    g.drawFittedText(meterModeText(roundToInt(meterSelL.getValue())), roundToInt(255*sx), roundToInt(235*sy), roundToInt(135*sx), roundToInt(12*sy), Justification::centred, 1);
    g.setColour(Colour(0xffd6d2c5));
    g.setFont(Font(8.0f * sy, Font::bold));
    g.drawFittedText("BAL", roundToInt(265*sx), roundToInt(285*sy), roundToInt(50*sx), roundToInt(12*sy), Justification::centred, 1);
    g.drawFittedText("ZERO", roundToInt(327*sx), roundToInt(285*sy), roundToInt(50*sx), roundToInt(12*sy), Justification::centred, 1);
    label(405, 130, 270, "LEFT CHANNEL INPUT GAIN", "STEP " + String(roundToInt(inputGainL.getValue())));
    label(555, 130, 270, "LEFT-LAT THRESHOLD", String(thresholdL.getValue(), 1));
    label(705, 130, 270, "LEFT-LAT TIME CONSTANT", String(roundToInt(timeConstantL.getValue()) + 1));

    g.setColour(Colour(0xffd6d2c5));
    g.setFont(Font(9.5f * sy, Font::bold));
    g.drawFittedText("RIGHT-VERT METERING", roundToInt(255*sx), roundToInt(352*sy), roundToInt(135*sx), roundToInt(14*sy), Justification::centred, 1);
    g.setColour(Colour(0xffaeb2ac));
    g.setFont(Font(8.5f * sy));
    g.drawFittedText(meterModeText(roundToInt(meterSelR.getValue())), roundToInt(255*sx), roundToInt(457*sy), roundToInt(135*sx), roundToInt(12*sy), Justification::centred, 1);
    g.setColour(Colour(0xffd6d2c5));
    g.setFont(Font(8.0f * sy, Font::bold));
    g.drawFittedText("BAL", roundToInt(265*sx), roundToInt(507*sy), roundToInt(50*sx), roundToInt(12*sy), Justification::centred, 1);
    g.drawFittedText("ZERO", roundToInt(327*sx), roundToInt(507*sy), roundToInt(50*sx), roundToInt(12*sy), Justification::centred, 1);
    label(405, 352, 492, "RIGHT CHANNEL INPUT GAIN", "STEP " + String(roundToInt(inputGainR.getValue())));
    label(555, 352, 492, "RIGHT-VERT THRESHOLD", String(thresholdR.getValue(), 1));
    label(705, 352, 492, "RIGHT-VERT TIME CONSTANT", String(roundToInt(timeConstantR.getValue()) + 1));

    g.setColour(Colour(0xffd7d2c5));
    g.setFont(Font(10.5f * sy, Font::bold));
    g.drawFittedText("MODE SELECTOR", roundToInt(935*sx), roundToInt(230*sy), roundToInt(165*sx), roundToInt(18*sy),
                     Justification::centred, 1);
    g.setColour(Colour(0xffaeb2ac));
    g.setFont(Font(9.5f * sy));
    g.drawFittedText(modeSelector.getValue() < 0.5 ? "CHANNEL A - B" : "LATERAL - VERTICAL",
                     roundToInt(935*sx), roundToInt(405*sy), roundToInt(165*sx), roundToInt(18*sy),
                     Justification::centred, 1);

    g.setColour(Colour(0xff8e918a));
    g.setFont(Font(8.5f * sy));
    g.drawFittedText("DC THRESHOLD IS AN INTERNAL SERVICE ADJUSTMENT  /  BALANCE + ZERO ARE FRONT TRIMS",
                     roundToInt(335*sx), roundToInt(588*sy), roundToInt(540*sx), roundToInt(14*sy),
                     Justification::centred, 1);
    g.setColour(Colour(0xff777d7c));
    g.drawFittedText("CRAY LDR  •  ANALOG MODEL  •  BUILD 0.1",
                     roundToInt(900*sx), roundToInt(588*sy), roundToInt(240*sx), roundToInt(14*sy),
                     Justification::centredRight, 1);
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

    place(powerButton, 48, 47, 125, 38);
    place(meterLeft, 42, 137, 190, 160);
    place(meterRight, 42, 362, 190, 160);

    place(meterSelL, 255, 145, 135, 88);
    place(balanceTrimL, 265, 247, 50, 38);
    place(zeroTrimL, 327, 247, 50, 38);
    place(inputGainL, 405, 145, 135, 120);
    place(thresholdL, 555, 145, 135, 120);
    place(timeConstantL, 705, 145, 135, 120);

    place(meterSelR, 255, 367, 135, 88);
    place(balanceTrimR, 265, 469, 50, 38);
    place(zeroTrimR, 327, 469, 50, 38);
    place(inputGainR, 405, 367, 135, 120);
    place(thresholdR, 555, 367, 135, 120);
    place(timeConstantR, 705, 367, 135, 120);

    place(modeSelector, 950, 250, 145, 145);
}

void Fairchild670Editor::timerCallback()
{
    processor.updateMeterReadings();
    const int leftMode = roundToInt(processor.apvts.getRawParameterValue("meterL")->load());
    const int rightMode = roundToInt(processor.apvts.getRawParameterValue("meterR")->load());
    meterLeft.setSelector(leftMode);
    meterRight.setSelector(rightMode);
    repaint();
}

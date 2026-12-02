#pragma once

#include <array>

namespace f670::reference
{

// Reference-only manufacturer data for the Triad HS-52 output transformer.
// This header is not a transformer implementation and is not wired into the
// active plug-in DSP. Values are from Triad's 2024 HS-52 datasheet.
struct TriadHs52
{
    static constexpr double primaryImpedanceCentreTappedOhms = 20000.0;
    static constexpr double primaryImpedanceParallelOhms = 5000.0;
    static constexpr double secondary600Ohms = 600.0;
    static constexpr double secondary250Ohms = 250.0;
    static constexpr double secondary150Ohms = 150.0;
    static constexpr double secondary62_5Ohms = 62.5;
    static constexpr double overallTurnsRatio = 5.6;
    static constexpr double minimumPrimaryInductanceH = 360.0; // 1 V, 60 Hz, terminals 1-4 with 2+3 shorted

    static constexpr std::array<double, 2> primarySectionDcrOhms { 410.0, 615.0 }; // terminals 1-2, 3-4
    static constexpr std::array<double, 4> secondarySectionDcrOhms { 3.23, 5.82, 7.37, 4.50 }; // 5-6, 6-7, 8-9, 9-10

    static constexpr double primarySeriesDcrOhms =
        primarySectionDcrOhms[0] + primarySectionDcrOhms[1];
    static constexpr double secondary600SeriesDcrOhms =
        secondarySectionDcrOhms[0] + secondarySectionDcrOhms[1]
        + secondarySectionDcrOhms[2] + secondarySectionDcrOhms[3];

    // Ideal reflected load from the published turns ratio. The datasheet's
    // nominal impedance label is 20 kOhm; the turns-ratio result is 18.816 kOhm.
    static constexpr double reflected600LoadOhms =
        secondary600Ohms * overallTurnsRatio * overallTurnsRatio;

    static constexpr double gainAt1kHzRs20kRl600Db = -15.6;
    static constexpr double responseAt20HzRelativeTo1kHzDb = -1.35;
    static constexpr double responseAt20kHzRelativeTo1kHzDb = 0.0;
    static constexpr double phaseAt20HzDegrees = 8.3;
    static constexpr double phaseAt20kHzDegrees = 0.06;
    static constexpr double cmrrAt60HzDb = 86.4;
    static constexpr double cmrrAt1kHzDb = 85.6;
    static constexpr double minimumInputAt20HzFor2PercentThdDbu = 20.0; // published as > +20 dBu

    // Triad identifies this part for push-pull plates to universal line and
    // specifies balanced centre taps for the 600/250-ohm secondary connections.
    static constexpr bool pushPullPlateApplication = true;
    static constexpr bool balanced600And250OhmSecondary = true;
};

} // namespace f670::reference

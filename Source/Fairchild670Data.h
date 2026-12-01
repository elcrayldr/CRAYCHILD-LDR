#pragma once
// Values below come ONLY from the December 1959 manual / schematic (page 14 scan).
// Anything not documented is marked UNKNOWN and must not be filled with guesses.
namespace f670
{
    // Manual p.4 (DOCUMENTED)
    constexpr double kAttackMs[6]  = { 0.2, 0.2, 0.4, 0.4, 0.4, 0.2 };
    // Release from 10 dB limiting, positions 1-4 fixed (DOCUMENTED).
    // Positions 5 and 6 are program-dependent: NOT a fixed time (see docs/07).
    constexpr double kReleaseFixedSec[4] = { 0.3, 0.8, 2.0, 5.0 };

    // S102 timing network, left channel (DOCUMENTED, schematic crop).
    // How the decks combine per position is INFERRED and not yet modeled.
    struct TimingParts { double r138, r139, r140, r141, r137; double c109_uF, c110_uF, c111_uF, c112_uF, c113_uF; };
    constexpr TimingParts kTimingL { 470e3, 100e3, 100e3, 68e3, 220e3, 2.0, 8.0, 4.0, 20.0, 2.0 };

    // Controls (DOCUMENTED text): input gain 1 dB/step; direction and step count of
    // the physical attenuator are UNRESOLVED (photo dial shows 0..20).
    constexpr int    kInputGainSteps = 21;   // PROVISIONAL, from dial markings only
    constexpr double kInputGainStepDb = 1.0; // DOCUMENTED
    constexpr int    kInputGainDefaultStep = 13; // net unity: 7 dB stage gain - 7 dB attenuation (manual says ~10 dB: see docs/13 item 21)

    // Specs (DOCUMENTED): 600 ohm in/out, gain 7 dB unlimited, clip +27 dBm.
    constexpr double kClipDbm = 27.0;
}

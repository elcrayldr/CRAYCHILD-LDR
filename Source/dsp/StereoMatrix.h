#pragma once
// V/L matrix pair (S301 position 2). STATUS: INFERRED from period practice and the manual's text.
// Documented: input matrix splits L/R into lateral+vertical; upper channel = lateral, lower = vertical;
// output matrix recombines to L/R; unity gain without limiting (manual p.2, p.9).
// Period logic: lateral = L+R (in-phase), vertical = L-R (out-of-phase) on a stereo groove.
// UNKNOWN: real scaling (-3 dB vs -6 dB), polarity of each winding, and the 40 dB V-L separation mechanism.
// The pair is built as exact inverses so that unlimited gain is unity (documented requirement).
namespace f670 {
struct StereoMatrix {
    double sIn = 0.5;                  // PROVISIONAL scale, not documented
    double lrCrossfeed = 0.001;         // -60 dB channel separation per manual, effective symmetric leakage
    double vlCrossfeed = 0.01;          // -40 dB channel separation per manual, effective symmetric leakage
    double sOut() const { return 1.0 / (2.0 * sIn); }
    void encode(double l, double r, double& lat, double& vert) const { lat = (l + r) * sIn; vert = (l - r) * sIn; }
    void decode(double lat, double vert, double& l, double& r) const { l = (lat + vert) * sOut(); r = (lat - vert) * sOut(); }

    // Effective output leakage matches the manual's published channel separation.
    // This does not claim to reconstruct the individual S301 contact/resistor topology.
    void applySeparation(double& l, double& r, bool verticalLateral) const
    {
        const double c = verticalLateral ? vlCrossfeed : lrCrossfeed;
        const double norm = 1.0 / (1.0 + c);
        const double inL = l, inR = r;
        l = (inL + c * inR) * norm;
        r = (inR + c * inL) * norm;
    }
};
}

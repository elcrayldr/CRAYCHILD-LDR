#pragma once
#include <algorithm>
#include <cmath>

// S102/S202 timing network, left-channel values (DOCUMENTED from schematic).
// Topology is INFERRED: control node (bridge output) loaded by R137||C109 always, plus branches chosen per position:
//  pos1: R141 68k to return; pos2: R138 470k; pos3: C113 2uF; pos4: C113 + C111 4uF;
//  pos5: C113 + (R139 100k + C110 8uF); pos6: (R140 100k + C112 20uF) + (R139 100k + C110 8uF).
// Rsrc (charging source impedance of rectifier/T104/6973) is UNKNOWN: kept as a parameter.
namespace f670 {
class TimingNetwork {
public:
    TimingNetwork() { configure(); }
    double rSrc = 1000.0;  // UNKNOWN, placeholder only for attack shaping
    void setPosition(int pos) { p = std::clamp(pos, 1, 6); configure(); }
    void reset(double v = 0.0) { vc = std::isfinite(v) ? std::max(0.0, v) : 0.0; vb1 = vc; vb2 = vc; directCapCurrent = 0.0; }
    double voltage() const { return vc; }
    int position() const { return p; }
    double effectiveRtOhms() const { return 1.0 / (1.0 / 220e3 + gExtra); }
    double branch1ResistanceOhms() const { return hasB1 ? rB1 : 0.0; }
    double branch1CapacitanceFarads() const { return hasB1 ? cB1 : 0.0; }
    double branch2ResistanceOhms() const { return hasB2 ? rB2 : 0.0; }
    double branch2CapacitanceFarads() const { return hasB2 ? cB2 : 0.0; }

    // vs: open-circuit control voltage the rectifier would reach (>=0). dt in seconds.
    double step(double vs, double dt) {
        if (!std::isfinite(dt) || dt <= 0.0) return vc;
        if (!std::isfinite(vs)) vs = 0.0;
        vs = std::max(0.0, vs);

        const double gl = 1.0 / 220e3 + gExtra;
        const double ctot = cDirect;
        double geffSum = 0.0, num1 = 0.0;
        double a1 = 0.0, a2 = 0.0, g1 = 0.0, g2 = 0.0;
        if (hasB1) { a1 = dt / (cB1 * rB1); g1 = 1.0 / (rB1 * (1.0 + a1)); geffSum += g1; num1 += g1 * vb1; }
        if (hasB2) { a2 = dt / (cB2 * rB2); g2 = 1.0 / (rB2 * (1.0 + a2)); geffSum += g2; num1 += g2 * vb2; }

        const auto solve = [&](double gs) {
            return (ctot / dt * vc + num1 + gs * vs) / (ctot / dt + gl + geffSum + gs);
        };

        double vn = solve(0.0);
        const double sourceR = std::isfinite(rSrc) && rSrc >= 1e-6 ? rSrc : 1e6;
        if (vn < vs) vn = solve(1.0 / sourceR); // ideal one-way charge through rectifier

        if (hasB1) vb1 = (vb1 + a1 * vn) / (1.0 + a1);
        if (hasB2) vb2 = (vb2 + a2 * vn) / (1.0 + a2);
        vc = std::isfinite(vn) ? std::max(0.0, vn) : 0.0;
        return vc;
    }

    // DAFx-12 Fig. 8 current-source form. The sidechain amplifier/bridge supplies Isc
    // directly into CT || RT and the switched series-RC branches. Trapezoidal
    // (bilinear) companion models are used for CT, CU and CV.
    double stepCurrent(double isc, double dt)
    {
        if (!std::isfinite(dt) || dt <= 0.0) return vc;
        if (!std::isfinite(isc)) isc = 0.0;
        isc = std::max(0.0, isc);

        const double oldV = vc;
        const double gT = 2.0 * cDirect / dt;
        double denominator = gT + 1.0 / 220e3 + gExtra;
        double numerator = isc + gT * oldV + directCapCurrent;

        double a1 = 0.0, a2 = 0.0, g1 = 0.0, g2 = 0.0;
        double eq1 = 0.0, eq2 = 0.0;
        if (hasB1)
        {
            a1 = dt / (2.0 * cB1 * rB1);
            g1 = 1.0 / (rB1 * (1.0 + a1));
            eq1 = a1 * oldV + (1.0 - a1) * vb1;
            denominator += g1;
            numerator += g1 * eq1;
        }
        if (hasB2)
        {
            a2 = dt / (2.0 * cB2 * rB2);
            g2 = 1.0 / (rB2 * (1.0 + a2));
            eq2 = a2 * oldV + (1.0 - a2) * vb2;
            denominator += g2;
            numerator += g2 * eq2;
        }

        const double vn = numerator / denominator;
        if (!std::isfinite(vn) || vn < 0.0)
        {
            vc = vb1 = vb2 = directCapCurrent = 0.0;
            return vc;
        }
        if (hasB1) vb1 = (vb1 * (1.0 - a1) + a1 * (vn + oldV)) / (1.0 + a1);
        if (hasB2) vb2 = (vb2 * (1.0 - a2) + a2 * (vn + oldV)) / (1.0 + a2);
        directCapCurrent = gT * (vn - oldV) - directCapCurrent;
        vc = vn;
        return vc;
    }

    double totalDirectC() const { return cDirect; }

private:
    int p = 3; double vc = 0.0, vb1 = 0.0, vb2 = 0.0, directCapCurrent = 0.0;
    double cDirect = 2e-6, gExtra = 0.0;
    bool hasB1 = false, hasB2 = false;
    double rB1 = 1.0, cB1 = 1.0, rB2 = 1.0, cB2 = 1.0;

    void configure() {
        directCapCurrent = 0.0;
        cDirect = 2e-6; gExtra = 0.0; hasB1 = hasB2 = false; // C109 always
        if (p == 1) gExtra = 1.0 / 68e3;
        if (p == 2) gExtra = 1.0 / 470e3;
        if (p == 3) cDirect += 2e-6;
        if (p == 4) cDirect += 2e-6 + 4e-6;
        if (p == 5) { cDirect += 2e-6; hasB1 = true; rB1 = 100e3; cB1 = 8e-6; }
        if (p == 6) { hasB1 = true; rB1 = 100e3; cB1 = 8e-6; hasB2 = true; rB2 = 100e3; cB2 = 20e-6; }
    }
};
}

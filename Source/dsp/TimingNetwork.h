#pragma once
#include <algorithm>
// S102/S202 timing network, left-channel values (DOCUMENTED from schematic).
// Topology is INFERRED: control node (bridge output) loaded by R137||C109 always, plus branches chosen per position:
//  pos1: R141 68k to return; pos2: R138 470k; pos3: C113 2uF; pos4: C113 + C111 4uF;
//  pos5: C113 + (R139 100k + C110 8uF); pos6: (R140 100k + C112 20uF) + (R139 100k + C110 8uF).
// Rsrc (charging source impedance of rectifier/T104/6973) is UNKNOWN: kept as a parameter.
namespace f670 {
class TimingNetwork {
public:
    double rSrc = 1000.0;  // UNKNOWN, placeholder only for attack shaping
    void setPosition(int pos) { p = pos; configure(); }
    void reset(double v = 0.0) { vc = v; vb1 = v; vb2 = v; }
    double voltage() const { return vc; }
    // vs: open-circuit control voltage the rectifier would reach (>=0). dt in seconds.
    double step(double vs, double dt) {
        const double gl = 1.0 / 220e3 + gExtra;
        double ctot = cDirect, num0 = 0, geffSum = 0, num1 = 0;
        double a1 = 0, a2 = 0, g1 = 0, g2 = 0;
        if (hasB1) { a1 = dt / (cB1 * rB1); g1 = 1.0 / (rB1 * (1 + a1)); geffSum += g1; num1 += g1 * vb1; }
        if (hasB2) { a2 = dt / (cB2 * rB2); g2 = 1.0 / (rB2 * (1 + a2)); geffSum += g2; num1 += g2 * vb2; }
        auto solve = [&](double gs) {
            return (ctot / dt * vc + num1 + gs * vs) / (ctot / dt + gl + geffSum + gs);
        };
        double vn = solve(0.0);
        if (vn < vs) vn = solve(1.0 / rSrc);   // ideal one-way charge through rectifier
        if (hasB1) vb1 = (vb1 + a1 * vn) / (1 + a1);
        if (hasB2) vb2 = (vb2 + a2 * vn) / (1 + a2);
        vc = vn; (void)num0; return vc;
    }
    double totalDirectC() const { return cDirect; }
private:
    int p = 3; double vc = 0, vb1 = 0, vb2 = 0;
    double cDirect = 2e-6, gExtra = 0;
    bool hasB1 = false, hasB2 = false; double rB1 = 1, cB1 = 1, rB2 = 1, cB2 = 1;
    void configure() {
        cDirect = 2e-6; gExtra = 0; hasB1 = hasB2 = false;               // C109 always
        if (p == 1) gExtra = 1.0 / 68e3;
        if (p == 2) gExtra = 1.0 / 470e3;
        if (p == 3) cDirect += 2e-6;
        if (p == 4) cDirect += 2e-6 + 4e-6;
        if (p == 5) { cDirect += 2e-6; hasB1 = true; rB1 = 100e3; cB1 = 8e-6; }
        if (p == 6) { hasB1 = true; rB1 = 100e3; cB1 = 8e-6; hasB2 = true; rB2 = 100e3; cB2 = 20e-6; }
    }
};
}

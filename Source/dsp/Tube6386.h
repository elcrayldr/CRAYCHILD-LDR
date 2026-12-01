#pragma once
#include <cmath>
#include <algorithm>
// Variable-mu model of one 6386 triode SECTION.
// STATUS: PROVISIONAL FIT, NOT YET FITTED TO ORIGINAL GE CURVES. Current fit (tools/fit) uses Tung-Sol REISSUE typicals at Vp=100 V:
//   Ip 9.6 mA at Rk=200 ohm, gm 4000 uS, rp 4250 ohm, gm 100 uS at Vg=-16 V,
// plus a SMOOTHNESS PRIOR (exponential gm decay between those points) which is an assumption.
// Sum of 9 Koren sections of different mu, weights from non-negative least squares.
// Plate-voltage dependence away from 100 V is UNCONSTRAINED by the data (extrapolated Koren shape).
// GE primary curves are now located in datasheet ET-T1113, pages 4-5 (docs/13 item 15); digitise and refit before claiming original-curve fidelity.
namespace f670 {
struct Tube6386 {
    static constexpr int N = 9;
    static constexpr double w[N]  = { 0.000000000e+00, 4.874550117e-05, 7.820920723e-05, 1.684523441e-04, 1.294577314e-04, 0.000000000e+00, 0.000000000e+00, 0.000000000e+00, 3.610151849e-03 };
    static constexpr double mu[N] = { 4.000000, 5.413200, 7.325683, 9.913846, 13.416408, 18.156424, 24.571088, 33.252052, 45.000000 };
    static constexpr double Ex = 1.4, kp = 300.0, kvb = 300.0;
    static double section(double vp, double vg, double m) {
        vp = std::max(vp, 1e-3);
        const double a = kp * (1.0 / m + vg / std::sqrt(kvb + vp * vp));
        const double sp = (a > 30.0) ? a : std::log1p(std::exp(a));   // stable softplus
        const double e1 = vp / kp * sp;
        return e1 > 0 ? std::pow(e1, Ex) : 0.0;
    }
    static double ip(double vp, double vg) { double s = 0; for (int i = 0; i < N; ++i) s += w[i] * section(vp, vg, mu[i]); return s; }
    static double gm(double vp, double vg) { const double d = 1e-3; return (ip(vp, vg + d) - ip(vp, vg - d)) / (2 * d); }
    static double gp(double vp, double vg) { const double d = 1e-2; return (ip(vp + d, vg) - ip(vp - d, vg)) / (2 * d); }
};
}

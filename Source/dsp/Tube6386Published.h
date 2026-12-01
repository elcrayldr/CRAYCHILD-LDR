#pragma once
#include <algorithm>
#include <cmath>

// Published GE-curve-fitted 6386 remote-cutoff model.
// Source: P. Raffensperger, "Toward a Wave Digital Filter Model of the
// Fairchild 670 Limiter", DAFx-12 (2012), Eq. (1), Table 1.
// This is an independently implemented equation, not copied source code.
// The paper reports fitting the GE ET-T1113 characteristics. It is a
// static anode-current model; it does not include grid current, capacitances,
// heater effects, tube spread, noise, ageing or thermal memory.
namespace f670 {
struct Tube6386Published {
    static constexpr double p1 = 3.981e-8;
    static constexpr double p2 = 2.383;
    static constexpr double p3 = 0.5;
    static constexpr double p4 = 0.1;
    static constexpr double p5 = 1.8;
    static constexpr double p6 = 0.5;
    static constexpr double p7 = -0.03922;
    static constexpr double p8 = 0.2;

    // Vak: anode-to-cathode voltage (V); Vgk: grid-to-cathode voltage (V).
    // Returns anode current in amperes.
    static double ip(double vak, double vgk) noexcept {
        if (!std::isfinite(vak) || !std::isfinite(vgk) || vak <= 0.0)
            return 0.0;
        const double v = std::clamp(vak, 0.0, 600.0);
        const double g = std::clamp(vgk, -120.0, 5.0);
        const double base = std::max(p3 - p4 * g, 1.0e-9);
        const double exponent = std::clamp(p7 * v - p8 * g, -80.0, 80.0);
        const double denominator = std::pow(base, p5) * (p6 + std::exp(exponent));
        const double current = p1 * std::pow(v, p2) / denominator;
        return std::isfinite(current) ? std::max(0.0, current) : 0.0;
    }

    static double gm(double vak, double vgk) noexcept {
        constexpr double d = 1.0e-3;
        return (ip(vak, vgk + d) - ip(vak, vgk - d)) / (2.0 * d);
    }

    static double gp(double vak, double vgk) noexcept {
        constexpr double d = 1.0e-2;
        const double lo = std::max(0.0, vak - d);
        const double hi = vak + d;
        return (ip(hi, vgk) - ip(lo, vgk)) / (hi - lo);
    }
};
}

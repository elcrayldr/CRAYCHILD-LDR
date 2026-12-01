#pragma once
#include <cmath>

namespace f670 {

struct WDFWaves3
{
    double b1 = 0.0, b2 = 0.0, b3 = 0.0;
};

struct WDFAdaptors
{
    // Voltage-wave scattering matrix: S = I - alpha_s * 1^T.
    static bool series3(double a1, double a2, double a3,
                        double r1, double r2, double r3, WDFWaves3& out)
    {
        if (!valid(a1, a2, a3, r1, r2, r3)) return false;
        const double sumR = r1 + r2 + r3;
        const double sumA = a1 + a2 + a3;
        out.b1 = a1 - (2.0 * r1 / sumR) * sumA;
        out.b2 = a2 - (2.0 * r2 / sumR) * sumA;
        out.b3 = a3 - (2.0 * r3 / sumR) * sumA;
        return finite(out);
    }

    // Voltage-wave scattering matrix: S = -I + 1 * alpha_p^T.
    static bool parallel3(double a1, double a2, double a3,
                          double r1, double r2, double r3, WDFWaves3& out)
    {
        if (!valid(a1, a2, a3, r1, r2, r3)) return false;
        const double g1 = 1.0 / r1, g2 = 1.0 / r2, g3 = 1.0 / r3;
        const double sumG = g1 + g2 + g3;
        const double common = 2.0 * (g1 * a1 + g2 * a2 + g3 * a3) / sumG;
        out.b1 = common - a1;
        out.b2 = common - a2;
        out.b3 = common - a3;
        return finite(out);
    }

    static bool seriesReflectionFreePort3(double r1, double r2, double r3)
    {
        return r1 > 0.0 && r2 > 0.0 && r3 > 0.0
            && std::fabs(r3 - (r1 + r2)) <= 1.0e-9 * (r1 + r2);
    }

    static bool parallelReflectionFreePort3(double r1, double r2, double r3)
    {
        if (r1 <= 0.0 || r2 <= 0.0 || r3 <= 0.0) return false;
        const double expected = 1.0 / (1.0 / r1 + 1.0 / r2);
        return std::fabs(r3 - expected) <= 1.0e-9 * expected;
    }

private:
    static bool valid(double a1, double a2, double a3, double r1, double r2, double r3)
    {
        return std::isfinite(a1) && std::isfinite(a2) && std::isfinite(a3)
            && std::isfinite(r1) && std::isfinite(r2) && std::isfinite(r3)
            && r1 > 0.0 && r2 > 0.0 && r3 > 0.0;
    }

    static bool finite(const WDFWaves3& w)
    {
        return std::isfinite(w.b1) && std::isfinite(w.b2) && std::isfinite(w.b3);
    }
};

} // namespace f670

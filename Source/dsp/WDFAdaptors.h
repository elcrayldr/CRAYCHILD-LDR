#pragma once
#include <cmath>

namespace f670 {

// Two-child WDF adaptors using voltage waves a=v+Ri, b=v-Ri.
// Parent-port voltage/current orientation follows the physical series/parallel branch orientation.
// The API is split into the upward reflected-wave pass and downward
// incident-wave pass used by the DAFx-12 WDF tree.
struct WDFIncident2
{
    double left = 0.0;
    double right = 0.0;
};

struct WDFAdaptors
{
    static double seriesParentResistance(double rLeft, double rRight)
    {
        if (!validResistance(rLeft) || !validResistance(rRight)) return 0.0;
        return rLeft + rRight;
    }

    static double parallelParentResistance(double rLeft, double rRight)
    {
        if (!validResistance(rLeft) || !validResistance(rRight)) return 0.0;
        return 1.0 / (1.0 / rLeft + 1.0 / rRight);
    }

    // Upward pass: series adaptor's parent reflected wave.
    static bool seriesReflected(double bLeft, double bRight, double& bParent)
    {
        if (!std::isfinite(bLeft) || !std::isfinite(bRight)) return false;
        bParent = bLeft + bRight;
        return std::isfinite(bParent);
    }

    // Downward pass: compute incident waves at the two series-connected children.
    static bool seriesIncident(double aParent, double bLeft, double bRight,
                               double rLeft, double rRight, WDFIncident2& out)
    {
        if (!std::isfinite(aParent) || !std::isfinite(bLeft) || !std::isfinite(bRight)
            || !validResistance(rLeft) || !validResistance(rRight)) return false;
        const double rParent = rLeft + rRight;
        const double bParent = bLeft + bRight;
        const double iParent = (aParent - bParent) / (2.0 * rParent);
        out.left = bLeft + 2.0 * rLeft * iParent;
        out.right = bRight + 2.0 * rRight * iParent;
        return std::isfinite(out.left) && std::isfinite(out.right);
    }

    // Upward pass: parallel adaptor's parent reflected wave.
    static bool parallelReflected(double bLeft, double bRight,
                                  double rLeft, double rRight, double& bParent)
    {
        if (!std::isfinite(bLeft) || !std::isfinite(bRight)
            || !validResistance(rLeft) || !validResistance(rRight)) return false;
        const double gLeft = 1.0 / rLeft;
        const double gRight = 1.0 / rRight;
        bParent = (gLeft * bLeft + gRight * bRight) / (gLeft + gRight);
        return std::isfinite(bParent);
    }

    // Downward pass: parallel children share the same voltage; parent current
    // equals the sum of child currents.
    static bool parallelIncident(double aParent, double bLeft, double bRight,
                                 double rLeft, double rRight, WDFIncident2& out)
    {
        if (!std::isfinite(aParent)) return false;
        double bParent = 0.0;
        if (!parallelReflected(bLeft, bRight, rLeft, rRight, bParent)) return false;
        out.left = aParent + bParent - bLeft;
        out.right = aParent + bParent - bRight;
        return std::isfinite(out.left) && std::isfinite(out.right);
    }

private:
    static bool validResistance(double r)
    {
        return std::isfinite(r) && r > 0.0;
    }
};

} // namespace f670

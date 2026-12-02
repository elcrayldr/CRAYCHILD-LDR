#pragma once
#include <cmath>
#include "WDFAdaptors.h"

namespace f670 {

// Binary WDF tree nodes. Each node exposes one parent port. The upward pass
// calls reflected(); the downward pass calls incident(aParent).
template <class Left, class Right>
struct WDFSeriesNode
{
    Left& left;
    Right& right;
    double lastA = 0.0, lastB = 0.0;

    WDFSeriesNode(Left& l, Right& r) : left(l), right(r) {}

    double resistance() const { return left.resistance() + right.resistance(); }

    double reflected() const
    {
        return left.reflected() + right.reflected();
    }

    bool incident(double aParent)
    {
        const double bLeft = left.reflected();
        const double bRight = right.reflected();
        WDFIncident2 waves;
        if (!WDFAdaptors::seriesIncident(aParent, bLeft, bRight,
                                         left.resistance(), right.resistance(), waves))
            return false;
        lastA = aParent;
        lastB = bLeft + bRight;
        left.incident(waves.left);
        right.incident(waves.right);
        return std::isfinite(lastB);
    }

    double voltage() const { return 0.5 * (lastA + lastB); }
    double current() const
    {
        const double r = resistance();
        return r > 0.0 ? (lastA - lastB) / (2.0 * r) : 0.0;
    }
};

template <class Left, class Right>
struct WDFParallelNode
{
    Left& left;
    Right& right;
    double lastA = 0.0, lastB = 0.0;

    WDFParallelNode(Left& l, Right& r) : left(l), right(r) {}

    double resistance() const
    {
        const double rl = left.resistance(), rr = right.resistance();
        return rl > 0.0 && rr > 0.0 ? 1.0 / (1.0 / rl + 1.0 / rr) : 0.0;
    }

    double reflected() const
    {
        double bParent = 0.0;
        WDFAdaptors::parallelReflected(left.reflected(), right.reflected(),
                                       left.resistance(), right.resistance(), bParent);
        return bParent;
    }

    bool incident(double aParent)
    {
        const double bLeft = left.reflected();
        const double bRight = right.reflected();
        double bParent = 0.0;
        WDFIncident2 waves;
        if (!WDFAdaptors::parallelReflected(bLeft, bRight, left.resistance(),
                                            right.resistance(), bParent)
            || !WDFAdaptors::parallelIncident(aParent, bLeft, bRight,
                                               left.resistance(), right.resistance(), waves))
            return false;
        lastA = aParent;
        lastB = bParent;
        left.incident(waves.left);
        right.incident(waves.right);
        return std::isfinite(lastB);
    }

    double voltage() const { return 0.5 * (lastA + lastB); }
    double current() const
    {
        const double r = resistance();
        return r > 0.0 ? (lastA - lastB) / (2.0 * r) : 0.0;
    }
};

// Reflection-free ideal transformer node. turnsRatio is Np/Ns; parent and
// child port resistances are matched by Rp = (Np/Ns)^2 * Rs.
template <class Child>
struct WDFMatchedTransformerNode
{
    Child& child;
    double turnsRatio = 1.0;
    double lastA = 0.0, lastB = 0.0;

    WDFMatchedTransformerNode(Child& c, double npOverNs)
        : child(c), turnsRatio(npOverNs) {}

    double resistance() const
    {
        return std::isfinite(turnsRatio) && turnsRatio > 0.0
            ? turnsRatio * turnsRatio * child.resistance() : 0.0;
    }

    double reflected() const
    {
        return std::isfinite(turnsRatio) && turnsRatio > 0.0
            ? turnsRatio * child.reflected() : 0.0;
    }

    bool incident(double aParent)
    {
        if (!std::isfinite(aParent) || !std::isfinite(turnsRatio) || turnsRatio <= 0.0)
            return false;

        const double childIncident = aParent / turnsRatio;
        const double childReflected = child.reflected();
        if (!std::isfinite(childIncident) || !std::isfinite(childReflected)
            || !std::isfinite(child.resistance()) || child.resistance() <= 0.0)
            return false;

        lastA = aParent;
        lastB = turnsRatio * childReflected;
        child.incident(childIncident);
        return std::isfinite(lastB);
    }

    double voltage() const { return 0.5 * (lastA + lastB); }
    double current() const
    {
        const double r = resistance();
        return r > 0.0 ? (lastA - lastB) / (2.0 * r) : 0.0;
    }
};

} // namespace f670

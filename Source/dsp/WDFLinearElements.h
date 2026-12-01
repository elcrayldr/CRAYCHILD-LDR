#pragma once
#include <cmath>

namespace f670 {

// WDF one-port elements using voltage waves a=v+Ri, b=v-Ri.
struct WDFResistor
{
    double R = 1.0;
    double reflected(double /*incident*/) const { return 0.0; }
};

struct WDFCapacitor
{
    double R = 1.0;
    double previousIncident = 0.0;

    bool prepare(double capacitance, double sampleRate)
    {
        if (!std::isfinite(capacitance) || !std::isfinite(sampleRate)
            || capacitance <= 0.0 || sampleRate <= 0.0) return false;
        R = 1.0 / (2.0 * capacitance * sampleRate);
        previousIncident = 0.0;
        return std::isfinite(R) && R > 0.0;
    }

    double reflected(double /*incident*/) const { return previousIncident; }
    void accept(double incident) { previousIncident = std::isfinite(incident) ? incident : 0.0; }
};

struct WDFInductor
{
    double R = 1.0;
    double previousIncident = 0.0;

    bool prepare(double inductance, double sampleRate)
    {
        if (!std::isfinite(inductance) || !std::isfinite(sampleRate)
            || inductance <= 0.0 || sampleRate <= 0.0) return false;
        R = 2.0 * inductance * sampleRate;
        previousIncident = 0.0;
        return std::isfinite(R) && R > 0.0;
    }

    double reflected(double /*incident*/) const { return -previousIncident; }
    void accept(double incident) { previousIncident = std::isfinite(incident) ? incident : 0.0; }
};

struct WDFVoltageSource
{
    double R = 1.0;
    double voltage = 0.0;
    double reflected(double incident) const { return 2.0 * voltage - incident; }
};

struct WDFCurrentSource
{
    double R = 1.0;
    double current = 0.0;
    double reflected(double incident) const { return incident + 2.0 * R * current; }
};

} // namespace f670

#pragma once
#include <cmath>

namespace f670 {

// WDF one-port elements using voltage waves a=v+Ri, b=v-Ri.
// reflected() returns the stored outgoing wave for the upward tree pass;
// incident(a) updates the element state during the downward pass.
struct WDFResistor
{
    double R = 1.0;
    double lastA = 0.0, lastB = 0.0;

    double resistance() const { return R; }
    double reflectionCoefficient() const { return 0.0; }
    double sourceWave() const { return 0.0; }
    double reflected() const { return sourceWave(); }
    double reflected(double /*incident*/) const { return 0.0; }
    void incident(double a) { lastA = std::isfinite(a) ? a : 0.0; lastB = 0.0; }
    double voltage() const { return 0.5 * (lastA + lastB); }
    double current() const { return R > 0.0 ? (lastA - lastB) / (2.0 * R) : 0.0; }
};

struct WDFCapacitor
{
    double R = 1.0;
    double previousIncident = 0.0;
    double lastA = 0.0, lastB = 0.0;

    bool prepare(double capacitance, double sampleRate)
    {
        if (!std::isfinite(capacitance) || !std::isfinite(sampleRate)
            || capacitance <= 0.0 || sampleRate <= 0.0) return false;
        R = 1.0 / (2.0 * capacitance * sampleRate);
        previousIncident = lastA = lastB = 0.0;
        return std::isfinite(R) && R > 0.0;
    }

    double resistance() const { return R; }
    double reflectionCoefficient() const { return 0.0; }
    double sourceWave() const { return previousIncident; }
    double reflected() const { return sourceWave(); }
    double reflected(double /*incident*/) const { return previousIncident; }
    void incident(double a)
    {
        lastA = std::isfinite(a) ? a : 0.0;
        lastB = previousIncident;
        previousIncident = lastA;
    }
    void accept(double a) { incident(a); }
    double voltage() const { return 0.5 * (lastA + lastB); }
    double current() const { return R > 0.0 ? (lastA - lastB) / (2.0 * R) : 0.0; }
};

struct WDFInductor
{
    double R = 1.0;
    double previousIncident = 0.0;
    double lastA = 0.0, lastB = 0.0;

    bool prepare(double inductance, double sampleRate)
    {
        if (!std::isfinite(inductance) || !std::isfinite(sampleRate)
            || inductance <= 0.0 || sampleRate <= 0.0) return false;
        R = 2.0 * inductance * sampleRate;
        previousIncident = lastA = lastB = 0.0;
        return std::isfinite(R) && R > 0.0;
    }

    double resistance() const { return R; }
    double reflectionCoefficient() const { return 0.0; }
    double sourceWave() const { return -previousIncident; }
    double reflected() const { return sourceWave(); }
    double reflected(double /*incident*/) const { return -previousIncident; }
    void incident(double a)
    {
        lastA = std::isfinite(a) ? a : 0.0;
        lastB = -previousIncident;
        previousIncident = lastA;
    }
    void accept(double a) { incident(a); }
    double voltage() const { return 0.5 * (lastA + lastB); }
    double current() const { return R > 0.0 ? (lastA - lastB) / (2.0 * R) : 0.0; }
};

struct WDFVoltageSource
{
    double R = 1.0;
    double voltage = 0.0;
    double lastA = 0.0, lastB = 0.0;

    double resistance() const { return R; }
    double reflectionCoefficient() const { return -1.0; }
    double sourceWave() const { return 2.0 * (std::isfinite(voltage) ? voltage : 0.0); }
    double reflected() const { return lastB; }
    double reflected(double incident) const { return sourceWave() - incident; }
    void incident(double a)
    {
        lastA = std::isfinite(a) ? a : 0.0;
        lastB = 2.0 * (std::isfinite(voltage) ? voltage : 0.0) - lastA;
    }
    double portVoltage() const { return 0.5 * (lastA + lastB); }
    double current() const { return R > 0.0 ? (lastA - lastB) / (2.0 * R) : 0.0; }
};

struct WDFCurrentSource
{
    double R = 1.0;
    double current = 0.0;
    double lastA = 0.0, lastB = 0.0;

    double resistance() const { return R; }
    double reflectionCoefficient() const { return 1.0; }
    double sourceWave() const { return 2.0 * R * (std::isfinite(current) ? current : 0.0); }
    double reflected() const { return lastB; }
    double reflected(double incident) const { return incident + sourceWave(); }
    void incident(double a)
    {
        lastA = std::isfinite(a) ? a : 0.0;
        lastB = lastA + 2.0 * R * (std::isfinite(current) ? current : 0.0);
    }
    double portVoltage() const { return 0.5 * (lastA + lastB); }
    double current() const { return R > 0.0 ? (lastA - lastB) / (2.0 * R) : 0.0; }
};

} // namespace f670

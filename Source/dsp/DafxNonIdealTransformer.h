#pragma once
#include <cmath>
#include "WDFLinearElements.h"
#include "WDFNodes.h"

namespace f670 {

// Parameter set for the non-ideal transformer equivalent in DAFx-12 Fig. 3.
// These are published simulation parameters, not measurements of a specific
// original Fairchild transformer.
struct DafxTransformerCoreParams
{
    double primaryResistance = 10.0;
    double primaryLeakageInductance = 4.0e-3;
    double secondaryResistance = 50.0;
    double secondaryLeakageInductance = 1.0e-3;
    double interwindingCapacitance = 210.0e-12;
    double coreLossResistance = 10000.0;
    double magnetizingInductance = 35.7;
    double secondaryLoad = 100000.0;

    static DafxTransformerCoreParams signalInput(double load = 100000.0)
    {
        DafxTransformerCoreParams p;
        p.primaryResistance = 10.0; p.primaryLeakageInductance = 4.0e-3;
        p.secondaryResistance = 50.0; p.secondaryLeakageInductance = 1.0e-3;
        p.interwindingCapacitance = 210.0e-12;
        p.coreLossResistance = 10000.0; p.magnetizingInductance = 35.7;
        p.secondaryLoad = load;
        return p;
    }

    static DafxTransformerCoreParams signalOutput(double load = 600.0)
    {
        DafxTransformerCoreParams p;
        p.primaryResistance = 5.0; p.primaryLeakageInductance = 100.0e-6;
        p.secondaryResistance = 1.0; p.secondaryLeakageInductance = 400.0e-6;
        p.interwindingCapacitance = 1.0e-12;
        p.coreLossResistance = 10000.0; p.magnetizingInductance = 35.7;
        p.secondaryLoad = load;
        return p;
    }

    static DafxTransformerCoreParams sidechainInput(double load = 152000.0)
    {
        DafxTransformerCoreParams p;
        p.primaryResistance = 10.0; p.primaryLeakageInductance = 2.0e-3;
        p.secondaryResistance = 50.0; p.secondaryLeakageInductance = 1.0e-3;
        p.interwindingCapacitance = 10.0e-12;
        p.coreLossResistance = 50000.0; p.magnetizingInductance = 5.7;
        p.secondaryLoad = load;
        return p;
    }
};

// DAFx-12 Fig. 3/4 non-ideal transformer tree:
// (Rp + Lp) in series with ((Lm || Rc) || (ideal transformer *
// ((Rs + Ls) + (RL || Cw)))).
class DafxNonIdealTransformerCore
{
public:
    using SeriesA = WDFSeriesNode<WDFInductor, WDFResistor>;
    using SeriesB = WDFSeriesNode<WDFResistor, WDFInductor>;
    using ParallelA = WDFParallelNode<WDFInductor, WDFResistor>;
    using ParallelB = WDFParallelNode<WDFResistor, WDFCapacitor>;
    using SeriesC = WDFSeriesNode<ParallelB, SeriesB>;
    using Ideal = WDFMatchedTransformerNode<SeriesC>;
    using ParallelC = WDFParallelNode<Ideal, ParallelA>;
    using Root = WDFSeriesNode<SeriesA, ParallelC>;

    explicit DafxNonIdealTransformerCore(double turnsRatioNpNs)
        : ideal(seriesC, turnsRatioNpNs),
          parallelC(ideal, parallelA),
          root(seriesA, parallelC)
    {}

    bool prepare(double sampleRate, const DafxTransformerCoreParams& p)
    {
        if (!std::isfinite(sampleRate) || sampleRate <= 0.0
            || !positive(p.primaryResistance) || !positive(p.primaryLeakageInductance)
            || !positive(p.secondaryResistance) || !positive(p.secondaryLeakageInductance)
            || !positive(p.interwindingCapacitance) || !positive(p.coreLossResistance)
            || !positive(p.magnetizingInductance) || !positive(p.secondaryLoad))
            return false;

        fs = sampleRate;
        params = p;
        Rp.R = p.primaryResistance;
        Rs.R = p.secondaryResistance;
        Rc.R = p.coreLossResistance;
        load.R = p.secondaryLoad;
        Rp.lastA = Rp.lastB = 0.0;
        Rs.lastA = Rs.lastB = 0.0;
        Rc.lastA = Rc.lastB = 0.0;
        load.lastA = load.lastB = 0.0;
        const bool ok = Lp.prepare(p.primaryLeakageInductance, fs)
            && Lm.prepare(p.magnetizingInductance, fs)
            && Ls.prepare(p.secondaryLeakageInductance, fs)
            && Cw.prepare(p.interwindingCapacitance, fs);
        return ok && positive(ideal.resistance()) && positive(root.resistance());
    }

    void reset()
    {
        if (fs > 0.0) prepare(fs, params);
    }

    double inputResistance() const { return root.resistance(); }
    double resistance() const { return root.resistance(); } // WDF one-port interface: parent is the primary side
    double reflectionCoefficient() const { return root.reflectionCoefficient(); }
    double sourceWave() const { return root.sourceWave(); }
    double reflected() const { return sourceWave(); }
    bool incident(double a) { return root.incident(a); }
    double outputVoltage() const { return load.voltage(); }
    double outputCurrent() const { return load.current(); }

private:
    static bool positive(double x) { return std::isfinite(x) && x > 0.0; }

    WDFInductor Lp, Lm, Ls;
    WDFResistor Rp, Rc, Rs, load;
    WDFCapacitor Cw;
    SeriesA seriesA { Lp, Rp };
    SeriesB seriesB { Rs, Ls };
    ParallelA parallelA { Lm, Rc };
    ParallelB parallelB { load, Cw };
    SeriesC seriesC { parallelB, seriesB };
    Ideal ideal;
    ParallelC parallelC;
    Root root;
    double fs = 0.0;
    DafxTransformerCoreParams params {};
};

// Complete input-transformer termination from DAFx-12 Fig. 3:
// Vin with source resistance Rin, in series with (Rtr || transformer).
class DafxInputTransformer
{
public:
    using InputParallel = WDFParallelNode<DafxNonIdealTransformerCore, WDFResistor>;
    using InputRoot = WDFSeriesNode<WDFResistor, InputParallel>;

    explicit DafxInputTransformer(double turnsRatioNpNs)
         : core(turnsRatioNpNs), inputParallel(core, termination), root(inputResistanceElement, inputParallel)
    {}

    bool prepare(double sampleRate, const DafxTransformerCoreParams& p,
                 double sourceResistance, double terminationResistance)
    {
        if (!std::isfinite(sourceResistance) || sourceResistance <= 0.0
            || !std::isfinite(terminationResistance) || terminationResistance <= 0.0)
            return false;
        if (!core.prepare(sampleRate, p)) return false;
        inputResistanceElement.R = sourceResistance;
        termination.R = terminationResistance;
        source.R = root.resistance();
        source.voltage = 0.0;
        source.lastA = source.lastB = 0.0;
        termination.lastA = termination.lastB = 0.0;
        inputResistanceElement.lastA = inputResistanceElement.lastB = 0.0;
        fs = sampleRate;
        return std::isfinite(root.resistance()) && root.resistance() > 0.0;
    }

    void reset()
    {
        core.reset();
        source.lastA = source.lastB = 0.0;
        source.voltage = 0.0;
        inputResistanceElement.lastA = inputResistanceElement.lastB = 0.0;
        termination.lastA = termination.lastB = 0.0;
    }

    double process(double inputVoltage)
    {
        if (!std::isfinite(inputVoltage) || fs <= 0.0) return 0.0;
        const double aSource = root.reflected(); // upward pass: network wave arriving at the source
        source.voltage = inputVoltage;
        source.incident(aSource);                 // trunk source computes b = 2*Vin - a
        if (!root.incident(source.reflected())) return 0.0; // downward pass
        const double y = core.outputVoltage();
        return std::isfinite(y) ? y : 0.0;
    }

    double inputResistance() const { return root.resistance(); }
    double outputVoltage() const { return core.outputVoltage(); }

private:
    DafxNonIdealTransformerCore core;
    WDFResistor termination;
    InputParallel inputParallel;
    WDFResistor inputResistanceElement;
    WDFVoltageSource source;
    InputRoot root;
    double fs = 0.0;
};

} // namespace f670

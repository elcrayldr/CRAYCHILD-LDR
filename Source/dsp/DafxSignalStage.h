#pragma once
#include <algorithm>
#include <cmath>
#include <utility>
#include "DafxBiasNetwork.h"
#include "DafxNonIdealTransformer.h"
#include "DafxTubePort.h"
#include "WDFLinearElements.h"
#include "WDFNodes.h"

namespace f670 {

// A one-sample, bidirectional wave link between the two split cathode
// capacitors. Each port has the same reference resistance as its 2*C1
// capacitor. The opposite branch's incident wave becomes this branch's
// reflected wave on the next sample.
class DafxBidirectionalDelay
{
public:
    struct Port
    {
        double R = 1.0;
        double delayedOutgoing = 0.0;
        double pendingIncident = 0.0;
        double lastA = 0.0;
        double lastB = 0.0;

        double resistance() const { return R; }
        double reflectionCoefficient() const { return 0.0; }
        double sourceWave() const { return delayedOutgoing; }
        double reflected() const { return sourceWave(); }

        void incident(double a)
        {
            lastA = std::isfinite(a) ? a : 0.0;
            lastB = delayedOutgoing;
            pendingIncident = lastA;
        }

        double voltage() const { return 0.5 * (lastA + lastB); }
        double current() const
        {
            return R > 0.0 ? (lastA - lastB) / (2.0 * R) : 0.0;
        }

        void reset()
        {
            delayedOutgoing = pendingIncident = lastA = lastB = 0.0;
        }
    };

    Port push;
    Port pull;

    void prepare(double pushResistance, double pullResistance)
    {
        push.R = std::isfinite(pushResistance) && pushResistance > 0.0 ? pushResistance : 1.0;
        pull.R = std::isfinite(pullResistance) && pullResistance > 0.0 ? pullResistance : 1.0;
        reset();
    }

    void commit()
    {
        const double nextPush = pull.pendingIncident;
        const double nextPull = push.pendingIncident;
        push.delayedOutgoing = nextPush;
        pull.delayedOutgoing = nextPull;
    }

    void reset()
    {
        push.reset();
        pull.reset();
    }
};

// One DAFx-12 Fig. 6 Class-A 6386 half-stage. The two halves are instantiated
// by DafxSignalStage and coupled through DafxBidirectionalDelay.
class DafxTubeHalfStage
{
public:
    using PlateSupplyBranch = WDFSeriesNode<WDFResistor, WDFVoltageSource>;
    using SeriesT = WDFSeriesNode<DafxNonIdealTransformerCore, PlateSupplyBranch>;
    using CathodeBiasBranch = WDFSeriesNode<WDFResistor, WDFVoltageSource>;
    using SeriesK = WDFSeriesNode<WDFCapacitor, DafxBidirectionalDelay::Port>;
    using ParallelK = WDFParallelNode<CathodeBiasBranch, SeriesK>;
    using Root = WDFSeriesNode<SeriesT, ParallelK>;

    struct Result
    {
        double outputVolts = 0.0;
        double gridCathodeVolts = 0.0;
        double plateVolts = 0.0;
        double plateCurrentAmps = 0.0;
        double reflectedWave = 0.0;
        double residual = 0.0;
        int iterations = 0;
        bool converged = false;
    };

    DafxTubeHalfStage(double outputTurnsRatioNpNs, DafxBidirectionalDelay::Port& coupledPort)
        : transformer(outputTurnsRatioNpNs),
          coupled(coupledPort),
          plateSupplyBranch(plateResistor, plateSupply),
          seriesT(transformer, plateSupplyBranch),
          cathodeBias(cathodeResistor, cathodeBalance),
          seriesK(cathodeCapacitor, coupled),
          parallelK(cathodeBias, seriesK),
          root(seriesT, parallelK)
    {}

    bool prepare(double sampleRate,
                 const DafxTransformerCoreParams& outputTransformerParams,
                 double parallelSectionsPerHalf = 4.0,
                 double cathodeCapacitance = 8.0e-6,
                 double plateSupplyVolts = 240.0,
                 double plateShuntOhms = 33.0,
                 double balanceSourceVolts = -3.1,
                 double balanceSourceOhms = 705.0)
    {
        if (!std::isfinite(sampleRate) || sampleRate <= 0.0
            || !std::isfinite(parallelSectionsPerHalf) || parallelSectionsPerHalf <= 0.0
            || !std::isfinite(cathodeCapacitance) || cathodeCapacitance <= 0.0
            || !std::isfinite(plateSupplyVolts) || plateSupplyVolts <= 0.0
            || !std::isfinite(plateShuntOhms) || plateShuntOhms <= 0.0
            || !std::isfinite(balanceSourceVolts)
            || !std::isfinite(balanceSourceOhms) || balanceSourceOhms <= 0.0)
            return false;

        fs = sampleRate;
        sections = parallelSectionsPerHalf;
        nominalBalanceResistance = balanceSourceOhms;
        // WDFVoltageSource.R is a wave-reference resistance only. Keep the
        // physical 33-ohm plate/sensing resistor as an explicit WDFResistor.
        plateResistor.R = plateShuntOhms;
        plateSupply.R = plateShuntOhms; // numerical port reference; NOT a second physical resistor
        plateSupply.voltage = plateSupplyVolts;
        // R11/R21 are physical balance resistors in series with ideal Vbal
        // sources. The source R is only its WDF reference impedance.
        cathodeResistor.R = balanceSourceOhms;
        cathodeBalance.R = balanceSourceOhms;
        cathodeBalance.voltage = balanceSourceVolts;
        plateResistor.lastA = plateResistor.lastB = 0.0;
        cathodeResistor.lastA = cathodeResistor.lastB = 0.0;

        if (!cathodeCapacitor.prepare(cathodeCapacitance, fs)
            || !transformer.prepare(fs, outputTransformerParams))
            return false;

        coupled.R = cathodeCapacitor.resistance();
        resetState();
        return std::isfinite(root.resistance()) && root.resistance() > 0.0;
    }

    void setBalanceResistance(double resistanceOhms)
    {
        if (std::isfinite(resistanceOhms))
            cathodeResistor.R = std::clamp(resistanceOhms,
                                            nominalBalanceResistance - 50.0,
                                            nominalBalanceResistance + 50.0);
    }

    Result process(double gridVoltage)
    {
        Result result;
        if (!std::isfinite(gridVoltage) || fs <= 0.0)
            return result;

        const double r0 = root.resistance();
        const double networkGamma = root.reflectionCoefficient();
        const double networkSourceWave = root.sourceWave();
        const double vgk = std::clamp(gridVoltage - lastCathodeVoltage,
                                      Tube6386GE::minGridVoltage,
                                      Tube6386GE::maxGridVoltage);
        const auto tube = DafxTubePort::solveConnected(vgk, r0, sections,
                                                       networkGamma, networkSourceWave);

        result.gridCathodeVolts = vgk;
        result.plateVolts = tube.vak;
        result.plateCurrentAmps = tube.ia;
        result.reflectedWave = tube.reflectedWave;
        result.residual = tube.residual;
        result.iterations = tube.iterations;
        result.converged = tube.converged;

        if (!tube.converged || !root.incident(tube.reflectedWave))
        {
            result.outputVolts = transformer.outputVoltage();
            result.converged = false;
            lastResult = result;
            return result;
        }

        // The cathode-bias branch port is oriented from chassis ground toward
        // the cathode node. Its WDF voltage is therefore Vground - Vk; invert
        // it to recover the physical cathode potential relative to chassis.
        // This polarity is required for Vgk = Vgrid - Vk to remain negative.
        lastCathodeVoltage = -(cathodeResistor.voltage() + cathodeBalance.portVoltage());
        result.outputVolts = transformer.outputVoltage();
        if (!std::isfinite(result.outputVolts))
        {
            result.outputVolts = 0.0;
            result.converged = false;
        }
        lastResult = result;
        return result;
    }

    void resetState()
    {
        cathodeCapacitor.previousIncident = 0.0;
        cathodeCapacitor.lastA = cathodeCapacitor.lastB = 0.0;
        cathodeBalance.lastA = cathodeBalance.lastB = 0.0;
        cathodeResistor.lastA = cathodeResistor.lastB = 0.0;
        plateSupply.lastA = plateSupply.lastB = 0.0;
        plateResistor.lastA = plateResistor.lastB = 0.0;
        lastCathodeVoltage = 0.0;
        lastResult = {};
        transformer.reset();
    }

    double portResistance() const { return root.resistance(); }
    double physicalPlateResistorOhms() const { return plateResistor.R; }
    double physicalCathodeBalanceOhms() const { return cathodeResistor.R; }
    double cathodeNodeVoltage() const { return lastCathodeVoltage; }
    double outputVoltage() const { return transformer.outputVoltage(); }
    const Result& lastSample() const { return lastResult; }

private:
    DafxNonIdealTransformerCore transformer;
    DafxBidirectionalDelay::Port& coupled;
    WDFResistor plateResistor;
    WDFVoltageSource plateSupply;
    WDFResistor cathodeResistor;
    WDFVoltageSource cathodeBalance;
    WDFCapacitor cathodeCapacitor;
    PlateSupplyBranch plateSupplyBranch;
    SeriesT seriesT;
    CathodeBiasBranch cathodeBias;
    SeriesK seriesK;
    ParallelK parallelK;
    Root root;

    double fs = 0.0;
    double sections = 4.0;
    double nominalBalanceResistance = 705.0;
    double lastCathodeVoltage = 0.0;
    Result lastResult {};
};

// Parameters for the two transformer trees around the DAFx-12 signal stage.
// The default profile uses the reported original-iron ratios where available,
// but retains DAFx-12 parasitics as explicitly provisional placeholders.
struct DafxSignalStageConfig
{
    double inputTurnsRatioNpNs = 1.0 / 7.0710678118654755; // UTC A-26, 600 -> 30 kΩ CT hypothesis
    double outputTurnsRatioNpNs = 2.8;                     // reported HS-52 5.6:1 full CT ratio -> 2.8:1 per primary half to full secondary
    double inputSourceResistance = 600.0;
    double inputTerminationResistance = 1360.0;
    double parallelSectionsPerHalf = 4.0;                  // original 670: four 6386 triode sections per push/pull half
    double cathodeCapacitance = 8.0e-6;                    // 2*C1 per half
    double plateSupplyVolts = 240.0;
    double plateShuntOhms = 33.0;
    double balanceSourceVolts = -3.1;
    double balanceSourceOhms = 705.0;
    DafxTransformerCoreParams inputTransformer = DafxTransformerCoreParams::signalInput(100000.0);
    DafxTransformerCoreParams outputTransformer = DafxTransformerCoreParams::signalOutput(375.0);

    static DafxSignalStageConfig dafxReference()
    {
        DafxSignalStageConfig c;
        // WDFMatchedTransformerNode uses Np/Ns. The DAFx/WDF++ reference
        // convention uses the reciprocal Ns/Np in its transformer constructor.
        c.inputTurnsRatioNpNs = 1.0 / 9.0;
        c.outputTurnsRatioNpNs = 4.5; // DAFx 9:1 full CT ratio, expressed per half against the full secondary
        c.parallelSectionsPerHalf = 2.0;
        c.inputTransformer = DafxTransformerCoreParams::signalInput(100000.0);
        c.outputTransformer = DafxTransformerCoreParams::signalOutput(375.0);
        return c;
    }

    static DafxSignalStageConfig sowterReplacementHypothesis()
    {
        DafxSignalStageConfig c;
        // Sowter 8346E input: 600 ohm / 50 kohm, 1+1:9+9.
        c.inputTurnsRatioNpNs = 1.0 / 9.0;
        // Sowter 8344E output: 9:1 full centre-tapped ratio. This one-port
        // half-stage is referenced to the full secondary, hence 4.5:1 per arm.
        c.outputTurnsRatioNpNs = 4.5;
        c.parallelSectionsPerHalf = 4.0;
        c.inputTransformer = DafxTransformerCoreParams::signalInput(100000.0);
        c.outputTransformer = DafxTransformerCoreParams::signalOutput(375.0);
        return c;
    }

    static DafxSignalStageConfig originalIronHypothesis()
    {
        DafxSignalStageConfig c;
        // Original-unit reports identify T101/T201 as UTC A-26 used backwards.
        // 1:7.07 is a provisional 600-ohm-to-30-kohm interface hypothesis;
        // exact terminal series/parallel connection remains untraced.
        c.inputTurnsRatioNpNs = 1.0 / 7.0710678118654755;
        // Original T102/T202 is reported as Triad HS-52. Triad's 1979-80
        // catalog and current HS-52 datasheet specify 5.6:1 overall with a
        // centre-tapped P.P. primary; the reported original winding sections
        // (1425 + 1425 primary, 255 + 255 secondary) independently agree.
        // A single-half-to-full-secondary one-port equivalent is therefore
        // 2.8:1. Pin-level winding dots, original DCR/Lm/leakage and the shared
        // secondary model remain unresolved. Parasitic R/L values remain
        // provisional DAFx-12 values, not HS-52 measurements.
        c.outputTurnsRatioNpNs = 2.8;
        c.parallelSectionsPerHalf = 4.0; // original schematic: four triode sections per half
        c.inputTransformer = DafxTransformerCoreParams::signalInput(100000.0);
        c.outputTransformer = DafxTransformerCoreParams::signalOutput(375.0);
        c.outputTransformer.magnetizingInductance = 35.7; // DAFx-12 provisional value; original T102 Lm is unverified
        return c;
    }
};

// Differential signal amplifier from DAFx-12 Figs. 5–6. Input is a physical
// source voltage in volts; output is the differential voltage across the
// modeled 375-ohm Rout||Rsc load. Sidechain CV and ZERO are grid-bias voltages.
class DafxSignalStage
{
public:
    struct Result
    {
        double outputVolts = 0.0;
        double inputGridVolts = 0.0;
        double commonGridVolts = 0.0;
        double pushVolts = 0.0;
        double pullVolts = 0.0;
        double pushCurrentAmps = 0.0;
        double pullCurrentAmps = 0.0;
        double pushPlateVolts = 0.0;
        double pullPlateVolts = 0.0;
        double pushCathodeVolts = 0.0;
        double pullCathodeVolts = 0.0;
        double pushGridCathodeVolts = 0.0;
        double pullGridCathodeVolts = 0.0;
        bool pushConverged = false;
        bool pullConverged = false;
        bool finite = false;
    };

    explicit DafxSignalStage(const DafxSignalStageConfig& c = DafxSignalStageConfig::originalIronHypothesis())
        : config(c),
          inputTransformer(config.inputTurnsRatioNpNs),
          push(config.outputTurnsRatioNpNs, cathodeDelay.push),
          pull(config.outputTurnsRatioNpNs, cathodeDelay.pull)
    {}

    bool prepare(double sampleRate)
    {
        // Materialize the 6386 lookup before processing starts; never initialize
        // the static table on the real-time audio thread.
        if (!Tube6386GE::prepareLookup())
            return false;
        if (!std::isfinite(sampleRate) || sampleRate <= 0.0
            || !std::isfinite(config.inputSourceResistance) || config.inputSourceResistance <= 0.0
            || !std::isfinite(config.inputTerminationResistance) || config.inputTerminationResistance <= 0.0)
            return false;

        fs = sampleRate;
        controlSmooth = 1.0 - std::exp(-1.0 / (fs * 0.005));
        zeroPosition = DafxBiasNetwork::nominalZeroPosition;
        balancePosition = DafxBiasNetwork::nominalBalancePosition;

        const bool inputOk = inputTransformer.prepare(fs, config.inputTransformer,
                                                       config.inputSourceResistance,
                                                       config.inputTerminationResistance);
        const bool pushOk = push.prepare(fs, config.outputTransformer,
                                         config.parallelSectionsPerHalf,
                                         config.cathodeCapacitance, config.plateSupplyVolts,
                                         config.plateShuntOhms, config.balanceSourceVolts,
                                         config.balanceSourceOhms);
        const bool pullOk = pull.prepare(fs, config.outputTransformer,
                                         config.parallelSectionsPerHalf,
                                         config.cathodeCapacitance, config.plateSupplyVolts,
                                         config.plateShuntOhms, config.balanceSourceVolts,
                                         config.balanceSourceOhms);
        cathodeDelay.prepare(1.0 / (2.0 * config.cathodeCapacitance * fs),
                             1.0 / (2.0 * config.cathodeCapacitance * fs));
        reset();
        return inputOk && pushOk && pullOk;
    }

    Result process(double inputVolts, double sidechainControlVolts,
                   double zeroPosition01, double balancePosition01)
    {
        Result out;
        if (fs <= 0.0) return out;
        if (!std::isfinite(inputVolts)) inputVolts = 0.0;
        if (!std::isfinite(sidechainControlVolts)) sidechainControlVolts = 0.0;

        const double targetZero = std::clamp(std::isfinite(zeroPosition01)
                                                 ? zeroPosition01 : DafxBiasNetwork::nominalZeroPosition,
                                             0.0, 1.0);
        const double targetBalance = std::clamp(std::isfinite(balancePosition01)
                                                    ? balancePosition01 : DafxBiasNetwork::nominalBalancePosition,
                                                0.0, 1.0);
        zeroPosition += controlSmooth * (targetZero - zeroPosition);
        balancePosition += controlSmooth * (targetBalance - balancePosition);

        const double gridSignal = inputTransformer.process(inputVolts);
        const double commonGrid = DafxBiasNetwork::gridBiasVolts(zeroPosition)
                                - std::clamp(sidechainControlVolts, 0.0, 160.0);
        push.setBalanceResistance(DafxBiasNetwork::r11Ohms(balancePosition));
        pull.setBalanceResistance(DafxBiasNetwork::r21Ohms(balancePosition));

        const auto pushResult = push.process(commonGrid + gridSignal);
        const auto pullResult = pull.process(commonGrid - gridSignal);

        out.inputGridVolts = gridSignal;
        out.commonGridVolts = commonGrid;
        out.pushVolts = pushResult.outputVolts;
        out.pullVolts = pullResult.outputVolts;
        out.pushCurrentAmps = pushResult.plateCurrentAmps;
        out.pullCurrentAmps = pullResult.plateCurrentAmps;
        out.pushPlateVolts = pushResult.plateVolts;
        out.pullPlateVolts = pullResult.plateVolts;
        out.pushCathodeVolts = push.cathodeNodeVoltage();
        out.pullCathodeVolts = pull.cathodeNodeVoltage();
        out.pushGridCathodeVolts = pushResult.gridCathodeVolts;
        out.pullGridCathodeVolts = pullResult.gridCathodeVolts;
        out.pushConverged = pushResult.converged;
        out.pullConverged = pullResult.converged;

        // The two halves and their cathode link form one coupled nonlinear
        // solve. Never commit only one half's pending wave after a failed
        // solve: discard the partially advanced state and restart cleanly.
        if (out.pushConverged && out.pullConverged)
            cathodeDelay.commit();
        else
            reset();

        out.outputVolts = pushResult.outputVolts - pullResult.outputVolts;
        // A numerically finite sample is not a valid circuit solution if either
        // nonlinear tube port failed to converge. Fail closed: never expose a
        // stale transformer output as a successful sample.
        out.finite = out.pushConverged && out.pullConverged
                  && std::isfinite(out.outputVolts) && std::isfinite(out.inputGridVolts)
                  && std::isfinite(out.pushCurrentAmps) && std::isfinite(out.pullCurrentAmps)
                  && std::isfinite(out.pushPlateVolts) && std::isfinite(out.pullPlateVolts)
                  && std::isfinite(out.pushCathodeVolts) && std::isfinite(out.pullCathodeVolts)
                  && std::isfinite(out.pushGridCathodeVolts) && std::isfinite(out.pullGridCathodeVolts);
        if (!out.finite) out.outputVolts = 0.0;
        return out;
    }

    void reset()
    {
        inputTransformer.reset();
        push.resetState();
        pull.resetState();
        cathodeDelay.reset();
    }

    double inputResistance() const { return inputTransformer.inputResistance(); }
    double pushPortResistance() const { return push.portResistance(); }
    double pullPortResistance() const { return pull.portResistance(); }
    const DafxSignalStageConfig& parameters() const { return config; }

private:
    DafxSignalStageConfig config;
    DafxBidirectionalDelay cathodeDelay;
    DafxInputTransformer inputTransformer;
    DafxTubeHalfStage push;
    DafxTubeHalfStage pull;
    double fs = 0.0;
    double controlSmooth = 0.0;
    double zeroPosition = DafxBiasNetwork::nominalZeroPosition;
    double balancePosition = DafxBiasNetwork::nominalBalancePosition;
};

} // namespace f670

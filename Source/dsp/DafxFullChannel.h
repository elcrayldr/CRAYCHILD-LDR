#pragma once
#include <algorithm>
#include <cmath>
#include "DafxSignalStage.h"
#include "DafxSidechain.h"

namespace f670 {

// Closed-loop DAFx-style channel: one signal amplifier, one output-feedback
// sidechain and one timing network. No static gain-law/GR stage is cascaded
// after the signal amplifier, so gain reduction is applied exactly once by
// the 6386 grid-bias control.
class DafxFullChannel
{
public:
    explicit DafxFullChannel(const DafxSignalStageConfig& config = DafxSignalStageConfig::originalIronHypothesis())
        : signal(config), sidechainInput(1.0 / 17.0)
    {}

    bool prepare(double sampleRate)
    {
        if (!std::isfinite(sampleRate) || sampleRate <= 0.0) return false;
        fs = sampleRate;
        dt = 1.0 / fs;
        controlSmooth = 1.0 - std::exp(-1.0 / (0.005 * fs));
        phiACSmoothed = phiAC;
        phiDCSmoothed = phiDC;
        previousControlVolts = 0.0;
        timing.setPosition(timePosition);
        timing.reset(0.0);
        sidechain.reset();
        const auto sidechainParams = DafxTransformerCoreParams::sidechainInput(152000.0);
        return signal.prepare(fs)
            && sidechainInput.prepare(fs, sidechainParams, 600.0, 1360.0);
    }

    void setControls(double acThreshold01, double dcThreshold01,
                     int timingPosition, double zeroPosition01,
                     double balancePosition01)
    {
        phiAC = std::clamp(std::isfinite(acThreshold01) ? acThreshold01 : 0.0, 0.0, 1.0);
        phiDC = std::clamp(std::isfinite(dcThreshold01) ? dcThreshold01 : 0.5, 0.0, 1.0);
        timePosition = std::clamp(timingPosition, 1, 6);
        zeroPosition = std::clamp(std::isfinite(zeroPosition01)
                                      ? zeroPosition01 : DafxBiasNetwork::nominalZeroPosition, 0.0, 1.0);
        balancePosition = std::clamp(std::isfinite(balancePosition01)
                                         ? balancePosition01 : DafxBiasNetwork::nominalBalancePosition, 0.0, 1.0);
        timing.setPosition(timePosition);
    }

    DafxSignalStage::Result process(double inputVolts)
    {
        DafxSignalStage::Result result;
        if (fs <= 0.0) return result;

        phiACSmoothed += controlSmooth * (phiAC - phiACSmoothed);
        phiDCSmoothed += controlSmooth * (phiDC - phiDCSmoothed);

        // The sidechain control from the previous sample is fed back to the
        // signal stage, matching Vx(t)=Vsc(t-1)+Vbias in DAFx-12.
        result = signal.process(inputVolts, previousControlVolts,
                                zeroPosition, balancePosition);

        const double feedback = result.finite ? result.outputVolts : 0.0;
        const double sidechainLoadVoltage = sidechainInput.process(feedback);
        previousControlVolts = sidechain.process(sidechainLoadVoltage,
                                                  phiACSmoothed, phiDCSmoothed,
                                                  timing, dt);
        if (!std::isfinite(previousControlVolts)) previousControlVolts = 0.0;
        return result;
    }

    void reset()
    {
        signal.reset();
        sidechainInput.reset();
        sidechain.reset();
        timing.reset(0.0);
        previousControlVolts = 0.0;
    }

    double controlVoltage() const { return previousControlVolts; }
    double sidechainStage3Volts() const { return sidechain.lastStage3(); }
    double rectifierCurrentAmps() const { return sidechain.lastCurrent(); }
    int selectedTimingPosition() const { return timePosition; }

private:
    DafxSignalStage signal;
    DafxInputTransformer sidechainInput;
    DafxSidechain sidechain;
    TimingNetwork timing;
    double fs = 0.0, dt = 0.0, controlSmooth = 0.0;
    double phiAC = 0.0, phiDC = 0.5;
    double phiACSmoothed = 0.0, phiDCSmoothed = 0.5;
    double zeroPosition = DafxBiasNetwork::nominalZeroPosition;
    double balancePosition = DafxBiasNetwork::nominalBalancePosition;
    double previousControlVolts = 0.0;
    int timePosition = 3;
};

} // namespace f670

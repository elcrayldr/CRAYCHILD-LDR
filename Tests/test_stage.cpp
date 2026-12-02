#include "../Source/dsp/PushPullStage.h"
#include "../Source/dsp/Tube6386GE.h"
#include "../Source/dsp/DafxTubePort.h"
#include "../Source/dsp/WDFIdealTransformer.h"
#include "../Source/dsp/WDFAdaptors.h"
#include "../Source/dsp/WDFLinearElements.h"
#include "../Source/dsp/DafxBiasNetwork.h"
#include "../Source/dsp/DafxNonIdealTransformer.h"
#include "../Source/dsp/WDFNodes.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <vector>
using namespace f670;
static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::printf("FAIL: %s\n", msg); ++fails; } else std::printf("ok:   %s\n", msg); } while (0)
static double amp(double dbm) { return std::sqrt(2.0 * 1e-3 * std::pow(10.0, dbm / 10.0) * 600.0); }

struct Table { std::vector<double> g; double dv; };
static Table makeTable(const PushPullStage& s, double vmax, int n) {
    Table t; t.dv = vmax / (n - 1); for (int i = 0; i < n; ++i) t.g.push_back(std::min(s.grDb(i * t.dv), 80.0)); return t;
}
static double lookup(const Table& t, double v) {
    double x = v / t.dv; if (x <= 0) return t.g[0]; size_t i = (size_t)x; if (i + 1 >= t.g.size()) return t.g.back();
    double f = x - i; return t.g[i] * (1 - f) + t.g[i + 1] * f;
}
// static feedback law: CV = max(0, k*A(out) - Vdc); out = in - GR(CV)
static double outDbm(const Table& t, double in, double k, double vdc) {
    double lo = in - 80, hi = in + 1;
    for (int it = 0; it < 80; ++it) { double o = 0.5 * (lo + hi); double f = o - (in - lookup(t, std::max(0.0, k * amp(o) - vdc))); (f > 0 ? hi : lo) = o; }
    return 0.5 * (lo + hi);
}
int main() {
    // Published GE/DAFx remote-cutoff model, kept separate until WDF integration.
    {
        const double i100_0 = Tube6386GE::ip(100.0, 0.0);
        const double i100_m10 = Tube6386GE::ip(100.0, -10.0);
        const double i250_m10 = Tube6386GE::ip(250.0, -10.0);
        const double i250_m20 = Tube6386GE::ip(250.0, -20.0);
        CHECK(std::fabs(i100_0 - 0.01555996735) < 1e-9,
              "GE/DAFx tube model: 100 V, 0 V grid reference point");
        CHECK(std::fabs(i100_m10 - 0.00173214530) < 1e-9,
              "GE/DAFx tube model: 100 V, -10 V grid reference point");
        CHECK(std::fabs(i250_m10 - 0.01986071940) < 1e-9
              && std::fabs(i250_m20 - 0.00787793629) < 1e-9,
              "GE/DAFx tube model: 250 V transfer curve reference points");

        bool monotonicGrid = true, monotonicPlate = true, finite = true;
        for (double va = 50.0; va <= 300.0; va += 10.0) {
            double previous = Tube6386GE::ip(va, 0.0);
            for (double vg = -1.0; vg >= -50.0; vg -= 1.0) {
                const double current = Tube6386GE::ip(va, vg);
                finite = finite && std::isfinite(current) && current >= 0.0;
                if (current > previous) monotonicGrid = false;
                previous = current;
            }
        }
        for (double vg = -50.0; vg <= 0.0; vg += 2.0) {
            double previous = Tube6386GE::ip(50.0, vg);
            for (double va = 60.0; va <= 300.0; va += 10.0) {
                const double current = Tube6386GE::ip(va, vg);
                if (current < previous) monotonicPlate = false;
                previous = current;
            }
        }
        CHECK(finite && monotonicGrid && monotonicPlate,
              "GE/DAFx tube model: finite and monotonic over 0-300 V / -50-0 V");
        CHECK(Tube6386GE::gm(100.0, -16.0) > 0.0
              && Tube6386GE::gp(100.0, -16.0) > 0.0
              && std::isfinite(Tube6386GE::rp(100.0, -16.0)),
              "GE/DAFx tube model: positive gm/gp and finite plate resistance");

        bool derivativeAgreement = true;
        for (double va = 30.0; va <= 280.0; va += 25.0)
            for (double vg = -45.0; vg <= -5.0; vg += 5.0) {
                constexpr double hV = 1.0e-2, hG = 1.0e-3;
                const auto analytic = Tube6386GE::ipAndDerivativesExact(va, vg);
                const double numericGp = (Tube6386GE::ipAndDerivativesExact(va + hV, vg).current
                                        - Tube6386GE::ipAndDerivativesExact(va - hV, vg).current) / (2.0 * hV);
                const double numericGm = (Tube6386GE::ipAndDerivativesExact(va, vg + hG).current
                                        - Tube6386GE::ipAndDerivativesExact(va, vg - hG).current) / (2.0 * hG);
                const double gpError = std::fabs(analytic.gp - numericGp)
                                     / std::max(std::fabs(numericGp), 1.0e-12);
                const double gmError = std::fabs(analytic.gm - numericGm)
                                     / std::max(std::fabs(numericGm), 1.0e-12);
                derivativeAgreement = derivativeAgreement && gpError < 2.0e-4
                                    && gmError < 2.0e-4
                                    && std::fabs(analytic.current - Tube6386GE::ipAndDerivativesExact(va, vg).current) < 1.0e-12;
            }
        CHECK(derivativeAgreement,
              "GE/DAFx tube model: analytic gp/gm agree with finite-difference derivatives");
    }

    // DAFx-12 nonlinear tube port: bounded Newton solve of Eqs. 7–8.
    {
        bool allConverged = true;
        for (double sections : {2.0, 4.0})
            for (double r0 : {10.0, 100.0, 500.0, 1000.0})
                for (double a : {50.0, 100.0, 200.0, 250.0})
                    for (double vg : {0.0, -10.0, -30.0, -50.0}) {
                        const auto result = DafxTubePort::solve(a, vg, r0, sections);
                        allConverged = allConverged && result.converged
                            && std::isfinite(result.vak) && std::isfinite(result.ia)
                            && std::fabs(result.residual) < 1.0e-5;
                    }
        const auto invalid = DafxTubePort::solve(100.0, -10.0, 0.0);
        const auto noRoot = DafxTubePort::solve(400.0, -50.0, 10.0);
        CHECK(allConverged, "DAFx tube port: Newton solve converges for 2- and 4-section configurations");
        CHECK(!invalid.converged && !noRoot.converged,
              "DAFx tube port: invalid resistance and out-of-domain no-root states rejected");
        const double rTube = 100.0;
        const auto connected = DafxTubePort::solveConnected(-10.0, rTube, 4.0,
                                                             -1.0/3.0, 8.0/3.0);
        const double tubeIncident = connected.vak + rTube * connected.ia;
        const double tubeReflected = connected.vak - rTube * connected.ia;
        CHECK(connected.converged
              && std::fabs(connected.reflectedWave - tubeReflected) < 1e-8
              && std::fabs(tubeIncident - ((-1.0/3.0) * tubeReflected + 8.0/3.0)) < 1e-7,
              "DAFx tube port: connected nonlinear port satisfies same-sample affine WDF boundary");

    }

    // WDF ideal transformer: matched-ratio transfer and lossless wave-power conservation.
    {
        double bp = 0.0, bs = 0.0;
        const bool ok = WDFIdealTransformer::scatter(1.0, 0.0, 48600.0, 600.0, 9.0, bp, bs);
        CHECK(ok && std::fabs(bp) < 1.0e-12 && std::fabs(bs - 1.0 / 9.0) < 1.0e-12,
              "WDF transformer: matched 9:1 voltage transfer");
        const double rp = 37.0, rs = 820.0, n = 1.0 / 17.0;
        const double ap = 2.3, as = -0.7;
        WDFIdealTransformer::scatter(ap, as, rp, rs, n, bp, bs);
        const double pin = ap * ap / rp + as * as / rs;
        const double pout = bp * bp / rp + bs * bs / rs;
        const bool invalid = !WDFIdealTransformer::scatter(1.0, 0.0, rp, rs, 0.0, bp, bs);
        CHECK(std::fabs(pin - pout) < 1.0e-12,
              "WDF transformer: scattering conserves wave power for arbitrary port resistances");
        CHECK(invalid, "WDF transformer: invalid turns ratio rejected");
    }

    // WDF two-pass series/parallel adaptors and passive one-port memory elements.
    {
        const double aParent = 1.2, bLeft = 0.8, bRight = -0.3;
        const double rLeft = 23.0, rRight = 91.0;
        const double rSeries = WDFAdaptors::seriesParentResistance(rLeft, rRight);
        const double rParallel = WDFAdaptors::parallelParentResistance(rLeft, rRight);
        double bSeries = 0.0, bParallel = 0.0;
        WDFIncident2 s, p;
        const bool okS = WDFAdaptors::seriesReflected(bLeft, bRight, bSeries)
            && WDFAdaptors::seriesIncident(aParent, bLeft, bRight, rLeft, rRight, s);
        const bool okP = WDFAdaptors::parallelReflected(bLeft, bRight, rLeft, rRight, bParallel)
            && WDFAdaptors::parallelIncident(aParent, bLeft, bRight, rLeft, rRight, p);

        const double eSeries = (aParent*aParent - bSeries*bSeries)/rSeries
            - (s.left*s.left - bLeft*bLeft)/rLeft
            - (s.right*s.right - bRight*bRight)/rRight;
        const double eParallel = (aParent*aParent - bParallel*bParallel)/rParallel
            - (p.left*p.left - bLeft*bLeft)/rLeft
            - (p.right*p.right - bRight*bRight)/rRight;
        CHECK(okS && std::fabs(eSeries) < 1.0e-12,
              "WDF series adaptor: two-pass waves conserve power");
        CHECK(okP && std::fabs(eParallel) < 1.0e-12,
              "WDF parallel adaptor: two-pass waves conserve power");

        const double vP = 0.5 * (aParent + bSeries);
        const double vL = 0.5 * (s.left + bLeft);
        const double vR = 0.5 * (s.right + bRight);
        const double iP = (aParent - bSeries) / (2.0 * rSeries);
        const double iL = (s.left - bLeft) / (2.0 * rLeft);
        const double iR = (s.right - bRight) / (2.0 * rRight);
        CHECK(std::fabs(vP - vL - vR) < 1.0e-12
              && std::fabs(iL - iR) < 1.0e-12
              && std::fabs(iL - iP) < 1.0e-12,
              "WDF series adaptor: parent voltage sum and equal series current");

        const double vpP = 0.5 * (aParent + bParallel);
        const double vpL = 0.5 * (p.left + bLeft);
        const double vpR = 0.5 * (p.right + bRight);
        const double ipP = (aParent - bParallel) / (2.0 * rParallel);
        const double ipL = (p.left - bLeft) / (2.0 * rLeft);
        const double ipR = (p.right - bRight) / (2.0 * rRight);
        CHECK(std::fabs(vpP - vpL) < 1.0e-12
              && std::fabs(vpP - vpR) < 1.0e-12
              && std::fabs(ipP - ipL - ipR) < 1.0e-12,
              "WDF parallel adaptor: common voltage and current sum");

        WDFCapacitor cap; WDFInductor ind;
        CHECK(cap.prepare(1.0e-6, 48000.0) && std::fabs(cap.R - 10.4166666667) < 1.0e-8,
              "WDF capacitor: bilinear port resistance");
        CHECK(ind.prepare(10.0e-3, 48000.0) && std::fabs(ind.R - 960.0) < 1.0e-12,
              "WDF inductor: bilinear port resistance");
        cap.accept(3.0); ind.accept(3.0);
        CHECK(cap.reflected(0.0) == 3.0 && ind.reflected(0.0) == -3.0,
              "WDF reactive elements: delayed wave polarity");
        WDFVoltageSource voltageSource; voltageSource.voltage = 2.0;
        WDFCurrentSource currentSource; currentSource.R = 50.0; currentSource.sourceCurrent = 0.01;
        CHECK(std::fabs(voltageSource.reflected(0.5) - 3.5) < 1.0e-12
              && std::fabs(currentSource.reflected(0.5) - 1.5) < 1.0e-12,
              "WDF sources: Thevenin and Norton reflected-wave equations");
    }

    // Front-panel trimmer mapping from the schematic-derived bias network.
    {
        const double z0 = DafxBiasNetwork::nominalZeroPosition;
        CHECK(std::fabs(DafxBiasNetwork::gridBiasVolts(z0) - (-7.2)) < 1.0e-12
              && std::fabs(DafxBiasNetwork::effectiveControlVoltageOffset(z0)) < 1.0e-12,
              "Dafx bias network: factory ZERO position maps to -7.2 V grid bias");
        CHECK(std::fabs(DafxBiasNetwork::gridBiasVolts(0.0)) < 1.0e-12
              && std::fabs(DafxBiasNetwork::gridBiasVolts(1.0) - (-18.8)) < 1.0e-12,
              "Dafx bias network: ZERO trimmer spans the -18.8 V rail to ground");
        CHECK(std::fabs(DafxBiasNetwork::r11Ohms(0.5) - 705.0) < 1.0e-12
              && std::fabs(DafxBiasNetwork::r21Ohms(0.5) - 705.0) < 1.0e-12
              && std::fabs(DafxBiasNetwork::r11Ohms(0.0) - 655.0) < 1.0e-12
              && std::fabs(DafxBiasNetwork::r21Ohms(0.0) - 755.0) < 1.0e-12
              && std::fabs(DafxBiasNetwork::r11Ohms(1.0) - 755.0) < 1.0e-12
              && std::fabs(DafxBiasNetwork::r21Ohms(1.0) - 655.0) < 1.0e-12,
              "Dafx bias network: BALANCE pot moves the two 705-ohm legs in opposite directions");
    }

    // Internal ideal source: affine same-sample reflection must match its
    // Thevenin equivalent independently of the source port reference R.
    {
        WDFResistor physicalSeriesR;
        WDFVoltageSource internalSource;
        physicalSeriesR.R = 50.0;
        internalSource.R = 50.0; // WDF reference only, not a physical resistor
        internalSource.voltage = 2.0;
        WDFSeriesNode<WDFResistor, WDFVoltageSource> sourceNetwork(physicalSeriesR, internalSource);
        const double gamma = sourceNetwork.reflectionCoefficient();
        const double offset = sourceNetwork.sourceWave();
        const bool solved = sourceNetwork.incident(0.0);
        CHECK(solved && std::fabs(gamma + 1.0/3.0)<1e-12
              && std::fabs(offset - 8.0/3.0)<1e-12
              && std::fabs(sourceNetwork.voltage()-4.0/3.0)<1e-12
              && std::fabs(sourceNetwork.current()+1.0/75.0)<1e-12,
              "internal ideal WDF source: same-sample affine scattering equals 2 V / 50 ohm Thevenin solution");
    }

    // Reflection-free matched ideal transformer tree node.
    {
        WDFResistor secondaryLoad;
        secondaryLoad.R = 100.0;
        WDFMatchedTransformerNode<WDFResistor> transformer(secondaryLoad, 2.0);
        const bool ok = transformer.incident(1.2);
        const double vp = transformer.voltage(), vs = secondaryLoad.voltage();
        const double ip = transformer.current(), is = secondaryLoad.current();
        const double pp = (1.2 * 1.2) / transformer.resistance();
        const double ps = (0.6 * 0.6) / secondaryLoad.resistance();
        CHECK(ok && std::fabs(transformer.resistance() - 400.0) < 1.0e-12
              && std::fabs(vp - 2.0 * vs) < 1.0e-12
              && std::fabs(is - 2.0 * ip) < 1.0e-12
              && std::fabs(pp - ps) < 1.0e-12,
              "WDF matched transformer node: voltage/current ratio and power conserved");
    }

    // WDF tree end-to-end validation against a first-order RC voltage divider.
    {
        WDFResistor seriesR, loadR;
        WDFCapacitor cap;
        seriesR.R = 1000.0; loadR.R = 1000.0;
        const bool prepared = cap.prepare(1.0e-6, 48000.0);
        WDFParallelNode<WDFResistor, WDFCapacitor> shunt(loadR, cap);
        WDFSeriesNode<WDFResistor, decltype(shunt)> network(seriesR, shunt);
        WDFVoltageSource source; source.R = network.resistance();
        source.voltage = 1.0;
        double first = 0.0, last = 0.0;
        bool finite = prepared && network.resistance() > 0.0;
        for (int n = 0; n < 48000; ++n) {
            const double aSource = network.reflected();
            source.incident(aSource);
            finite = network.incident(source.reflected()) && finite;
            last = loadR.voltage();
            if (n == 0) first = last;
            finite = finite && std::isfinite(last);
        }
        CHECK(finite && std::fabs(first - 0.01020408163265) < 1.0e-9
              && std::fabs(last - 0.5) < 1.0e-8,
              "WDF tree: RC source/load step response matches analytic divider and settles");
    }

    // DAFx-12 input-transformer tree smoke test (published parameter set, not original-iron measurement).
    {
        DafxTransformerCoreParams params = DafxTransformerCoreParams::signalInput();
        DafxInputTransformer tableLiteralRatio(9.0);
        DafxInputTransformer inverseRatioCheck(1.0 / 9.0);
        const bool preparedA = tableLiteralRatio.prepare(48000.0, params, 600.0, 1360.0);
        const bool preparedB = inverseRatioCheck.prepare(48000.0, params, 600.0, 1360.0);
        bool finite = preparedA && preparedB;
        double energyA = 0.0, energyB = 0.0, inputEnergy = 0.0;
        for (int n = 0; n < 48000; ++n) {
            const double x = 0.1 * std::sin(2.0 * 3.14159265358979323846 * 997.0 * n / 48000.0);
            const double yA = tableLiteralRatio.process(x);
            const double yB = inverseRatioCheck.process(x);
            finite = finite && std::isfinite(yA) && std::isfinite(yB);
            if (n > 24000) {
                energyA += yA * yA; energyB += yB * yB; inputEnergy += x * x;
            }
        }
        const auto zParallel = [](std::complex<double> a, std::complex<double> b) {
            return a * b / (a + b);
        };
        const auto analyticGain = [&](double turnsRatioNpNs) {
            const double omega = 2.0 * 48000.0 * std::tan(3.14159265358979323846 * 997.0 / 48000.0);
            const std::complex<double> jw(0.0, omega);
            const auto zLoad = zParallel(std::complex<double>(params.secondaryLoad, 0.0),
                1.0 / (jw * params.interwindingCapacitance));
            const auto zSecondary = params.secondaryResistance + jw * params.secondaryLeakageInductance + zLoad;
            const auto zReflected = turnsRatioNpNs * turnsRatioNpNs * zSecondary;
            const auto zMagnetizing = zParallel(std::complex<double>(params.coreLossResistance, 0.0),
                jw * params.magnetizingInductance);
            const auto zParallelPrimary = zParallel(zMagnetizing, zReflected);
            const auto zPrimary = params.primaryResistance + jw * params.primaryLeakageInductance + zParallelPrimary;
            const auto zInput = zParallel(std::complex<double>(1360.0, 0.0), zPrimary);
            const auto hInput = zInput / (600.0 + zInput);
            const auto hPrimary = zParallelPrimary / (params.primaryResistance
                + jw * params.primaryLeakageInductance + zParallelPrimary);
            const auto hSecondary = zLoad / (params.secondaryResistance
                + jw * params.secondaryLeakageInductance + zLoad);
            return std::abs(hInput * hPrimary * (1.0 / turnsRatioNpNs) * hSecondary);
        };
        const double measuredA = std::sqrt(energyA / inputEnergy);
        const double measuredB = std::sqrt(energyB / inputEnergy);
        const double expectedA = analyticGain(9.0);
        const double expectedB = analyticGain(1.0 / 9.0);
        CHECK(finite && energyA > 1.0e-12 && energyB > 1.0e-12
              && std::fabs(measuredA / expectedA - 1.0) < 0.005
              && std::fabs(measuredB / expectedB - 1.0) < 0.005,
              "DAFx input transformer: WDF magnitude matches bilinear-prewarped analysis at paper ratio 9 and inverse-ratio sensitivity check");
    }

    // Input-transformer stability across supported sample rates.
    {
        const auto params = DafxTransformerCoreParams::signalInput();
        bool allRatesFinite = true;
        for (double fs : {44100.0, 48000.0, 88200.0, 96000.0, 192000.0}) {
            DafxInputTransformer transformer(9.0);
            allRatesFinite = transformer.prepare(fs, params, 600.0, 1360.0) && allRatesFinite;
            double energy = 0.0;
            const int count = (int) fs;
            for (int n = 0; n < count; ++n) {
                const double x = 0.1 * std::sin(2.0 * 3.14159265358979323846 * 997.0 * n / fs);
                const double y = transformer.process(x);
                allRatesFinite = allRatesFinite && std::isfinite(y);
                if (n > count / 2) energy += y * y;
            }
            allRatesFinite = allRatesFinite && energy > 1.0e-12;
        }
        CHECK(allRatesFinite,
              "DAFx input transformer: finite, nonzero 997 Hz response from 44.1 to 192 kHz");
    }

    // Sidechain input transformer uses its own DAFx-12 Table 2 parameter set.
    {
        const auto params = DafxTransformerCoreParams::sidechainInput();
        DafxInputTransformer sidechainInput(1.0 / 17.0);
        const bool prepared = sidechainInput.prepare(48000.0, params, 600.0, 1360.0);
        bool finite = prepared;
        double energy = 0.0;
        for (int n = 0; n < 48000; ++n) {
            const double x = 0.1 * std::sin(2.0 * 3.14159265358979323846 * 997.0 * n / 48000.0);
            const double y = sidechainInput.process(x);
            finite = finite && std::isfinite(y);
            if (n > 24000) energy += y * y;
        }
        CHECK(finite && energy > 1.0e-12,
              "DAFx sidechain input transformer: finite 997 Hz transfer");
    }

    // Signal output transformer core with a matched source port and 600-ohm load.
    {
        DafxNonIdealTransformerCore outputTransformer(1.0 / 9.0);
        const auto params = DafxTransformerCoreParams::signalOutput(600.0);
        const bool prepared = outputTransformer.prepare(48000.0, params);
        WDFVoltageSource source;
        source.R = outputTransformer.inputResistance();
        bool finite = prepared;
        double energy = 0.0;
        for (int n = 0; n < 48000; ++n) {
            const double x = 0.1 * std::sin(2.0 * 3.14159265358979323846 * 997.0 * n / 48000.0);
            const double aSource = outputTransformer.reflected();
            source.voltage = x;
            source.incident(aSource);
            finite = outputTransformer.incident(source.reflected()) && finite;
            const double y = outputTransformer.outputVoltage();
            finite = finite && std::isfinite(y);
            if (n > 24000) energy += y * y;
        }
        CHECK(finite && energy > 1.0e-12,
              "DAFx signal output transformer: finite 997 Hz transfer into 600 ohms");
    }

    // 1. Tube fit vs reissue datasheet points
    double vg0 = -9.6e-3 * 200.0;
    double ip = Tube6386::ip(100, vg0), gm = Tube6386::gm(100, vg0), rp = 1.0 / Tube6386::gp(100, vg0), gm16 = Tube6386::gm(100, -16);
    std::printf("tube @100V: Ip %.2f mA gm %.0f uS rp %.0f ohm mu %.1f gm(-16V) %.0f uS\n", ip * 1e3, gm * 1e6, rp, gm * rp, gm16 * 1e6);
    CHECK(std::fabs(ip - 9.6e-3) / 9.6e-3 < 0.15, "tube: Ip within 15% of reissue typical");
    CHECK(std::fabs(gm - 4000e-6) / 4000e-6 < 0.05, "tube: gm within 5%");
    CHECK(std::fabs(rp - 4250) / 4250 < 0.10, "tube: rp within 10%");
    CHECK(std::fabs(gm16 - 100e-6) / 100e-6 < 0.10, "tube: gm at -16 V within 10% (remote cutoff)");
    // 2. Operating point sanity
    PushPullStage s; auto o = s.operatingPoint(0);
    std::printf("op: Ip_side %.1f mA Vp %.0f V Vg %.1f V, plate dissipation/section %.2f W\n", o.ipSide * 1e3, o.vp, o.vg, o.vp * o.ipSide / 4);
    CHECK(o.vp * o.ipSide / 4 < 1.6, "stage: section dissipation at idle is below ~1.5 W");
    // 3. GR monotonic and finite
    bool mono = true; double prev = -1; for (int i = 0; i <= 400; ++i) { double g = s.grDb(i * 0.25); if (!std::isfinite(g) || g < prev - 1e-9) mono = false; prev = g; }
    CHECK(mono, "stage: gain reduction increases monotonically with control voltage");
    std::printf("GR at Vcv 10,20,30,40 V: %.1f %.1f %.1f %.1f dB\n", s.grDb(10), s.grDb(20), s.grDb(30), s.grDb(40));
    // 4. Closed loop vs manual curve 3 (digitized by eye, +-0.3 dB), k and Vdc fitted offline
    Table t = makeTable(s, 160, 641);
    const double k = 51.5, vdc = 68.5;
    const double ref[][2] = { {-5,-5.0},{0,-0.1},{2,1.6},{3,2.3},{5,3.1},{7.5,3.9},{10,4.5},{12.5,5.0},{15,5.4},{17.5,5.7},{20,5.9},{24,6.0} };
    double se = 0, mx = 0; for (auto& r : ref) { double y = outDbm(t, r[0], k, vdc); double e = y - r[1]; se += e * e; mx = std::max(mx, std::fabs(e)); std::printf("in %5.1f  model %6.2f  manual %6.2f\n", r[0], y, r[1]); }
    double rms = std::sqrt(se / 12);
    std::printf("curve3 RMS %.2f dB, max %.2f dB\n", rms, mx);
    CHECK(rms < 0.35, "loop: factory curve 3 reproduced within 0.35 dB RMS (CALIBRATED, 2 free parameters)");
    CHECK(std::fabs(outDbm(t, -10, k, vdc) + 10) < 0.05, "loop: below threshold the stage is unity (curve 1)");
    // 5. Meter source falls with control voltage
    CHECK(s.meterCurrentSide(30) < s.meterCurrentSide(0), "meter: side plate current decreases as control voltage rises");
    PushPullStage meterModel;
    CHECK(std::fabs(meterModel.meterCurrentZero(0.0)) < 1e-12,
          "meter: ZERO position reads zero when the two plate-current banks are balanced");
    meterModel.balanceOhms = 25.0;
    const double bankA = meterModel.meterCurrentSide(0.0, 0);
    const double bankB = meterModel.meterCurrentSide(0.0, 1);
    CHECK(std::fabs(bankA - bankB) > 1e-6,
          "meter: internal BALANCE trim produces different readings in the two BAL positions");
    CHECK(std::fabs(meterModel.meterCurrentZero(0.0) - (bankA - bankB)) < 1e-12,
          "meter: ZERO position reads the differential between the two plate-current banks");
    CHECK(std::fabs(meterModel.meterReading(0.0, 0) - 1.0) < 1e-12
          && std::fabs(meterModel.meterReading(0.0, 1) - meterModel.meterCurrentZero(0.0) / meterModel.meterCurrentSide(0.0, 0)) < 1e-12
          && std::fabs(meterModel.meterReading(0.0, 2) - bankB / meterModel.meterCurrentSide(0.0, 0)) < 1e-12,
          "meter: BAL/ZERO/BAL selector returns the correct normalised bank readings");
    CHECK(std::fabs(meterModel.meterReading(0.0, 1, 0.1) - (meterModel.meterCurrentZero(0.0) / meterModel.meterCurrentSide(0.0, 0) - 0.1)) < 1e-12,
          "meter: internal ZERO trim nulls the differential reading");
    std::printf("\n%s (%d failures)\n", fails ? "FAILED" : "ALL PASSED", fails); return fails;
}

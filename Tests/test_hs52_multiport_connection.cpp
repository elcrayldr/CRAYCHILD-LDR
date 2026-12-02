#include "../Source/dsp/Hs52CoupledWindingModel.h"
#include "../Source/dsp/WDFThreePortConnection.h"
#include "../Source/dsp/WDFLinearElements.h"
#include <array>
#include <cmath>
#include <cstdio>
using namespace f670;
static int failures = 0;
#define CHECK(c, m) do { if (!(c)) { std::printf("FAIL: %s\n", m); ++failures; } else std::printf("ok: %s\n", m); } while (0)

int main()
{
    Hs52CoupledWindingModel transformer;
    Hs52CoupledWindingModel::Parameters parameters;
    // Leakage is a synthetic numerical fixture only; Triad does not publish it.
    parameters.leakageInductanceH = { 1.0e-6, 1.0e-6, 1.0e-6 };
    CHECK(transformer.prepare(48000.0, parameters),
          "prepare shared HS-52 transformer for three-port WDF connection");

    WDFVoltageSource pushDrive;
    WDFResistor pullTermination, secondaryLoad;
    pushDrive.R = 1200.0;       // WDF reference resistance, not a physical series resistor
    pullTermination.R = 1200.0; // external primary-side termination
    secondaryLoad.R = 600.0;    // manufacturer 600-ohm secondary load
    WDFThreePortConnection< Hs52CoupledWindingModel,
                            WDFVoltageSource, WDFResistor, WDFResistor >
        connection(transformer, pushDrive, pullTermination, secondaryLoad);

    auto referenceModel = transformer;
    bool valid = true;
    double secondaryEnergy = 0.0;
    constexpr double fs = 48000.0;
    constexpr double frequency = 997.0;
    for (int n = 0; n < 4096; ++n)
    {
        pushDrive.voltage = 0.8 * std::sin(2.0 * 3.14159265358979323846
                                           * frequency * n / fs);
        const bool stepped = connection.step();
        valid = valid && stepped
            && std::isfinite(pushDrive.portVoltage())
            && std::isfinite(pushDrive.current())
            && std::isfinite(pullTermination.voltage())
            && std::isfinite(secondaryLoad.voltage())
            && std::isfinite(secondaryLoad.current());
        secondaryEnergy += secondaryLoad.voltage() * secondaryLoad.voltage();

        const auto& a = connection.incidentWaves();
        const auto& b = connection.reflectedWaves();
        Hs52CoupledWindingModel::Vector terminalV {}, wdfCurrent {}, referenceCurrent {};
        const Hs52CoupledWindingModel::Vector refs { 1200.0, 1200.0, 600.0 };
        for (std::size_t k = 0; k < 3; ++k)
        {
            terminalV[k] = 0.5 * (a[k] + b[k]);
            wdfCurrent[k] = (a[k] - b[k]) / (2.0 * refs[k]);
        }
        const bool referenceOk = referenceModel.process(terminalV, referenceCurrent);
        valid = valid && referenceOk;
        for (std::size_t k = 0; k < 3; ++k)
            valid = valid && std::fabs(wdfCurrent[k] - referenceCurrent[k]) < 1.0e-8;

        // The outgoing load waves must close the algebraic interconnection.
        valid = valid && std::fabs(pushDrive.reflected() - a[0]) < 1.0e-8
                     && std::fabs(pullTermination.reflected() - a[1]) < 1.0e-8
                     && std::fabs(secondaryLoad.reflected() - a[2]) < 1.0e-8;
    }

    CHECK(valid, "three-port connection closes all waves and matches the terminal-voltage state solve");
    CHECK(secondaryEnergy > 1.0e-6,
          "shared secondary transfers non-zero energy into its single 600-ohm load");
    CHECK(std::fabs(pushDrive.portVoltage() - pushDrive.voltage) < 1.0e-12,
          "ideal drive retains its instantaneous source voltage");

    // Invalid active reflection coefficients beyond the passive WDF bound are rejected.
    struct InvalidPort
    {
        double resistance() const { return 100.0; }
        double reflectionCoefficient() const { return 1.01; }
        double sourceWave() const { return 0.0; }
        void incident(double) {}
    } invalid;
    WDFResistor validLoadA, validLoadB;
    Hs52CoupledWindingModel invalidModel;
    CHECK(invalidModel.prepare(fs, parameters), "prepare invalid-input rejection fixture");
    WDFThreePortConnection<Hs52CoupledWindingModel, InvalidPort, WDFResistor, WDFResistor>
        invalidConnection(invalidModel, invalid, validLoadA, validLoadB);
    CHECK(!invalidConnection.step(), "reject non-passive WDF reflection coefficient");

    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}

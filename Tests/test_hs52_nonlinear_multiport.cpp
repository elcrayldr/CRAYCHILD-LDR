#include "../Source/dsp/Hs52CoupledWindingModel.h"
#include "../Source/dsp/WDFThreePortNonlinearConnection.h"
#include <cmath>
#include <cstdio>
using namespace f670;

struct SmoothNonlinearLoad
{
    double R = 1200.0;
    double lastIncident = 0.0;
    double lastReflected = 0.0;
    double bias = 0.12;
    double resistance() const { return R; }
    double reflected(double incident) const
    {
        return bias + 0.22 * std::tanh(incident / 180.0);
    }
    double reflectionDerivative(double incident) const
    {
        const double t = std::tanh(incident / 180.0);
        return (0.22 / 180.0) * (1.0 - t * t);
    }
    bool incident(double wave)
    {
        if (!std::isfinite(wave)) return false;
        lastIncident = wave;
        lastReflected = reflected(wave);
        return true;
    }
};

struct LinearTermination
{
    double R = 1200.0;
    double lastIncident = 0.0;
    double resistance() const { return R; }
    double reflected(double) const { return 0.0; }
    double reflectionDerivative(double) const { return 0.0; }
    bool incident(double wave) { lastIncident = wave; return std::isfinite(wave); }
};

static int failures = 0;
#define CHECK(c, m) do { if (!(c)) { std::printf("FAIL: %s\n", m); ++failures; } else std::printf("ok: %s\n", m); } while (0)

int main()
{
    Hs52CoupledWindingModel transformer;
    Hs52CoupledWindingModel::Parameters parameters;
    parameters.leakageInductanceH = { 1.0e-6, 1.0e-6, 1.0e-6 };
    CHECK(transformer.prepare(48000.0, parameters),
          "prepare shared-core transformer for nonlinear WDF connection");

    SmoothNonlinearLoad nonlinearLoad;
    LinearTermination pullTermination, secondaryLoad;
    secondaryLoad.R = 600.0;
    WDFThreePortNonlinearConnection<Hs52CoupledWindingModel,
        SmoothNonlinearLoad, LinearTermination, LinearTermination>
        connection(transformer, nonlinearLoad, pullTermination, secondaryLoad);
    CHECK(connection.prepare(), "cache constant scattering matrix before audio processing");

    auto referenceModel = transformer;
    bool valid = true;
    double secondaryEnergy = 0.0;
    constexpr double fs = 48000.0;
    for (int n = 0; n < 2048; ++n)
    {
        nonlinearLoad.bias = 0.12 * std::sin(2.0 * 3.14159265358979323846 * 997.0 * n / fs);
        valid = connection.step() && valid;
        const auto& a = connection.incidentWaves();
        const auto& b = connection.reflectedWaves();
        valid = valid && connection.residualNorm() <= 1.0e-9
                     && connection.iterations() > 0
                     && std::fabs(a[0] - nonlinearLoad.reflected(b[0])) < 1.0e-8
                     && std::fabs(a[1] - pullTermination.reflected(b[1])) < 1.0e-8
                     && std::fabs(a[2] - secondaryLoad.reflected(b[2])) < 1.0e-8;

        Hs52CoupledWindingModel::Vector voltage {}, wdfCurrent {}, referenceCurrent {};
        const Hs52CoupledWindingModel::Vector refs {
            nonlinearLoad.R, pullTermination.R, secondaryLoad.R
        };
        for (std::size_t k = 0; k < 3; ++k)
        {
            voltage[k] = 0.5 * (a[k] + b[k]);
            wdfCurrent[k] = (a[k] - b[k]) / (2.0 * refs[k]);
        }
        valid = valid && referenceModel.process(voltage, referenceCurrent);
        for (std::size_t k = 0; k < 3; ++k)
            valid = valid && std::fabs(wdfCurrent[k] - referenceCurrent[k]) < 1.0e-8;
        secondaryEnergy += voltage[2] * voltage[2];
    }

    CHECK(valid, "same-sample nonlinear closure converges and advances transformer state once");
    CHECK(secondaryEnergy > 1.0e-8 && std::isfinite(secondaryEnergy),
          "nonlinear push branch transfers measurable energy to the common secondary load");
    CHECK(connection.iterations() <= 16,
          "damped Newton solve respects its fixed iteration budget");

    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}

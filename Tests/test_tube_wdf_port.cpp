#include "../Source/dsp/DafxTubePort.h"
#include <cmath>
#include <cstdio>
using namespace f670;

int main()
{
    int failures = 0;
    auto check = [&](bool condition, const char* message)
    {
        std::printf("%s: %s\n", condition ? "PASS" : "FAIL", message);
        if (!condition) ++failures;
    };

    check(Tube6386GE::prepareLookup(), "6386 lookup prepared before evaluation");
    DafxTubeWdfPort tube(1200.0, -10.0, 4.0);
    bool allFinite = true;
    bool allConverged = true;
    bool derivativeAccurate = true;
    bool hasCurrent = false;

    for (double incident = 40.0; incident <= 260.0; incident += 10.0)
    {
        const double reflected = tube.reflected(incident);
        const double analytic = tube.reflectionDerivative(incident);
        constexpr double h = 1.0e-3;
        const double numeric = (tube.reflected(incident + h)
                              - tube.reflected(incident - h)) / (2.0 * h);
        allFinite = allFinite && std::isfinite(reflected) && std::isfinite(analytic)
                             && std::isfinite(numeric);
        derivativeAccurate = derivativeAccurate
                          && std::fabs(analytic - numeric) < 2.0e-4;
        if (std::isfinite(reflected))
        {
            const bool committed = tube.incident(incident);
            allConverged = allConverged && committed && tube.lastResult().converged
                           && std::fabs(tube.lastResult().reflectedWave - reflected) < 1.0e-10
                           && std::fabs(tube.lastResult().residual) < 1.0e-5;
            hasCurrent = hasCurrent || tube.lastResult().ia > 1.0e-7;
        }
        else
            allConverged = false;
    }

    check(allFinite, "6386 bank reflection and derivative remain finite over the plate-wave sweep");
    check(allConverged, "each reflected-wave sample converges and commits without stateful trial evaluations");
    check(derivativeAccurate, "analytic d(reflected)/d(incident) matches central finite difference");
    check(hasCurrent, "four-section 6386 bank produces non-zero plate current");

    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}

#include "../Source/dsp/WDFSharedPushPullTransformer.h"
#include <array>
#include <cmath>
#include <cstdio>

using namespace f670;
static int failures = 0;
#define CHECK(c, m) do { if (!(c)) { std::printf("FAIL: %s\n", m); ++failures; } else std::printf("ok: %s\n", m); } while (0)

int main()
{
    WDFSharedPushPullTransformer transformer(2.8);
    const std::array<double, 3> r { 1200.0, 1200.0, 600.0 };
    std::array<double, 3> b {};

    // A valid ideal multiport must conserve instantaneous power for arbitrary
    // incident waves and unequal port reference resistances.
    const std::array<double, 3> a1 { 0.8, -0.3, 0.12 };
    bool ok = transformer.scatter(a1, r, b);
    double power = 0.0;
    for (int i = 0; i < 3; ++i)
    {
        const double v = 0.5 * (a1[i] + b[i]);
        const double current = (a1[i] - b[i]) / (2.0 * r[i]);
        power += v * current;
    }
    CHECK(ok && std::fabs(power) < 1.0e-12,
          "shared three-winding transformer conserves instantaneous power");

    // With equal and opposite primary excitation and no secondary incident
    // wave, the secondary sees the sum of the two correctly phased halves.
    const std::array<double, 3> pushOnly { 1.0, 0.0, 0.0 };
    const std::array<double, 3> pullOnly { 0.0, -1.0, 0.0 };
    std::array<double, 3> bp {}, bm {};
    ok = transformer.scatter(pushOnly, r, bp)
      && transformer.scatter(pullOnly, r, bm);
    CHECK(ok && std::fabs(bp[2] - bm[2]) < 1.0e-12
          && std::fabs(bp[2]) > 1.0e-6,
          "push and pull halves couple to the same secondary with opposing winding dots");

    // Equal common-mode excitation in the two primary halves must cancel at
    // the secondary for the centre-tapped winding orientation.
    const std::array<double, 3> commonMode { 1.0, 1.0, 0.0 };
    std::array<double, 3> bc {};
    ok = transformer.scatter(commonMode, r, bc);
    CHECK(ok && std::fabs(bc[2]) < 1.0e-12,
          "centre-tapped primary rejects equal common-mode excitation");

    std::array<double, 3> invalid {};
    const std::array<double, 3> badR { 1200.0, 0.0, 600.0 };
    CHECK(!transformer.scatter(a1, badR, invalid),
          "invalid WDF port resistance is rejected without NaN propagation");
    CHECK(transformer.setTurnsRatio(2.8) && !transformer.setTurnsRatio(0.0),
          "turns ratio accepts positive values and rejects non-physical values");

    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}

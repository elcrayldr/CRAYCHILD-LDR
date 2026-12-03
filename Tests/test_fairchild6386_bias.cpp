#include "../Source/dsp/Fairchild6386BankBiasSolver.h"
#include <cmath>
#include <cstdio>
using namespace f670;

static int failures = 0;
#define CHECK(c, m) do { if (!(c)) { std::printf("FAIL: %s\\n", m); ++failures; } else std::printf("ok: %s\\n", m); } while (0)

int main()
{
    CHECK(Tube6386GE::prepareLookup(), "GE 6386 lookup is initialized before bias solve");

    Fairchild6386BankBiasSolver::Parameters p;
    p.gridReturnVolts = -5.0; // provisional test point, not a claimed factory calibration
    const auto nominal = Fairchild6386BankBiasSolver::solve(p);
    CHECK(nominal.converged && std::fabs(nominal.residualAmps) < 1.0e-8,
          "four-section GE 6386 bank DC operating point converges");
    CHECK(nominal.plateVolts > 0.0 && nominal.plateVolts < p.plateSupplyVolts
          && nominal.gridCathodeVolts < 0.0 && nominal.bankCurrentAmps > 0.0,
          "operating point has physical plate voltage, positive current and negative Vgk");
    CHECK(nominal.sectionCurrentAmps > 0.0
          && std::fabs(nominal.bankCurrentAmps
                       - nominal.sectionCurrentAmps * p.parallelSections) < 1.0e-12,
          "bank current is distributed across four parallel triode sections");
    CHECK(nominal.insidePublishedRatings,
          "provisional test point remains below GE per-section 18 mA and 1.5 W limits");

    auto moreNegative = p;
    moreNegative.gridReturnVolts = -10.0;
    const auto reduced = Fairchild6386BankBiasSolver::solve(moreNegative);
    CHECK(reduced.converged && reduced.bankCurrentAmps < nominal.bankCurrentAmps
          && reduced.sectionPlateDissipationWatts < nominal.sectionPlateDissipationWatts,
          "more-negative grid return reduces bank current and plate dissipation");

    auto unbalanced = p;
    unbalanced.cathodeResistanceOhms += 50.0;
    const auto sideB = Fairchild6386BankBiasSolver::solve(unbalanced);
    CHECK(sideB.converged && sideB.bankCurrentAmps < nominal.bankCurrentAmps,
          "a higher cathode-leg resistance produces a lower-current bank");

    auto invalid = p;
    invalid.parallelSections = 0.0;
    CHECK(!Fairchild6386BankBiasSolver::solve(invalid).converged,
          "invalid tube-bank configuration is rejected");
    invalid = p;
    invalid.gridReturnVolts = 2.0;
    CHECK(!Fairchild6386BankBiasSolver::solve(invalid).converged,
          "grid voltage outside the GE data domain is rejected");

    std::printf("%d failure(s)\\n", failures);
    return failures == 0 ? 0 : 1;
}

#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace f670 {

// GE 6386 single-section remote-cutoff law from DAFx-12 Eq. 1 / Table 1,
// fitted to GE ET-T1113 (8-54) transfer curves at 100–300 V.
// The exact analytic law is retained as the reference; the real-time path
// uses a precomputed bicubic table with a tested interpolation error.
struct Tube6386GE
{
    static constexpr double p1 = 3.981e-8;
    static constexpr double p2 = 2.383;
    static constexpr double p3 = 0.5;
    static constexpr double p4 = 0.1;
    static constexpr double p5 = 1.8;
    static constexpr double p6 = 0.5;
    static constexpr double p7 = -0.03922;
    static constexpr double p8 = 0.2;

    static constexpr double minPlateVoltage = 0.0;
    static constexpr double maxPlateVoltage = 300.0;
    static constexpr double minGridVoltage = -50.0;
    static constexpr double maxGridVoltage = 0.0;

    struct CurrentAndDerivatives
    {
        double current = 0.0;
        double gp = 0.0;
        double gm = 0.0;
    };

    static constexpr int plateIntervals = 300; // 1 V grid
    static constexpr int gridIntervals = 200;  // 0.25 V grid
    static constexpr int gridCount = gridIntervals + 1;

    struct LookupTable
    {
        std::array<CurrentAndDerivatives,
                   static_cast<std::size_t>(plateIntervals + 1) * gridCount> values {};
    };

    // Call from processor/stage prepare, never from the audio callback.
    static bool prepareLookup()
    {
        (void) lookupTable();
        return true;
    }

    // Exact analytic reference, retained for regression tests and edge fallback.
    static CurrentAndDerivatives ipAndDerivativesExact(double vak, double vgk)
    {
        if (!std::isfinite(vak) || !std::isfinite(vgk) || vak <= 0.0)
            return {};

        const double va = std::clamp(vak, minPlateVoltage, maxPlateVoltage);
        const double vg = std::clamp(vgk, minGridVoltage, maxGridVoltage);
        const double gridTerm = p3 - p4 * vg;
        if (gridTerm <= 0.0)
            return {};

        const double exponent = std::clamp(p7 * va - p8 * vg, -80.0, 80.0);
        const double expTerm = std::exp(exponent);
        const double expDen = p6 + expTerm;
        const double denominator = std::pow(gridTerm, p5) * expDen;
        if (!std::isfinite(denominator) || denominator <= 0.0)
            return {};

        const double current = p1 * std::pow(va, p2) / denominator;
        if (!std::isfinite(current) || current <= 0.0)
            return {};

        const double plateSlope = (vak >= maxPlateVoltage)
            ? 0.0
            : current * (p2 / va - p7 * expTerm / expDen);
        const double gridSlope = current * (p5 * p4 / gridTerm + p8 * expTerm / expDen);
        return { current, std::max(0.0, plateSlope), std::max(0.0, gridSlope) };
    }

    // Fast bicubic interpolation in the tube's normal operating domain.
    // Outside the interior table region, use the exact law to avoid edge
    // extrapolation. This keeps the audio path deterministic and allocation-free.
    static CurrentAndDerivatives ipAndDerivatives(double vak, double vgk)
    {
        if (!std::isfinite(vak) || !std::isfinite(vgk) || vak <= 0.0)
            return {};

        const double va = std::clamp(vak, minPlateVoltage, maxPlateVoltage);
        const double vg = std::clamp(vgk, minGridVoltage, maxGridVoltage);
        if (va < 1.0 || va > 299.0 || vg < -49.5 || vg > -0.5)
            return ipAndDerivativesExact(vak, vgk);

        const auto& table = lookupTable();
        const int i = std::clamp(static_cast<int>(std::floor(va)), 1, 298);
        const double tx = va - static_cast<double>(i);
        const double gridPosition = (vg - minGridVoltage) * 4.0;
        const int j = std::clamp(static_cast<int>(std::floor(gridPosition)), 1, 198);
        const double ty = gridPosition - static_cast<double>(j);

        CurrentAndDerivatives rows[4] {};
        for (int row = 0; row < 4; ++row)
        {
            const auto& p0 = table.values[index(i + row - 1, j - 1)];
            const auto& p1v = table.values[index(i + row - 1, j)];
            const auto& p2v = table.values[index(i + row - 1, j + 1)];
            const auto& p3v = table.values[index(i + row - 1, j + 2)];
            rows[row].current = catmullRom(p0.current, p1v.current, p2v.current, p3v.current, ty);
            rows[row].gp = catmullRom(p0.gp, p1v.gp, p2v.gp, p3v.gp, ty);
            rows[row].gm = catmullRom(p0.gm, p1v.gm, p2v.gm, p3v.gm, ty);
        }

        return {
            std::max(0.0, catmullRom(rows[0].current, rows[1].current, rows[2].current, rows[3].current, tx)),
            std::max(0.0, catmullRom(rows[0].gp, rows[1].gp, rows[2].gp, rows[3].gp, tx)),
            std::max(0.0, catmullRom(rows[0].gm, rows[1].gm, rows[2].gm, rows[3].gm, tx))
        };
    }

    static double ip(double vak, double vgk) { return ipAndDerivatives(vak, vgk).current; }
    static double gm(double vak, double vgk) { return ipAndDerivatives(vak, vgk).gm; }
    static double gp(double vak, double vgk) { return ipAndDerivatives(vak, vgk).gp; }
    static double rp(double vak, double vgk)
    {
        const double conductance = gp(vak, vgk);
        return conductance > 1.0e-12 ? 1.0 / conductance : 1.0e12;
    }

private:
    static constexpr std::size_t index(int plateIndex, int gridIndex)
    {
        return static_cast<std::size_t>(plateIndex) * gridCount
             + static_cast<std::size_t>(gridIndex);
    }

    static double catmullRom(double p0, double p1v, double p2v, double p3v, double t)
    {
        const double t2 = t * t;
        const double t3 = t2 * t;
        return 0.5 * ((2.0 * p1v) + (-p0 + p2v) * t
             + (2.0 * p0 - 5.0 * p1v + 4.0 * p2v - p3v) * t2
             + (-p0 + 3.0 * p1v - 3.0 * p2v + p3v) * t3);
    }

    static LookupTable& lookupTable()
    {
        static LookupTable table {};
        static const bool initialized = [&table]()
        {
            for (int i = 0; i <= plateIntervals; ++i)
            {
                const double va = static_cast<double>(i);
                for (int j = 0; j <= gridIntervals; ++j)
                {
                    const double vg = minGridVoltage + 0.25 * static_cast<double>(j);
                    table.values[index(i, j)] = ipAndDerivativesExact(va, vg);
                }
            }
            return true;
        }();
        (void) initialized;
        return table;
    }
};

} // namespace f670

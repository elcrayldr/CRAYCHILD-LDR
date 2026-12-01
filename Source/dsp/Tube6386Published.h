#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <mutex>

// Published GE-curve-fitted 6386 remote-cutoff model.
// Source: P. Raffensperger, "Toward a Wave Digital Filter Model of the
// Fairchild 670 Limiter", DAFx-12 (2012), Eq. (1), Table 1.
// This is an independently implemented equation, not copied source code.
// The paper reports fitting the GE ET-T1113 characteristics. It is a
// static anode-current model; it does not include grid current, capacitances,
// heater effects, tube spread, noise, ageing or thermal memory.
namespace f670 {
struct Tube6386Published {
    static constexpr double p1 = 3.981e-8;
    static constexpr double p2 = 2.383;
    static constexpr double p3 = 0.5;
    static constexpr double p4 = 0.1;
    static constexpr double p5 = 1.8;
    static constexpr double p6 = 0.5;
    static constexpr double p7 = -0.03922;
    static constexpr double p8 = 0.2;

    // Vak: anode-to-cathode voltage (V); Vgk: grid-to-cathode voltage (V).
    // Returns anode current in amperes.
    static double ip(double vak, double vgk) noexcept {
        if (!std::isfinite(vak) || !std::isfinite(vgk) || vak <= 0.0)
            return 0.0;
        const double v = std::clamp(vak, 0.0, 600.0);
        const double g = std::clamp(vgk, -120.0, 5.0);
        const double base = std::max(p3 - p4 * g, 1.0e-9);
        const double exponent = std::clamp(p7 * v - p8 * g, -80.0, 80.0);
        const double denominator = std::pow(base, p5) * (p6 + std::exp(exponent));
        const double current = p1 * std::pow(v, p2) / denominator;
        return std::isfinite(current) ? std::max(0.0, current) : 0.0;
    }

    static constexpr int kVakSteps = 601; // 0..600 V, 1 V spacing
    static constexpr int kVgkSteps = 501; // -120..+5 V, 0.25 V spacing

    static void prepareLookup() {
        std::call_once(lookupOnce(), [] {
            auto& t = lookupTable();
            for (int v = 0; v < kVakSteps; ++v)
                for (int g = 0; g < kVgkSteps; ++g)
                    t[static_cast<std::size_t>(v) * kVgkSteps + g] =
                        ip(static_cast<double>(v), -120.0 + 0.25 * g);
            lookupReady().store(true, std::memory_order_release);
        });
    }

    // Bilinear lookup and derivatives for the real-time tube-bank solver.
    // The four table samples provide current, gm and gp in one interpolation.
    static void ipGmGpFast(double vak, double vgk,
                           double& current, double& gmValue, double& gpValue) noexcept {
        if (!std::isfinite(vak) || !std::isfinite(vgk) || vak <= 0.0) {
            current = gmValue = gpValue = 0.0;
            return;
        }
        const double v = std::clamp(vak, 0.0, 600.0);
        const double g = std::clamp(vgk, -120.0, 5.0);
        if (!lookupReady().load(std::memory_order_acquire)) {
            current = ip(v, g);
            gmValue = gm(v, g);
            gpValue = gp(v, g);
            return;
        }

        const int vi = std::min(static_cast<int>(v), kVakSteps - 2);
        const double vf = v - static_cast<double>(vi);
        const double gy = (g + 120.0) * 4.0;
        const int gi = std::min(static_cast<int>(gy), kVgkSteps - 2);
        const double gf = gy - static_cast<double>(gi);
        const auto& t = lookupTable();
        const auto at = [&](int vIndex, int gIndex) {
            return t[static_cast<std::size_t>(vIndex) * kVgkSteps + gIndex];
        };
        const double a00 = at(vi, gi);
        const double a10 = at(vi + 1, gi);
        const double a01 = at(vi, gi + 1);
        const double a11 = at(vi + 1, gi + 1);
        const double row0 = a00 * (1.0 - vf) + a10 * vf;
        const double row1 = a01 * (1.0 - vf) + a11 * vf;
        current = row0 * (1.0 - gf) + row1 * gf;
        gpValue = (a10 - a00) * (1.0 - gf) + (a11 - a01) * gf;
        gmValue = 4.0 * ((a01 - a00) * (1.0 - vf) + (a11 - a10) * vf);
    }

    static double ipFast(double vak, double vgk) noexcept {
        double current = 0.0, gmValue = 0.0, gpValue = 0.0;
        ipGmGpFast(vak, vgk, current, gmValue, gpValue);
        return current;
    }

    static double gm(double vak, double vgk) noexcept {
        constexpr double d = 1.0e-3;
        return (ip(vak, vgk + d) - ip(vak, vgk - d)) / (2.0 * d);
    }

    static double gp(double vak, double vgk) noexcept {
        constexpr double d = 1.0e-2;
        const double lo = std::max(0.0, vak - d);
        const double hi = vak + d;
        return (ip(hi, vgk) - ip(lo, vgk)) / (hi - lo);
    }
private:
    static std::array<double, kVakSteps * kVgkSteps>& lookupTable() noexcept {
        static std::array<double, kVakSteps * kVgkSteps> table{};
        return table;
    }

    static std::atomic<bool>& lookupReady() noexcept {
        static std::atomic<bool> ready{ false };
        return ready;
    }

    static std::once_flag& lookupOnce() noexcept {
        static std::once_flag flag;
        return flag;
    }

};
}

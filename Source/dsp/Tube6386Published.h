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

    // Bilinear lookup for the real-time tube-bank solver. The table is built
    // once, thread-safely, and should be warmed from prepareToPlay() before
    // the audio thread starts. In the normal 6386 operating region, the
    // 1 V / 0.25 V grid gives sub-0.2% relative interpolation error.
    static double ipFast(double vak, double vgk) noexcept {
        if (!std::isfinite(vak) || !std::isfinite(vgk) || vak <= 0.0)
            return 0.0;
        const double v = std::clamp(vak, 0.0, 600.0);
        const double g = std::clamp(vgk, -120.0, 5.0);
        const double vx = v;
        const int vi = std::min(static_cast<int>(vx), kVakSteps - 2);
        const double vf = vx - static_cast<double>(vi);
        const double gy = (g + 120.0) * 4.0;
        const int gi = std::min(static_cast<int>(gy), kVgkSteps - 2);
        const double gf = gy - static_cast<double>(gi);
        if (!lookupReady().load(std::memory_order_acquire))
            return ip(v, g); // safe fallback if a caller forgot prepareLookup()
        const auto& t = lookupTable();
        const auto at = [&](int vIndex, int gIndex) {
            return t[static_cast<std::size_t>(vIndex) * kVgkSteps + gIndex];
        };
        const double a = at(vi, gi) * (1.0 - vf) + at(vi + 1, gi) * vf;
        const double b = at(vi, gi + 1) * (1.0 - vf) + at(vi + 1, gi + 1) * vf;
        return a * (1.0 - gf) + b * gf;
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

#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace f670 {

// Linear two-winding transformer equivalent circuit, discretised with the
// trapezoidal rule (four-state model):
// primary leakage L/R, magnetising Lm || Rc, reflected secondary leakage
// L/R, and inter-winding capacitance Cw feeding the reflected load.
// No core saturation, hysteresis, remanence or frequency-dependent losses.
// Every parameter must carry its own provenance; this class has no invented
// Fairchild defaults and is not connected to the active signal path.
class TransformerModel {
public:
    struct Parameters {
        double turnsRatioNsOverNp = 1.0;
        double sourceOhms = 600.0;
        double loadOhms = 600.0;
        double primaryResistance = 0.0;
        double primaryLeakageH = 1.0e-3;
        double secondaryResistance = 0.0;
        double secondaryLeakageH = 1.0e-3;
        double interwindingCapF = 100.0e-12;
        double coreLossOhms = 100000.0;
        double magnetisingH = 10.0;
    };

    bool prepare(double sampleRate, const Parameters& p) noexcept {
        valid = false;
        if (!std::isfinite(sampleRate) || sampleRate < 8000.0
            || !std::isfinite(p.turnsRatioNsOverNp) || p.turnsRatioNsOverNp <= 0.0
            || !std::isfinite(p.sourceOhms) || p.sourceOhms < 0.0
            || !std::isfinite(p.loadOhms) || p.loadOhms <= 0.0
            || !std::isfinite(p.primaryResistance) || p.primaryResistance < 0.0
            || !std::isfinite(p.primaryLeakageH) || p.primaryLeakageH <= 0.0
            || !std::isfinite(p.secondaryResistance) || p.secondaryResistance < 0.0
            || !std::isfinite(p.secondaryLeakageH) || p.secondaryLeakageH <= 0.0
            || !std::isfinite(p.interwindingCapF) || p.interwindingCapF <= 0.0
            || !std::isfinite(p.coreLossOhms) || p.coreLossOhms <= 0.0
            || !std::isfinite(p.magnetisingH) || p.magnetisingH <= 0.0)
            return false;

        ratio = std::clamp(p.turnsRatioNsOverNp, 1.0e-3, 1.0e3);
        const double n2 = ratio * ratio;
        const double rs = p.secondaryResistance / n2;
        const double ls = p.secondaryLeakageH / n2;
        const double cw = p.interwindingCapF * n2;
        const double rl = p.loadOhms / n2;
        const double lp = p.primaryLeakageH;
        const double lm = p.magnetisingH;
        const double rc = p.coreLossOhms;
        const double rTotal = p.sourceOhms + p.primaryResistance;
        if (!(rs >= 0.0 && ls > 0.0 && cw > 0.0 && rl > 0.0))
            return false;

        // x = [primary series current, magnetising current,
        //      reflected secondary series current, reflected output voltage].
        // vPrimary = Rc * (ip - im - is).
        Matrix a{};
        a[0] = { -(rTotal + rc) / lp, rc / lp, rc / lp, 0.0 };
        a[1] = { rc / lm, -rc / lm, -rc / lm, 0.0 };
        a[2] = { rc / ls, -rc / ls, -(rc + rs) / ls, -1.0 / ls };
        a[3] = { 0.0, 0.0, 1.0 / cw, -1.0 / (rl * cw) };

        const double halfDt = 0.5 / sampleRate;
        Matrix left{}, right{};
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                const double identity = row == col ? 1.0 : 0.0;
                left[row][col] = identity - halfDt * a[row][col];
                right[row][col] = identity + halfDt * a[row][col];
            }
        }
        if (!invert(left, invLeft))
            return false;
        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 4; ++col) transition[row][col] = 0.0;
        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 4; ++col)
                for (int k = 0; k < 4; ++k)
                    transition[row][col] += invLeft[row][k] * right[k][col];

        inputVector = {};
        const std::array<double, 4> b{ 1.0 / lp, 0.0, 0.0, 0.0 };
        for (int row = 0; row < 4; ++row)
            for (int k = 0; k < 4; ++k)
                inputVector[row] += invLeft[row][k] * halfDt * b[k];

        reset();
        valid = true;
        return true;
    }

    void reset() noexcept {
        state = {};
        previousInput = 0.0;
    }

    double process(double inputVolts) noexcept {
        if (!valid) return std::isfinite(inputVolts) ? inputVolts : 0.0;
        if (!std::isfinite(inputVolts)) inputVolts = 0.0;
        Vector rhs{};
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col)
                rhs[row] += transition[row][col] * state[col];
            rhs[row] += inputVector[row] * (inputVolts + previousInput);
        }
        state = rhs;
        previousInput = inputVolts;
        const double out = ratio * state[3];
        return std::isfinite(out) ? out : 0.0;
    }

    bool isPrepared() const noexcept { return valid; }

private:
    using Vector = std::array<double, 4>;
    using Matrix = std::array<Vector, 4>;
    Matrix invLeft{}, transition{};
    Vector inputVector{}, state{};
    double ratio = 1.0, previousInput = 0.0;
    bool valid = false;

    static bool invert(const Matrix& input, Matrix& output) noexcept {
        double aug[4][8]{};
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) aug[r][c] = input[r][c];
            aug[r][r + 4] = 1.0;
        }
        for (int c = 0; c < 4; ++c) {
            int pivot = c;
            for (int r = c + 1; r < 4; ++r)
                if (std::fabs(aug[r][c]) > std::fabs(aug[pivot][c])) pivot = r;
            if (!std::isfinite(aug[pivot][c]) || std::fabs(aug[pivot][c]) < 1.0e-24)
                return false;
            if (pivot != c)
                for (int k = 0; k < 8; ++k) std::swap(aug[pivot][k], aug[c][k]);
            const double scale = aug[c][c];
            for (int k = 0; k < 8; ++k) aug[c][k] /= scale;
            for (int r = 0; r < 4; ++r) {
                if (r == c) continue;
                const double factor = aug[r][c];
                for (int k = 0; k < 8; ++k) aug[r][k] -= factor * aug[c][k];
            }
        }
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 4; ++c)
                output[r][c] = aug[r][c + 4];
        return true;
    }
};

}

#pragma once
#include <array>
#include <algorithm>
#include <cmath>

namespace f670 {

// Shared-core linear model: push half, pull half, common secondary.
// Signed turns vector [+0.5, -0.5, +1/5.6] uses the winding-dot convention.
// Published HS-52 data: full-primary Lm >=360 H (specified test condition),
// primary DCR 410/615 ohm, 600-ohm secondary series DCR 20.92 ohm.
// Leakage values are NOT published and must be supplied explicitly.
// Trapezoidal solution of v = R*i + L*di/dt, solved simultaneously.
// No saturation, hysteresis, frequency-dependent loss or winding capacitance.
// Not yet connected to production audio path pending schematic/polarity tests.
class Hs52CoupledWindingModel
{
public:
    using Vector = std::array<double, 3>;
    using Matrix = std::array<std::array<double, 3>, 3>;

    struct Parameters
    {
        double magnetizingInductanceH = 360.0;
        Vector windingResistanceOhms { 410.0, 615.0, 20.92 };
        Vector leakageInductanceH { 0.0, 0.0, 0.0 }; // Must be explicitly supplied.
        double overallTurnsRatio = 5.6;
    };

    bool prepare(double sampleRate, const Parameters& p)
    {
        if (!positive(sampleRate) || !positive(p.magnetizingInductanceH)
            || !positive(p.overallTurnsRatio))
            return false;
        for (std::size_t i = 0; i < 3; ++i)
            if (!positive(p.windingResistanceOhms[i]) || !positive(p.leakageInductanceH[i]))
                return false;

        Parameters candidate = p;
        Matrix candidateL {};
        Vector candidateTurns { 0.5, -0.5, 1.0 / p.overallTurnsRatio };
        Matrix candidateA {};
        for (std::size_t r = 0; r < 3; ++r)
            for (std::size_t c = 0; c < 3; ++c)
            {
                candidateL[r][c] = p.magnetizingInductanceH * candidateTurns[r] * candidateTurns[c]
                                 + (r == c ? p.leakageInductanceH[r] : 0.0);
                candidateA[r][c] = 2.0 * sampleRate * candidateL[r][c]
                                 + (r == c ? p.windingResistanceOhms[r] : 0.0);
            }
        if (!positiveDefinite(candidateL))
            return false;

        Matrix candidateG {};
        for (std::size_t col = 0; col < 3; ++col)
        {
            Vector basis {}, solution {};
            basis[col] = 1.0;
            if (!solve(candidateA, basis, solution))
                return false;
            for (std::size_t row = 0; row < 3; ++row)
                candidateG[row][col] = solution[row];
        }

        params = candidate;
        inductance = candidateL;
        systemMatrix = candidateA;
        conductanceMatrix = candidateG;
        turns = candidateTurns;
        fs = sampleRate;
        reset();
        return true;
    }

    // Terminal-voltage form. All port voltages/currents use the signed dot
    // convention; the external circuit supplies all three simultaneous volts.
    bool process(const Vector& terminalVoltage, Vector& windingCurrent)
    {
        windingCurrent = {};
        if (fs <= 0.0)
            return false;
        for (double v : terminalVoltage)
            if (!std::isfinite(v))
                return false;

        const Vector history = historyVector();
        Vector rhs {};
        for (std::size_t r = 0; r < 3; ++r)
            rhs[r] = terminalVoltage[r] + history[r];

        if (!solve(systemMatrix, rhs, windingCurrent) || !finite(windingCurrent))
        {
            windingCurrent = {};
            return false;
        }
        previousCurrent = windingCurrent;
        previousVoltage = terminalVoltage;
        return true;
    }

    // Three-port WDF scattering form. Port order is push, pull, secondary.
    // The affine matrix is constant while sample rate, winding parameters and
    // WDF reference resistances remain unchanged.
    bool scatter(const Vector& incident, const Vector& referenceResistance, Vector& reflected)
    {
        reflected = {};
        Matrix scattering {};
        Vector offset {};
        if (!finite(incident)
            || !scatteringAffine(referenceResistance, scattering, offset))
            return false;

        for (std::size_t row = 0; row < 3; ++row)
        {
            reflected[row] = offset[row];
            for (std::size_t col = 0; col < 3; ++col)
                reflected[row] += scattering[row][col] * incident[col];
        }
        if (!finite(reflected) || !advanceFromWaves(incident, referenceResistance, reflected))
        {
            reflected = {};
            return false;
        }
        return true;
    }

    // Commit already-solved power waves to the magnetic state. This avoids
    // solving the same 3x3 scattering system a second time in a multiport node.
    bool advanceFromWaves(const Vector& incident, const Vector& referenceResistance,
                          const Vector& reflected)
    {
        if (fs <= 0.0 || !finite(incident) || !finite(reflected))
            return false;
        Vector voltage {}, current {};
        for (std::size_t i = 0; i < 3; ++i)
        {
            if (!positive(referenceResistance[i]))
                return false;
            voltage[i] = 0.5 * (incident[i] + reflected[i]);
            current[i] = (incident[i] - reflected[i]) / (2.0 * referenceResistance[i]);
        }
        if (!finite(voltage) || !finite(current))
            return false;
        previousVoltage = voltage;
        previousCurrent = current;
        return true;
    }

    // Constant scattering matrix S for the supplied WDF port references.
    // Safe to cache between samples until prepare() or the references change.
    bool scatteringMatrix(const Vector& referenceResistance, Matrix& scattering) const
    {
        scattering = {};
        if (fs <= 0.0)
            return false;
        for (double r : referenceResistance)
            if (!positive(r))
                return false;

        Matrix adaptor {};
        for (std::size_t row = 0; row < 3; ++row)
            for (std::size_t col = 0; col < 3; ++col)
                adaptor[row][col] = conductanceMatrix[row][col]
                    + (row == col ? 1.0 / referenceResistance[row] : 0.0);

        for (std::size_t col = 0; col < 3; ++col)
        {
            Vector rhs {}, solution {};
            for (std::size_t row = 0; row < 3; ++row)
                rhs[row] = (row == col ? 1.0 / referenceResistance[row] : 0.0)
                         - conductanceMatrix[row][col];
            if (!solve(adaptor, rhs, solution) || !finite(solution))
                return false;
            for (std::size_t row = 0; row < 3; ++row)
                scattering[row][col] = solution[row];
        }
        for (const auto& row : scattering)
            for (double value : row)
                if (!std::isfinite(value))
                    return false;
        return true;
    }

    // History-dependent affine offset. Only one fixed-size solve is required
    // per sample once the constant scattering matrix has been cached.
    bool scatteringOffset(const Vector& referenceResistance, Vector& offset) const
    {
        offset = {};
        if (fs <= 0.0)
            return false;
        for (double r : referenceResistance)
            if (!positive(r))
                return false;

        Matrix adaptor {};
        for (std::size_t row = 0; row < 3; ++row)
            for (std::size_t col = 0; col < 3; ++col)
                adaptor[row][col] = conductanceMatrix[row][col]
                    + (row == col ? 1.0 / referenceResistance[row] : 0.0);

        const Vector history = historyVector();
        Vector historyCurrent {}, rhs {};
        for (std::size_t row = 0; row < 3; ++row)
        {
            for (std::size_t col = 0; col < 3; ++col)
                historyCurrent[row] += conductanceMatrix[row][col] * history[col];
            rhs[row] = -2.0 * historyCurrent[row];
        }
        return solve(adaptor, rhs, offset) && finite(offset);
    }

    // Read-only affine power-wave law b = S*a + offset for the current state.
    bool scatteringAffine(const Vector& referenceResistance,
                          Matrix& scattering, Vector& offset) const
    {
        scattering = {};
        offset = {};
        return scatteringMatrix(referenceResistance, scattering)
            && scatteringOffset(referenceResistance, offset);
    }

    void reset()
    {
        previousCurrent = {};
        previousVoltage = {};
    }

    const Matrix& inductanceMatrix() const { return inductance; }
    const Matrix& conductanceMatrixForSample() const { return conductanceMatrix; }
    const Vector& turnsVector() const { return turns; }
    const Parameters& parameters() const { return params; }
    double sampleRate() const { return fs; }

private:
    static bool positive(double x) { return std::isfinite(x) && x > 0.0; }

    static bool finite(const Vector& v)
    {
        for (double x : v)
            if (!std::isfinite(x))
                return false;
        return true;
    }

    Vector historyVector() const
    {
        Vector h {};
        for (std::size_t r = 0; r < 3; ++r)
        {
            h[r] = previousVoltage[r];
            for (std::size_t c = 0; c < 3; ++c)
            {
                const double q = 2.0 * fs * inductance[r][c];
                h[r] += (q - (r == c ? params.windingResistanceOhms[r] : 0.0))
                      * previousCurrent[c];
            }
        }
        return h;
    }

    static bool positiveDefinite(const Matrix& m)
    {
        const double d1 = m[0][0];
        const double d2 = m[0][0] * m[1][1] - m[0][1] * m[1][0];
        const double d3 = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1])
                        - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
                        + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
        return positive(d1) && positive(d2) && positive(d3);
    }

    static bool solve(Matrix a, Vector b, Vector& x)
    {
        // Partial-pivoting Gaussian elimination; fixed 3x3, no allocations.
        for (std::size_t col = 0; col < 3; ++col)
        {
            std::size_t pivot = col;
            for (std::size_t row = col + 1; row < 3; ++row)
                if (std::fabs(a[row][col]) > std::fabs(a[pivot][col]))
                    pivot = row;
            if (!std::isfinite(a[pivot][col]) || std::fabs(a[pivot][col]) < 1.0e-30)
                return false;
            if (pivot != col)
            {
                std::swap(a[pivot], a[col]);
                std::swap(b[pivot], b[col]);
            }
            const double diagonal = a[col][col];
            for (std::size_t j = col; j < 3; ++j)
                a[col][j] /= diagonal;
            b[col] /= diagonal;
            for (std::size_t row = 0; row < 3; ++row)
            {
                if (row == col)
                    continue;
                const double factor = a[row][col];
                for (std::size_t j = col; j < 3; ++j)
                    a[row][j] -= factor * a[col][j];
                b[row] -= factor * b[col];
            }
        }
        x = b;
        return true;
    }

    Parameters params {};
    Matrix inductance {};
    Matrix systemMatrix {};
    Matrix conductanceMatrix {};
    Vector turns { 0.5, -0.5, 1.0 / 5.6 };
    Vector previousCurrent {};
    Vector previousVoltage {};
    double fs = 0.0;
};

} // namespace f670

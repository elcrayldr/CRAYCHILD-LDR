#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <cstddef>
#include "WDFThreePortConnection.h"

namespace f670
{
// Same-sample nonlinear three-port WDF interconnection.
// Each load exposes pure reflected(incident) and reflectionDerivative(incident)
// functions. No load or transformer state is advanced during Newton iterations;
// all four dynamic elements are committed exactly once after convergence.
template <class Multiport, class Port0, class Port1, class Port2>
class WDFThreePortNonlinearConnection
{
public:
    using Vector = typename Multiport::Vector;
    using Matrix = typename Multiport::Matrix;

    WDFThreePortNonlinearConnection(Multiport& element, Port0& p0, Port1& p1, Port2& p2)
        : multiport(element), port0(p0), port1(p1), port2(p2)
    {}

    bool prepare()
    {
        const Vector references { port0.resistance(), port1.resistance(), port2.resistance() };
        if (!validReferences(references)
            || !multiport.scatteringMatrix(references, cachedScattering))
            return false;
        cachedReferences = references;
        cacheValid = true;
        return true;
    }

    void invalidate() { cacheValid = false; }

    bool step()
    {
        const Vector references { port0.resistance(), port1.resistance(), port2.resistance() };
        if (!validReferences(references))
            return false;
        if (!cacheValid || !sameReferences(references, cachedReferences))
        {
            if (!multiport.scatteringMatrix(references, cachedScattering))
                return false;
            cachedReferences = references;
            cacheValid = true;
        }

        Vector offset {};
        if (!multiport.scatteringOffset(references, offset))
            return false;

        Vector incident = hasPreviousSample ? lastIncident
            : Vector { port0.reflected(offset[0]),
                       port1.reflected(offset[1]),
                       port2.reflected(offset[2]) };
        if (!finite(incident))
            return false;

        bool converged = false;
        double norm = 0.0;
        int usedIterations = 0;
        for (int iteration = 0; iteration < maxIterations; ++iteration)
        {
            Matrix jacobian {};
            Vector residual {}, outgoing {};
            if (!evaluate(incident, offset, outgoing, residual, jacobian, norm))
                return false;
            usedIterations = iteration + 1;
            if (norm <= tolerance)
            {
                converged = true;
                break;
            }

            Vector delta {};
            if (!wdf_multiport_detail::solve3x3(jacobian, residual, delta))
                return false;

            // Damped Newton line search. The port functions are pure, so trial
            // evaluations do not mutate tube, capacitor or transformer states.
            bool accepted = false;
            double alpha = 1.0;
            for (int lineSearch = 0; lineSearch < 9; ++lineSearch)
            {
                Vector candidate = incident;
                for (std::size_t i = 0; i < 3; ++i)
                    candidate[i] -= alpha * delta[i];
                Matrix unusedJacobian {};
                Vector unusedResidual {}, unusedOutgoing {};
                double candidateNorm = 0.0;
                if (finite(candidate)
                    && evaluate(candidate, offset, unusedOutgoing, unusedResidual,
                                unusedJacobian, candidateNorm)
                    && candidateNorm < norm)
                {
                    incident = candidate;
                    accepted = true;
                    break;
                }
                alpha *= 0.5;
            }
            if (!accepted)
                return false;
        }

        Vector reflected {};
        Matrix finalJacobian {};
        Vector finalResidual {}, finalOutgoing {};
        if (!evaluate(incident, offset, reflected, finalResidual,
                      finalJacobian, norm))
            return false;
        if (norm <= tolerance)
            converged = true;
        if (!converged)
            return false;

        // Advance the coupled magnetic state once, then commit the three loads.
        if (!multiport.advanceFromWaves(incident, references, reflected))
            return false;
        const bool ok0 = wdf_multiport_detail::applyIncident(port0, reflected[0]);
        const bool ok1 = wdf_multiport_detail::applyIncident(port1, reflected[1]);
        const bool ok2 = wdf_multiport_detail::applyIncident(port2, reflected[2]);
        if (!ok0 || !ok1 || !ok2)
            return false;

        lastIncident = incident;
        lastReflected = reflected;
        lastResidualNorm = norm;
        lastIterations = usedIterations;
        hasPreviousSample = true;
        return true;
    }

    const Vector& incidentWaves() const { return lastIncident; }
    const Vector& reflectedWaves() const { return lastReflected; }
    double residualNorm() const { return lastResidualNorm; }
    int iterations() const { return lastIterations; }

private:
    static constexpr int maxIterations = 16;
    static constexpr double tolerance = 1.0e-9;

    static bool validReferences(const Vector& references)
    {
        for (double value : references)
            if (!std::isfinite(value) || value <= 0.0)
                return false;
        return true;
    }

    static bool sameReferences(const Vector& a, const Vector& b)
    {
        for (std::size_t i = 0; i < 3; ++i)
            if (a[i] != b[i])
                return false;
        return true;
    }

    static bool finite(const Vector& values)
    {
        for (double value : values)
            if (!std::isfinite(value))
                return false;
        return true;
    }

    bool evaluate(const Vector& incident, const Vector& offset, Vector& reflected,
                  Vector& residual, Matrix& jacobian, double& norm) const
    {
        Vector transformerOutgoing {};
        for (std::size_t row = 0; row < 3; ++row)
        {
            transformerOutgoing[row] = offset[row];
            for (std::size_t col = 0; col < 3; ++col)
                transformerOutgoing[row] += cachedScattering[row][col] * incident[col];
        }
        if (!finite(transformerOutgoing))
            return false;

        const Vector loadOutgoing {
            port0.reflected(transformerOutgoing[0]),
            port1.reflected(transformerOutgoing[1]),
            port2.reflected(transformerOutgoing[2])
        };
        const Vector loadDerivative {
            port0.reflectionDerivative(transformerOutgoing[0]),
            port1.reflectionDerivative(transformerOutgoing[1]),
            port2.reflectionDerivative(transformerOutgoing[2])
        };
        if (!finite(loadOutgoing) || !finite(loadDerivative))
            return false;

        norm = 0.0;
        for (std::size_t row = 0; row < 3; ++row)
        {
            residual[row] = incident[row] - loadOutgoing[row];
            norm = std::max(norm, std::fabs(residual[row]));
            for (std::size_t col = 0; col < 3; ++col)
                jacobian[row][col] = (row == col ? 1.0 : 0.0)
                    - loadDerivative[row] * cachedScattering[row][col];
        }
        reflected = transformerOutgoing;
        return std::isfinite(norm);
    }

    Multiport& multiport;
    Port0& port0;
    Port1& port1;
    Port2& port2;
    Matrix cachedScattering {};
    Vector cachedReferences {};
    Vector lastIncident {};
    Vector lastReflected {};
    double lastResidualNorm = 0.0;
    int lastIterations = 0;
    bool cacheValid = false;
    bool hasPreviousSample = false;
};
} // namespace f670

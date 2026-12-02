#pragma once
#include <array>
#include <cstddef>
#include <cmath>
#include <type_traits>
#include <utility>

namespace f670
{
namespace wdf_multiport_detail
{
template <class Port>
bool applyIncident(Port& port, double wave)
{
    if constexpr (std::is_same_v<decltype(port.incident(wave)), bool>)
        return port.incident(wave);
    else
    {
        port.incident(wave);
        return true;
    }
}

template <class Matrix, class Vector>
bool solve3x3(Matrix a, Vector b, Vector& x)
{
    for (std::size_t col = 0; col < 3; ++col)
    {
        std::size_t pivot = col;
        for (std::size_t row = col + 1; row < 3; ++row)
            if (std::fabs(a[row][col]) > std::fabs(a[pivot][col]))
                pivot = row;
        if (!std::isfinite(a[pivot][col]) || std::fabs(a[pivot][col]) < 1.0e-24)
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
    for (double value : x)
        if (!std::isfinite(value))
            return false;
    return true;
}
}

// Three-port WDF connection between a coupled multiport element and three
// ordinary affine one-port loads/sources. It solves the instantaneous
// interconnection (I - Gamma*S)*a = Gamma*offset + c before advancing the
// multiport state exactly once. Port order must match the transformer's order.
template <class Multiport, class Port0, class Port1, class Port2>
class WDFThreePortConnection
{
public:
    using Vector = typename Multiport::Vector;
    using Matrix = typename Multiport::Matrix;

    WDFThreePortConnection(Multiport& element, Port0& p0, Port1& p1, Port2& p2)
        : multiport(element), port0(p0), port1(p1), port2(p2)
    {}

    bool step()
    {
        const Vector references {
            port0.resistance(), port1.resistance(), port2.resistance()
        };
        const Vector gamma {
            port0.reflectionCoefficient(), port1.reflectionCoefficient(),
            port2.reflectionCoefficient()
        };
        const Vector source {
            port0.sourceWave(), port1.sourceWave(), port2.sourceWave()
        };

        for (std::size_t i = 0; i < 3; ++i)
        {
            if (!std::isfinite(references[i]) || references[i] <= 0.0
                || !std::isfinite(gamma[i]) || gamma[i] < -1.0 || gamma[i] > 1.0
                || !std::isfinite(source[i]))
                return false;
        }

        Matrix scattering {};
        Vector offset {};
        if (!multiport.scatteringAffine(references, scattering, offset))
            return false;

        Matrix system {};
        Vector rhs {}, incident {};
        for (std::size_t row = 0; row < 3; ++row)
        {
            rhs[row] = gamma[row] * offset[row] + source[row];
            for (std::size_t col = 0; col < 3; ++col)
                system[row][col] = (row == col ? 1.0 : 0.0)
                                 - gamma[row] * scattering[row][col];
        }

        if (!wdf_multiport_detail::solve3x3(system, rhs, incident))
            return false;

        Vector reflected {};
        if (!multiport.scatter(incident, references, reflected))
            return false;

        // The connected one-ports consume the outgoing waves from the
        // transformer. Their reflected waves become the next incident waves.
        const bool ok0 = wdf_multiport_detail::applyIncident(port0, reflected[0]);
        const bool ok1 = wdf_multiport_detail::applyIncident(port1, reflected[1]);
        const bool ok2 = wdf_multiport_detail::applyIncident(port2, reflected[2]);
        if (!ok0 || !ok1 || !ok2)
            return false;

        lastIncident = incident;
        lastReflected = reflected;
        return true;
    }

    const Vector& incidentWaves() const { return lastIncident; }
    const Vector& reflectedWaves() const { return lastReflected; }

private:
    Multiport& multiport;
    Port0& port0;
    Port1& port1;
    Port2& port2;
    Vector lastIncident {};
    Vector lastReflected {};
};

} // namespace f670

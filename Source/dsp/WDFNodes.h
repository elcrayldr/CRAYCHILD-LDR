#pragma once
#include <cmath>
#include <algorithm>
#include <type_traits>
#include "WDFAdaptors.h"

namespace wdf_detail {
template<class Port>
bool applyIncident(Port& port, double a)
{
    if constexpr (std::is_same_v<decltype(port.incident(a)), bool>)
        return port.incident(a);
    else { port.incident(a); return true; }
}
}

namespace f670 {

// Linear WDF one-ports expose b = gamma*a + c. This affine form is
// essential for ideal sources: their outgoing wave depends on the incident
// wave of the SAME sample, so a cached reflected wave is not sufficient.
template <class Left, class Right>
struct WDFSeriesNode
{
    Left& left;
    Right& right;
    double lastA = 0.0, lastB = 0.0;
    WDFSeriesNode(Left& l, Right& r) : left(l), right(r) {}

    // A one-port's affine wave law b = gamma*a + c is equivalent to
    // v = Z*i + E, where Z=R(1+gamma)/(1-gamma), E=c/(1-gamma).
    // This form remains finite for an ideal voltage source (gamma=-1,
    // Z=0, E=Vs), unlike the conventional formula that divides by 1+gamma.
    // Series branches share current, so their Z and E simply add.
    double resistance() const { return left.resistance() + right.resistance(); }

    double reflectionCoefficient() const
    {
        double z = 0.0, e = 0.0;
        if (!equivalentSeries(z, e)) return 0.0;
        const double rp = resistance();
        const double den = z + rp;
        return std::isfinite(den) && den > 1.0e-18 ? (z - rp) / den : 0.0;
    }

    double sourceWave() const
    {
        double z = 0.0, e = 0.0;
        if (!equivalentSeries(z, e)) return 0.0;
        const double rp = resistance();
        const double den = z + rp;
        return std::isfinite(den) && den > 1.0e-18 ? 2.0 * rp * e / den : 0.0;
    }

    double reflected() const { return sourceWave(); }

    bool incident(double aParent)
    {
        if (!std::isfinite(aParent)) return false;
        double zl = 0.0, el = 0.0, zr = 0.0, er = 0.0;
        if (!branchEquivalent(left, zl, el) || !branchEquivalent(right, zr, er))
            return false;
        const double rp = resistance();
        const double den = zl + zr + rp;
        if (!std::isfinite(den) || den <= 1.0e-18) return false;

        // Parent incident wave aP = (ZL+ZR+Rp)*i + EL+ER.
        const double current = (aParent - el - er) / den;
        const double aLeft = el + (zl + left.resistance()) * current;
        const double aRight = er + (zr + right.resistance()) * current;
        const double outgoing = reflectionCoefficient() * aParent + sourceWave();
        if (!std::isfinite(aLeft) || !std::isfinite(aRight)
            || !std::isfinite(outgoing)) return false;

        if (!wdf_detail::applyIncident(left, aLeft)
            || !wdf_detail::applyIncident(right, aRight)) return false;
        lastA = aParent;
        lastB = outgoing;
        return true;
    }

    double voltage() const { return 0.5 * (lastA + lastB); }
    double current() const { const double r=resistance(); return r>0.0?(lastA-lastB)/(2.0*r):0.0; }

private:
    template<class Port>
    static bool branchEquivalent(const Port& p, double& z, double& e)
    {
        const double r = p.resistance();
        const double g = p.reflectionCoefficient();
        const double c = p.sourceWave();
        if (!std::isfinite(r) || r <= 0.0 || !std::isfinite(g)
            || g < -1.0 || g >= 1.0 || !std::isfinite(c)) return false;
        const double den = 1.0 - g;
        z = r * (1.0 + g) / den;
        e = c / den;
        return std::isfinite(z) && z >= 0.0 && std::isfinite(e);
    }

    bool equivalentSeries(double& z, double& e) const
    {
        double zl = 0.0, el = 0.0, zr = 0.0, er = 0.0;
        if (!branchEquivalent(left, zl, el) || !branchEquivalent(right, zr, er))
            return false;
        z = zl + zr;
        e = el + er;
        return std::isfinite(z) && std::isfinite(e);
    }
};

template <class Left, class Right>
struct WDFParallelNode
{
    Left& left;
    Right& right;
    double lastA=0.0,lastB=0.0;
    WDFParallelNode(Left& l,Right& r):left(l),right(r){}

    double resistance() const
    {
        const double rl=left.resistance(),rr=right.resistance();
        return valid(rl)&&valid(rr)?1.0/(1.0/rl+1.0/rr):0.0;
    }

    // A parallel ideal voltage source clamps the parent voltage. Otherwise
    // combine the two affine Norton forms without a one-sample source delay.
    bool hasIdealVoltageSource() const
    {
        return std::fabs(left.reflectionCoefficient()+1.0)<1e-12
            || std::fabs(right.reflectionCoefficient()+1.0)<1e-12;
    }

    double reflectionCoefficient() const
    {
        if(hasIdealVoltageSource()) return -1.0;
        const double rp=resistance(), gl=conductance(left), gr=conductance(right);
        const double den=1.0+rp*(gl+gr);
        return std::isfinite(den)&&den>0.0?2.0/den-1.0:0.0;
    }

    double sourceWave() const
    {
        if(hasIdealVoltageSource())
            return std::fabs(left.reflectionCoefficient()+1.0)<1e-12
                ? left.sourceWave() : right.sourceWave();
        const double rp=resistance(), jl=nortonOffset(left), jr=nortonOffset(right);
        const double den=1.0+rp*(conductance(left)+conductance(right));
        return std::isfinite(den)&&den>0.0 ? 2.0*rp*(jl+jr)/den : 0.0;
    }

    double reflected() const { return sourceWave(); }

    bool incident(double aParent)
    {
        if(!std::isfinite(aParent)||!valid(left.resistance())||!valid(right.resistance())) return false;
        const double rp=resistance();
        if(hasIdealVoltageSource())
        {
            const bool sourceLeft=std::fabs(left.reflectionCoefficient()+1.0)<1e-12;
            const double v=0.5*(sourceLeft?left.sourceWave():right.sourceWave());
            const double iParent=(aParent-v)/rp;
            const double otherCurrent=sourceLeft ? branchCurrent(right,v) : branchCurrent(left,v);
            const double sourceCurrent=iParent-otherCurrent;
            const double sourceR=sourceLeft?left.resistance():right.resistance();
            const double otherR=sourceLeft?right.resistance():left.resistance();
            const double sourceIncident=v+sourceR*sourceCurrent;
            const double otherIncident=v+otherR*otherCurrent;
            lastA=aParent; lastB=2.0*v-aParent;
            const bool sourceOk=sourceLeft ? wdf_detail::applyIncident(left,sourceIncident)
                                           : wdf_detail::applyIncident(right,sourceIncident);
            const bool otherOk=sourceLeft ? wdf_detail::applyIncident(right,otherIncident)
                                          : wdf_detail::applyIncident(left,otherIncident);
            return sourceOk&&otherOk&&std::isfinite(sourceIncident)&&std::isfinite(otherIncident);
        }
        const double jl=nortonOffset(left),jr=nortonOffset(right);
        const double gl=conductance(left),gr=conductance(right);
        const double den=1.0+rp*(gl+gr);
        if(!std::isfinite(den)||den<=0.0) return false;
        const double v=(aParent+rp*(jl+jr))/den;
        const double il=gl*v-jl, ir=gr*v-jr;
        const double al=v+left.resistance()*il;
        const double ar=v+right.resistance()*ir;
        lastA=aParent; lastB=2.0*v-aParent;
        return wdf_detail::applyIncident(left,al)&&wdf_detail::applyIncident(right,ar)
            &&std::isfinite(al)&&std::isfinite(ar)&&std::isfinite(lastB);
    }

    double voltage() const{return 0.5*(lastA+lastB);}
    double current() const{const double r=resistance();return r>0.0?(lastA-lastB)/(2.0*r):0.0;}

private:
    static bool valid(double r){return std::isfinite(r)&&r>0.0;}
    template<class P> static double conductance(const P& p)
    {
        const double g=p.reflectionCoefficient(),r=p.resistance();
        const double d=r*(1.0+g);
        return valid(r)&&std::isfinite(g)&&std::fabs(d)>1e-18?(1.0-g)/d:0.0;
    }
    template<class P> static double nortonOffset(const P& p)
    {
        const double d=p.resistance()*(1.0+p.reflectionCoefficient());
        return std::fabs(d)>1e-18?p.sourceWave()/d:0.0;
    }
    template<class P> static double branchCurrent(const P& p,double v)
    {return conductance(p)*v-nortonOffset(p);}
};

// Ideal transformer: aP=n*aS and bP=n*bS. Affine source wave scales by n.
template<class Child>
struct WDFMatchedTransformerNode
{
    Child& child; double turnsRatio=1.0,lastA=0.0,lastB=0.0;
    WDFMatchedTransformerNode(Child& c,double n):child(c),turnsRatio(n){}
    double resistance()const{return std::isfinite(turnsRatio)&&turnsRatio>0.0?turnsRatio*turnsRatio*child.resistance():0.0;}
    double reflectionCoefficient()const{return child.reflectionCoefficient();}
    double sourceWave()const{return turnsRatio*child.sourceWave();}
    double reflected()const{return sourceWave();}
    bool incident(double aParent)
    {
        if(!std::isfinite(aParent)||!std::isfinite(turnsRatio)||turnsRatio<=0.0)return false;
        const double ac=aParent/turnsRatio;
        if(!std::isfinite(ac))return false;
        const double outgoing=turnsRatio*(reflectionCoefficient()*ac+child.sourceWave());
        if(!wdf_detail::applyIncident(child,ac))return false;
        lastA=aParent;lastB=outgoing;
        return std::isfinite(lastB);
    }
    double voltage()const{return 0.5*(lastA+lastB);}
    double current()const{const double r=resistance();return r>0.0?(lastA-lastB)/(2.0*r):0.0;}
};

} // namespace f670
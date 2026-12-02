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

    double resistance() const { return left.resistance() + right.resistance(); }

    double reflectionCoefficient() const
    {
        const double rl=left.resistance(), rr=right.resistance();
        const double gl=left.reflectionCoefficient(), gr=right.reflectionCoefficient();
        if (!valid(rl) || !valid(rr) || !validGamma(gl) || !validGamma(gr)
            || std::fabs(1.0-gl)<1e-12 || std::fabs(1.0-gr)<1e-12) return 0.0;
        const double b1=2.0*gl*rl/(1.0-gl), b2=2.0*gr*rr/(1.0-gr);
        const double den=2.0*(rl+rr)+b1+b2;
        return std::isfinite(den) && std::fabs(den)>1e-18 ? (b1+b2)/den : 0.0;
    }

    double sourceWave() const
    {
        const double rl=left.resistance(), rr=right.resistance();
        const double gl=left.reflectionCoefficient(), gr=right.reflectionCoefficient();
        if (!valid(rl) || !valid(rr) || !validGamma(gl) || !validGamma(gr)
            || std::fabs(1.0-gl)<1e-12 || std::fabs(1.0-gr)<1e-12) return 0.0;
        const double b0=left.sourceWave()/(1.0-gl)+right.sourceWave()/(1.0-gr);
        return b0*(1.0-reflectionCoefficient());
    }

    double reflected() const { return sourceWave(); }

    bool incident(double aParent)
    {
        const double rl=left.resistance(), rr=right.resistance();
        const double gl=left.reflectionCoefficient(), gr=right.reflectionCoefficient();
        const double cl=left.sourceWave(), cr=right.sourceWave();
        if (!std::isfinite(aParent) || !valid(rl) || !valid(rr)
            || !validGamma(gl) || !validGamma(gr)
            || std::fabs(1.0-gl)<1e-12 || std::fabs(1.0-gr)<1e-12) return false;
        const double b0l=cl/(1.0-gl), b0r=cr/(1.0-gr);
        const double b1l=2.0*gl*rl/(1.0-gl), b1r=2.0*gr*rr/(1.0-gr);
        const double den=2.0*(rl+rr)+b1l+b1r;
        if (!std::isfinite(den) || std::fabs(den)<1e-18) return false;
        const double current=(aParent-b0l-b0r)/den;
        const double aLeft=(cl+2.0*rl*current)/(1.0-gl);
        const double aRight=(cr+2.0*rr*current)/(1.0-gr);
        if (!std::isfinite(aLeft) || !std::isfinite(aRight)) return false;
        const double outgoing=reflectionCoefficient()*aParent+sourceWave();
        lastA=aParent; lastB=outgoing;
        return wdf_detail::applyIncident(left,aLeft)
            && wdf_detail::applyIncident(right,aRight) && std::isfinite(lastB);
    }

    double voltage() const { return 0.5*(lastA+lastB); }
    double current() const { const double r=resistance(); return r>0.0?(lastA-lastB)/(2.0*r):0.0; }

private:
    static bool valid(double r){return std::isfinite(r)&&r>0.0;}
    static bool validGamma(double g){return std::isfinite(g)&&g>=-1.0&&g<=1.0;}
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
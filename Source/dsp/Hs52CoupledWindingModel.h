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
class Hs52CoupledWindingModel {
public:
 using Vector=std::array<double,3>; using Matrix=std::array<std::array<double,3>,3>;
 struct Parameters {
  double magnetizingInductanceH=360.0;
  Vector windingResistanceOhms{410.0,615.0,20.92};
  Vector leakageInductanceH{0.0,0.0,0.0}; // caller must supply measured or explicitly chosen values
  double overallTurnsRatio=5.6;
 };
 bool prepare(double sampleRate,const Parameters& p) {
  if(!positive(sampleRate)||!positive(p.magnetizingInductanceH)||!positive(p.overallTurnsRatio)) return false;
  for(std::size_t i=0;i<3;++i) if(!positive(p.windingResistanceOhms[i])||!positive(p.leakageInductanceH[i])) return false;
  fs=sampleRate; params=p; turns={0.5,-0.5,1.0/p.overallTurnsRatio};
  for(std::size_t r=0;r<3;++r) for(std::size_t c=0;c<3;++c)
   inductance[r][c]=p.magnetizingInductanceH*turns[r]*turns[c]+(r==c?p.leakageInductanceH[r]:0.0);
  if(!positiveDefinite(inductance)){fs=0.0;return false;}
  reset(); return true;
 }
 // All port voltages/currents use the signed dot convention. The external
 // network must solve for simultaneous terminal voltages.
 bool process(const Vector& v,Vector& i) {
  i={}; if(fs<=0.0) return false; Matrix a{}; Vector rhs{};
  for(std::size_t r=0;r<3;++r) {
   if(!std::isfinite(v[r])) return false;
   for(std::size_t c=0;c<3;++c) {
    const double q=2.0*fs*inductance[r][c];
    a[r][c]=q+(r==c?params.windingResistanceOhms[r]:0.0);
    rhs[r]+=(q-(r==c?params.windingResistanceOhms[r]:0.0))*previousCurrent[c];
   }
   rhs[r]+=v[r]+previousVoltage[r];
  }
  if(!solve(a,rhs,i)){i={};return false;}
  for(double x:i) if(!std::isfinite(x)){i={};return false;}
  previousCurrent=i; previousVoltage=v; return true;
 }
 void reset(){previousCurrent={};previousVoltage={};}
 const Matrix& inductanceMatrix()const{return inductance;}
 const Vector& turnsVector()const{return turns;}
 const Parameters& parameters()const{return params;}
 double sampleRate()const{return fs;}
private:
 static bool positive(double x){return std::isfinite(x)&&x>0.0;}
 static bool positiveDefinite(const Matrix&m){
  const double d1=m[0][0], d2=m[0][0]*m[1][1]-m[0][1]*m[1][0];
  const double d3=m[0][0]*(m[1][1]*m[2][2]-m[1][2]*m[2][1])-m[0][1]*(m[1][0]*m[2][2]-m[1][2]*m[2][0])+m[0][2]*(m[1][0]*m[2][1]-m[1][1]*m[2][0]);
  return positive(d1)&&positive(d2)&&positive(d3);
 }
 static bool solve(Matrix a,Vector b,Vector&x){
  for(std::size_t col=0;col<3;++col){
   std::size_t p=col; for(std::size_t row=col+1;row<3;++row) if(std::fabs(a[row][col])>std::fabs(a[p][col]))p=row;
   if(!std::isfinite(a[p][col])||std::fabs(a[p][col])<1.0e-30)return false;
   if(p!=col){std::swap(a[p],a[col]);std::swap(b[p],b[col]);}
   const double d=a[col][col]; for(std::size_t j=col;j<3;++j)a[col][j]/=d; b[col]/=d;
   for(std::size_t row=0;row<3;++row){if(row==col)continue;const double f=a[row][col];for(std::size_t j=col;j<3;++j)a[row][j]-=f*a[col][j];b[row]-=f*b[col];}
  }
  x=b;return true;
 }
 Parameters params{}; Matrix inductance{}; Vector turns{0.5,-0.5,1.0/5.6};
 Vector previousCurrent{},previousVoltage{}; double fs=0.0;
};
} // namespace f670

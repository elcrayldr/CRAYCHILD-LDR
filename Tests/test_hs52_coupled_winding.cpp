#include "../Source/dsp/Hs52CoupledWindingModel.h"
#include <array>
#include <cmath>
#include <cstdio>
using namespace f670;
static int failures=0;
#define CHECK(c,m) do{if(!(c)){std::printf("FAIL: %s\n",m);++failures;}else std::printf("ok: %s\n",m);}while(0)
int main(){
 Hs52CoupledWindingModel model; Hs52CoupledWindingModel::Parameters p;
 // Synthetic fixture only: leakage is not published by the HS-52 datasheet.
 p.leakageInductanceH={1.0e-6,1.0e-6,1.0e-6};
 CHECK(model.prepare(192000.0,p),"accept measured Lm/DCR with explicit leakage fixtures");
 const auto&n=model.turnsVector();
 CHECK(std::fabs(n[0]-0.5)<1e-15&&std::fabs(n[1]+0.5)<1e-15&&std::fabs(n[2]-1.0/5.6)<1e-15,"opposing centre-tapped dots and 5.6:1 overall ratio");
 const auto&l=model.inductanceMatrix();
 CHECK(std::fabs(l[0][1]+p.magnetizingInductanceH*0.25)<1e-12&&std::fabs(l[0][2]-p.magnetizingInductanceH*0.5/5.6)<1e-12,"mutual inductances share one core flux");
 std::array<double,3> i{}; const std::array<double,3> common{1,1,0},diff{1,-1,0};
 CHECK(model.process(common,i),"common-mode voltage solves"); model.reset();
 CHECK(model.process(diff,i),"differential voltage solves");
 CHECK(std::isfinite(i[0])&&std::isfinite(i[1])&&std::isfinite(i[2]),"all winding currents remain finite");
 model.reset(); const std::array<double,3> driven{1,-1,0}; double loss=0; bool stable=true;
 for(int k=0;k<1000;++k){stable=model.process(driven,i)&&stable;for(std::size_t n=0;n<3;++n)loss+=p.windingResistanceOhms[n]*i[n]*i[n];}
 CHECK(stable,"1000-sample trapezoidal run remains finite");
 CHECK(std::isfinite(loss)&&loss>=0,"copper loss is finite and non-negative");
 Hs52CoupledWindingModel invalid; p.leakageInductanceH[1]=0;
 CHECK(!invalid.prepare(48000,p),"reject zero leakage rather than hide a singular matrix");
 std::printf("%d failure(s)\n",failures);return failures==0?0:1;
}

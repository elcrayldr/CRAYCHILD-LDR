#include "../Source/dsp/Hs52CoupledWindingModel.h"
#include <array>
#include <cmath>
#include <complex>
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
 // The multiport WDF scattering law must be algebraically identical to
 // the terminal-voltage state-space update over successive stateful samples.
 {
  auto scatterModel=model, voltageModel=model;
  const Hs52CoupledWindingModel::Vector refs{1200.0,1200.0,600.0};
  bool equivalent=true;
  for(int sample=0;sample<32;++sample) {
   const double phase=0.17*sample;
   const Hs52CoupledWindingModel::Vector a{0.8*std::sin(phase),-0.3*std::cos(phase),0.12*std::sin(0.7*phase)};
   Hs52CoupledWindingModel::Vector b{},v{},iw{},id{};
   const bool scattered=scatterModel.scatter(a,refs,b);
   for(std::size_t k=0;k<3;++k){v[k]=0.5*(a[k]+b[k]);iw[k]=(a[k]-b[k])/(2.0*refs[k]);}
   const bool solved=voltageModel.process(v,id);
   equivalent=scattered&&solved&&equivalent;
   for(std::size_t k=0;k<3;++k) equivalent=equivalent&&std::fabs(iw[k]-id[k])<1.0e-8;
  }
  CHECK(equivalent,"three-port WDF scattering matches the stateful coupled-winding solve over 32 samples");
 }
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
 // Trapezoidal integration must satisfy the discrete energy balance:
 // input work = copper loss + change in magnetic stored energy.
 {
  Hs52CoupledWindingModel energyModel;
  CHECK(energyModel.prepare(48000.0,p),"prepare passivity/energy-balance fixture");
  const auto& lm=energyModel.inductanceMatrix();
  Hs52CoupledWindingModel::Vector previousV{},previousI{},currentI{};
  double inputWork=0.0,copperLoss=0.0;
  bool valid=true;
  constexpr double sampleRate=48000.0;
  for(int n=0;n<4096;++n) {
   const double t=static_cast<double>(n)/sampleRate;
   Hs52CoupledWindingModel::Vector v{
    0.7*std::sin(2.0*3.14159265358979323846*37.0*t),
    -0.55*std::sin(2.0*3.14159265358979323846*37.0*t+0.13),
    0.12*std::sin(2.0*3.14159265358979323846*37.0*t+0.41)};
   valid=energyModel.process(v,currentI)&&valid;
   double pIn=0.0,pCopper=0.0;
   for(std::size_t k=0;k<3;++k) {
    pIn+=(v[k]+previousV[k])*(currentI[k]+previousI[k]);
    pCopper+=p.windingResistanceOhms[k]*(currentI[k]+previousI[k])*(currentI[k]+previousI[k]);
   }
   inputWork+=0.25/sampleRate*pIn;
   copperLoss+=0.25/sampleRate*pCopper;
   previousV=v;previousI=currentI;
  }
  double storedQuadratic=0.0;
  for(std::size_t r=0;r<3;++r)
   for(std::size_t c=0;c<3;++c)
    storedQuadratic+=previousI[r]*lm[r][c]*previousI[c];
  const double storedEnergy=0.5*storedQuadratic;
  const double energyResidual=inputWork-copperLoss-storedEnergy;
  CHECK(valid&&std::isfinite(energyResidual)
        &&std::fabs(energyResidual)<1.0e-9,
        "trapezoidal coupled winding conserves discrete energy: source work = copper loss + stored magnetic energy");
 }
 // Open-circuit secondary test: solve the secondary terminal voltage so
 // its winding current is zero. Differential primary drive must reproduce
 // the per-half ratio 1/2.8 under open-circuit secondary loading.
 auto openCircuitOutput = [&](double push, double pull, double& output) {
  Hs52CoupledWindingModel::Vector i0{},i1{},i{};
  auto trial0=model, trial1=model;
  if(!trial0.process({push,pull,0.0},i0)||!trial1.process({push,pull,1.0},i1)) return false;
  const double slope=i1[2]-i0[2];
  if(!std::isfinite(slope)||std::fabs(slope)<1.0e-30) return false;
  output=-i0[2]/slope;
  return model.process({push,pull,output},i)&&std::fabs(i[2])<1.0e-8;
 };
 CHECK(model.prepare(48000.0,p),"prepare coupled-winding transfer test at 48 kHz");
 model.reset();
 double differentialRatio=0.0;
 bool ratioOk=true;
 constexpr double fs=48000.0, tone=1000.0;
 std::complex<double> differentialSum(0.0,0.0);
 for(int n=0;n<48000;++n) {
  const double v=std::sin(2.0*3.14159265358979323846*tone*n/fs);
  double out=0.0; ratioOk=openCircuitOutput(v,-v,out)&&ratioOk;
  if(n>=45600) differentialSum+=out*std::complex<double>(std::cos(-2.0*3.14159265358979323846*tone*n/fs),std::sin(-2.0*3.14159265358979323846*tone*n/fs));
 }
 differentialRatio=2.0*std::abs(differentialSum)/2400.0;
 CHECK(ratioOk&&std::fabs(differentialRatio-1.0/2.8)<0.002,
       "open-circuit differential transfer matches HS-52 2.8:1 per-half ratio at 1 kHz");
 Hs52CoupledWindingModel invalid; p.leakageInductanceH[1]=0;
 CHECK(!invalid.prepare(48000,p),"reject zero leakage rather than hide a singular matrix");
 std::printf("%d failure(s)\n",failures);return failures==0?0:1;
}

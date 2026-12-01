// CRAY LDR FAIRCHILD 670 calibration tool (offline, not for the audio thread).
//   calibrate fit <curve.csv> [out.cfg] [fixk]   fit k and Vdc (or Vdc only if fixk given) to in/out dBm points
//   calibrate sens <curve.csv>                    refit under different Zpp / rk; report residuals
//   calibrate attack                              fit rSrc to the documented attack times
// CSV: header line, then in_dBm,out_dBm. Works for digitized manual curves or real measurements of a physical unit.
#include "../Source/dsp/StaticLaw.h"
#include "../Source/dsp/LimiterChannel.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <cstring>
using namespace f670;
static constexpr double kPi = 3.14159265358979323846;
typedef std::vector<std::pair<double,double>> Pts;
static Pts load(const char* p) { Pts v; std::ifstream f(p); std::string l; std::getline(f, l); while (std::getline(f, l)) { double a, b; char c; std::istringstream s(l); if (s >> a >> c >> b) v.push_back({a, b}); } return v; }
static double rms(const StaticLaw& L, const Pts& P, double k, double vd) { double s = 0; for (auto& p : P) { double e = L.outDbm(p.first, k, vd) - p.second; s += e * e; } return std::sqrt(s / P.size()); }
// pattern search with shrinking steps on (k, vdc)
static void fit(const StaticLaw& L, const Pts& P, double& k, double& vd, bool fixk, double& best) {
    best = 1e9; double bk = k, bv = vd;
    for (double k0 : {10., 25., 50., 100., 200.}) for (double v0 : {0., 10., 40., 80., 160., 300.}) {
        double kk = fixk ? k : k0, vv = v0, st = 20; double cur = rms(L, P, kk, vv);
        while (st > 1e-3) { bool mv = false;
            for (int d = 0; d < 4; ++d) { if (fixk && d < 2) continue; double nk = kk + (d == 0 ? st : d == 1 ? -st : 0), nv = vv + (d == 2 ? st : d == 3 ? -st : 0);
                if (nk < 0.5 || nv < 0) { continue; }
                double r = rms(L, P, nk, nv); if (r < cur) { cur = r; kk = nk; vv = nv; mv = true; } }
            if (!mv) st *= 0.5; }
        if (cur < best) { best = cur; bk = kk; bv = vv; } }
    k = bk; vd = bv;
}
int main(int argc, char** argv) {
    if (argc < 2) { std::puts("usage: calibrate fit|sens|attack ..."); return 1; }
    Calibration cal;
    if (!std::strcmp(argv[1], "fit") && argc >= 3) {
        Pts P = load(argv[2]); StaticLaw L; L.build(cal); bool fixk = argc >= 5 && !std::strcmp(argv[4], "fixk");
        double k = cal.k, vd = cal.vdc, r; fit(L, P, k, vd, fixk, r);
        std::printf("fit %s: k=%.2f vdc=%.2f rms=%.3f dB (%zu points)\n", argv[2], k, vd, r, P.size());
        if (argc >= 4) { cal.k = k; cal.vdc = vd; std::ofstream(argv[3]) << cal.toText(); std::printf("wrote %s\n", argv[3]); }
        return 0;
    }
    if (!std::strcmp(argv[1], "sens") && argc >= 3) {
        Pts P = load(argv[2]);
        std::puts("zpp   rk    -> k      vdc     rms(dB)   GR@Vcv=40V(dB)");
        for (double z : {5e3, 10e3, 20e3, 40e3}) for (double rk : {650.0, 730.0, 810.0}) {
            Calibration c; c.zpp = z; c.rk = rk; StaticLaw L; L.build(c); double k = c.k, vd = c.vdc, r; fit(L, P, k, vd, false, r);
            PushPullStage s; s.zpp = z; s.rk = rk; std::printf("%-5.0f %-5.0f -> %-6.1f %-7.1f %-8.3f %.1f\n", z, rk, k, vd, r, s.grDb(40)); }
        // matrix scale: threshold shift in V/L mode for equal L=R signals
        for (double sc : {0.5, 0.70710678}) std::printf("matrixScale %.4f: lateral level for L=R=x is x*%.3f (%+.1f dB vs scale 0.5)\n", sc, 2 * sc, 20 * std::log10(sc / 0.5));
        // dBFS reference: pure offset of the knee in dBFS
        for (double d : {18.0, 22.0, 24.0, 27.0}) std::printf("0 dBFS = +%.0f dBm: factory knee (+2 dBm) sits at %.0f dBFS\n", d, 2.0 - d);
        return 0;
    }
    if (!std::strcmp(argv[1], "attack")) {
        // time to 90% of final GR for a +20 dBm tone burst, vs documented attack (0.2/0.2/0.4/0.4/0.4/0.2 ms)
        const double tgt[6] = {0.2, 0.2, 0.4, 0.4, 0.4, 0.2}; const double fs = 192000;
        double bestR = 0, bestE = 1e9;
        for (double rs = 20; rs <= 400; rs += 10) {
            double se = 0; int n = 0;
            for (int pos = 1; pos <= 6; ++pos) { if (pos == 4) continue;   // anomaly, excluded from the fit
                Calibration c; c.rSrc = rs; LimiterChannel ch; ch.prepare(fs, c); ch.setControls(13, 10.0, pos);
                double a = std::pow(10.0, (20.0 - 27.0) / 20.0); long N = (long)(0.05 * fs); std::vector<double> g(N);
                for (long i = 0; i < N; ++i) { ch.process(a * std::sin(2 * kPi * 1000.0 * i / fs)); g[i] = ch.grDbNow(); }
                double fin = g[N - 1], t = 0; for (long i = 0; i < N; ++i) if (g[i] >= 0.9 * fin) { t = i / fs * 1000; break; }
                double e = t - tgt[pos - 1]; se += e * e; ++n; }
            double r = std::sqrt(se / n); if (r < bestE) { bestE = r; bestR = rs; } }
        std::printf("best rSrc = %.0f ohm, rms attack error = %.3f ms (positions 1,2,3,5,6)\n", bestR, bestE);
        for (int pos = 1; pos <= 6; ++pos) { Calibration c; c.rSrc = bestR; LimiterChannel ch; ch.prepare(fs, c); ch.setControls(13, 10.0, pos);
            double a = std::pow(10.0, (20.0 - 27.0) / 20.0); long N = (long)(0.05 * fs); std::vector<double> g(N);
            for (long i = 0; i < N; ++i) { ch.process(a * std::sin(2 * kPi * 1000.0 * i / fs)); g[i] = ch.grDbNow(); }
            double fin = g[N - 1], t = 0; for (long i = 0; i < N; ++i) if (g[i] >= 0.9 * fin) { t = i / fs * 1000; break; }
            std::printf("  pos %d: model %.3f ms, manual %.1f ms\n", pos, t, tgt[pos - 1]); }
        return 0;
    }
    return 1;
}

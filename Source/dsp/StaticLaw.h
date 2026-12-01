#pragma once
#include "PushPullStage.h"
#include "Calibration.h"
#include <vector>
// Static input/output law used for calibration against the manual's curves.
namespace f670 {
struct StaticLaw {
    std::vector<double> gr; double dv = 0.25;
    void build(const Calibration& c, double vmax = 160.0, int n = 641) {
        PushPullStage s; s.zpp = c.zpp; s.B = c.bPlus; s.rk = c.rk; dv = vmax / (n - 1); gr.resize(n);
        for (int i = 0; i < n; ++i) gr[i] = std::min(s.grDb(i * dv), 80.0);
    }
    double look(double v) const { double x = v / dv; if (x <= 0) return gr[0]; size_t i = (size_t)x; if (i + 1 >= gr.size()) return gr.back(); double f = x - i; return gr[i] * (1 - f) + gr[i + 1] * f; }
    static double amp(double dbm) { return std::sqrt(2.0 * 1e-3 * std::pow(10.0, dbm / 10.0) * 600.0); }
    double outDbm(double in, double k, double vdc) const {
        double lo = in - 80, hi = in + 1;
        for (int it = 0; it < 70; ++it) { double o = 0.5 * (lo + hi); double f = o - (in - look(std::max(0.0, k * amp(o) - vdc))); (f > 0 ? hi : lo) = o; }
        return 0.5 * (lo + hi);
    }
};
}

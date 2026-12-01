#pragma once
#include <string>
#include <sstream>
// Every number that is NOT directly documented lives here, with provenance, so it can be recalibrated
// (against a real unit, measured transformer data, original tube curves) without touching the DSP code.
namespace f670 {
struct Calibration {
    double k = 51.5;            // sidechain gain, V of control voltage per V peak at output. FITTED to manual curve 3.
    double vdc = 68.5;          // DC-threshold delay, volts. FITTED to manual curve 3 (curve 4 fits with ~7.9 V).
    double rSrc = 200.0;        // charging source impedance, ohm. FITTED by tools/calibrate attack (90% GR definition assumed; pos 4 anomaly open).
    double zpp = 10000.0;       // T102 plate-to-plate reflected load, ohm. UNKNOWN; curve fit insensitive (docs/16).
    double matrixScale = 0.5;   // V/L matrix input scale. UNKNOWN (0.5 or 0.7071 plausible). Shifts V/L threshold by up to 3 dB.
    double dbfsToDbm = 27.0;    // 0 dBFS in dBm. Documented clip point used; user-selectable reference level.
    double stageGainDb = 7.0;   // documented gain without limiting
    double bPlus = 240.0;       // documented regulated B+ (pin 8 of V302)
    double rk = 730.0;          // R103 680 + half of R105 100 (INFERRED)
    std::string toText() const {
        std::ostringstream o; o.precision(10);
        o << "k=" << k << "\nvdc=" << vdc << "\nrSrc=" << rSrc << "\nzpp=" << zpp << "\nmatrixScale=" << matrixScale
          << "\ndbfsToDbm=" << dbfsToDbm << "\nstageGainDb=" << stageGainDb << "\nbPlus=" << bPlus << "\nrk=" << rk << "\n";
        return o.str();
    }
    // key=value lines, '#' comments. Unknown keys ignored. Returns number of keys applied. Not for the audio thread.
    int fromText(const std::string& s) {
        std::istringstream in(s); std::string line; int n = 0;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            auto p = line.find('='); if (p == std::string::npos) continue;
            const std::string key = line.substr(0, p); double v;
            try { v = std::stod(line.substr(p + 1)); } catch (...) { continue; }
            double* t = key == "k" ? &k : key == "vdc" ? &vdc : key == "rSrc" ? &rSrc : key == "zpp" ? &zpp : key == "matrixScale" ? &matrixScale
                      : key == "dbfsToDbm" ? &dbfsToDbm : key == "stageGainDb" ? &stageGainDb : key == "bPlus" ? &bPlus : key == "rk" ? &rk : nullptr;
            if (t) { *t = v; ++n; }
        }
        return n;
    }
};
}

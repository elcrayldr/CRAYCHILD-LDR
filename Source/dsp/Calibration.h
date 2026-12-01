#pragma once
#include <string>
#include <sstream>
#include <cmath>

// Every number that is NOT directly documented lives here, with provenance, so it can be recalibrated
// (against a real unit, measured transformer data, original tube curves) without touching the DSP code.
namespace f670 {
struct Calibration {
    double k = 51.5;            // sidechain gain, V of control voltage per V peak at output. FITTED to manual curve 3.
    double vdc = 68.5;          // Effective DC offset, volts. FITTED to factory curve 3; other curves require different effective settings.
    double rSrc = 200.0;        // effective charging source resistance, ohm. FITTED using assumed 90% GR criterion; not a measured part.
    double zpp = 20000.0;       // Provisional T102 plate-to-plate load from Triad HS-52 20 kΩ CT datasheet; verify original tap.
    double matrixScale = 0.5;   // V/L matrix input scale. UNKNOWN (0.5 or 0.7071 plausible). Shifts V/L threshold by up to 3 dB.
    double dbfsToDbm = 27.0;    // 0 dBFS in dBm. Documented clip point used; user-selectable reference level.
    double stageGainDb = 7.0;   // documented gain without limiting
    double bPlus = 240.0;       // documented regulated B+ (pin 8 of V302)
    double rk = 730.0;          // R103 680 + half of R105 100 (INFERRED)
    double tubePathEnabled = 0.0; // 0 = legacy static path; 1 = experimental instantaneous tube path.
    double tubeGridDrive = 38.7298; // 24.524 V/FS * sqrt(30k/600) * 10^(-7/20) / 2; A-26 reversed, 7 dB default pad, CT half-winding.
    double tubeOutputScale = 30.3778; // Fitted digital peak per differential ampere; includes unknown T102 gain/loss.
    double tubeK = 61.7957;      // Fitted to manual curve 3 with the experimental tube path.
    double tubeVdc = 79.5012;    // Fitted to manual curve 3 with the experimental tube path.

    static bool validValue(const std::string& key, double v) {
        if (!std::isfinite(v)) return false;
        if (key == "k") return v >= 0.0 && v <= 1000.0;
        if (key == "vdc") return v >= 0.0 && v <= 500.0;
        if (key == "rSrc") return v >= 1.0 && v <= 1000000.0;
        if (key == "zpp") return v >= 100.0 && v <= 1000000.0;
        if (key == "matrixScale") return v >= 0.01 && v <= 2.0;
        if (key == "dbfsToDbm") return v >= -20.0 && v <= 60.0;
        if (key == "stageGainDb") return v >= -30.0 && v <= 30.0;
        if (key == "bPlus") return v >= 50.0 && v <= 500.0;
        if (key == "rk") return v >= 10.0 && v <= 10000.0;
        if (key == "tubePathEnabled") return v == 0.0 || v == 1.0;
        if (key == "tubeGridDrive") return v >= 0.01 && v <= 1000.0;
        if (key == "tubeOutputScale") return v >= 0.01 && v <= 100000.0;
        if (key == "tubeK") return v >= 0.0 && v <= 1000.0;
        if (key == "tubeVdc") return v >= 0.0 && v <= 500.0;
        return false;
    }

    std::string toText() const {
        std::ostringstream o; o.precision(10);
        o << "k=" << k << "\nvdc=" << vdc << "\nrSrc=" << rSrc << "\nzpp=" << zpp << "\nmatrixScale=" << matrixScale
          << "\ndbfsToDbm=" << dbfsToDbm << "\nstageGainDb=" << stageGainDb << "\nbPlus=" << bPlus << "\nrk=" << rk
          << "\ntubePathEnabled=" << tubePathEnabled << "\ntubeGridDrive=" << tubeGridDrive
          << "\ntubeOutputScale=" << tubeOutputScale << "\ntubeK=" << tubeK
          << "\ntubeVdc=" << tubeVdc << "\n";
        return o.str();
    }

    // key=value lines, '#' comments. Unknown, malformed, non-finite and out-of-range values are ignored.
    // Called only during prepareToPlay, never from the audio thread. Returns number of keys applied.
    int fromText(const std::string& s) {
        std::istringstream in(s); std::string line; int n = 0;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            const auto p = line.find('=');
            if (p == std::string::npos) continue;
            const std::string key = line.substr(0, p);
            const std::string valueText = line.substr(p + 1);
            double v; std::size_t consumed = 0;
            try { v = std::stod(valueText, &consumed); } catch (...) { continue; }
            if (valueText.find_first_not_of(" \t\r", consumed) != std::string::npos) continue;
            if (!validValue(key, v)) continue;

            double* target = key == "k" ? &k : key == "vdc" ? &vdc : key == "rSrc" ? &rSrc
                         : key == "zpp" ? &zpp : key == "matrixScale" ? &matrixScale
                         : key == "dbfsToDbm" ? &dbfsToDbm : key == "stageGainDb" ? &stageGainDb
                         : key == "bPlus" ? &bPlus : key == "rk" ? &rk
                         : key == "tubePathEnabled" ? &tubePathEnabled
                         : key == "tubeGridDrive" ? &tubeGridDrive : key == "tubeOutputScale" ? &tubeOutputScale
                         : key == "tubeK" ? &tubeK : key == "tubeVdc" ? &tubeVdc
                         : nullptr;
            if (target) { *target = v; ++n; }
        }
        return n;
    }
};
}

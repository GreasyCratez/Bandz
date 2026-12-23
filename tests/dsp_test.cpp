// Bandz DSP tests: the filter's response measured on the engine, then the Lab set's common tests on the real plugin.
// Build and run: python tools/run_tests.py
//
// The engine raises the wet by a level makeup that depends only on where the band is (bnd_engine.h). The response
// checks below are of the filter itself: measured gain minus that makeup (Engine::makeupDb). The makeup is printed
// and bounded, and the stopbands are also checked with the makeup left in.
#include "../src/Bandz.cpp"
#include "gc_stress.h"
#include "lab_test.h"

#include <chrono>

using bnd::Engine;

namespace {

struct Run
{
    Engine e;
    float v[Engine::kNum];
    std::vector<float> oL, oR;
    Run() { for (int i = 0; i < Engine::kNum; ++i) v[i] = Engine::kDesc[i].def; e.prepare(48000.0f); }
    template <class F> void go(int frames, F in)
    {
        float iL[lab::kChunk], iR[lab::kChunk], wL[lab::kChunk], wR[lab::kChunk];
        for (int pos = 0; pos < frames; pos += lab::kChunk)
        {
            const int n = std::min(lab::kChunk, frames - pos);
            for (int i = 0; i < n; ++i) iL[i] = iR[i] = in((int)oL.size() + i);
            e.process(v, iL, iR, wL, wR, n);
            oL.insert(oL.end(), wL, wL + n); oR.insert(oR.end(), wR, wR + n);
        }
    }
};

float sine(int i, double hz) { return 0.25f * (float)std::sin(6.283185307179586 * hz * i / 48000.0); }

// gain of a 0.25 sine through the engine, in dB (left channel, after half a second of settling)
double totalDb(Run& r, double hz)
{
    r.go(48000, [hz](int i) { return sine(i, hz); });
    return lab::test::rmsDb(r.oL, 24000) - 20.0 * std::log10(0.25 / std::sqrt(2.0));
}

struct Resp { double filter, total; };
Resp resp(int slope, int mode, double hz)
{
    Run r;
    r.v[bnd::kSlope] = (float)slope; r.v[bnd::kMode] = (float)mode;      // Center 1000, Width 2: edges 500 and 2000
    const double t = totalDb(r, hz);
    return { t - r.e.makeupDb(0), t };
}

}  // namespace

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    using namespace bnd;
    {   // 48 dB per octave band pass
        const Resp c = resp(2, 0, 1000.0), lo = resp(2, 0, 250.0), hi = resp(2, 0, 4000.0);
        std::printf("  Pass 48 dB: centre %+.2f, 250 Hz %+.1f, 4 kHz %+.1f dB (makeup %+.1f)\n", c.filter, lo.filter, hi.filter, c.total - c.filter);
        LAB_CHECK(std::fabs(c.filter) < 1.0, "centre is not unity: %.2f dB", c.filter);
        LAB_CHECK(lo.filter < -40.0 && hi.filter < -40.0, "48 dB stopband too high");
        LAB_CHECK(lo.total < -40.0 && hi.total < -40.0, "48 dB stopband with makeup too high: %.1f %.1f", lo.total, hi.total);
        LAB_CHECK(c.total - c.filter > 4.0 && c.total - c.filter < 10.01, "makeup %.1f dB", c.total - c.filter);
    }
    {   // reject: the middle is gone, the outsides stay
        const Resp c = resp(2, 1, 1000.0), lo = resp(2, 1, 125.0), hi = resp(2, 1, 8000.0);
        std::printf("  Reject 48 dB: centre %+.1f, 125 Hz %+.2f, 8 kHz %+.2f dB\n", c.filter, lo.filter, hi.filter);
        LAB_CHECK(c.total < -40.0, "Reject centre %.1f dB", c.total);
        LAB_CHECK(std::fabs(lo.filter) < 1.0 && std::fabs(hi.filter) < 1.0, "Reject outsides are not unity");
    }
    {   // the gentler slopes
        const Resp a = resp(0, 0, 250.0), b = resp(0, 0, 4000.0), m = resp(1, 0, 250.0);
        std::printf("  12 dB one octave out: %+.1f / %+.1f dB; 24 dB: %+.1f dB\n", a.filter, b.filter, m.filter);
        LAB_CHECK(std::fabs(a.filter + 12.0) < 2.0, "12 dB slope: %.1f dB", a.filter);
        LAB_CHECK(b.filter < -10.0 && b.filter > -18.0, "12 dB slope, top: %.1f dB", b.filter);
        LAB_CHECK(std::fabs(m.filter + 24.0) < 2.0, "24 dB slope: %.1f dB", m.filter);
    }
    {   // Reso raises the edge
        Run r0, r1;
        r1.v[kReso] = 100;
        auto quiet = [](Run& r) {           // a small tone, so the engine's output ceiling stays out of the measurement
            r.go(48000, [](int i) { return 0.1f * sine(i, 500.0); });
            return lab::test::rmsDb(r.oL, 24000) - 20.0 * std::log10(0.025 / std::sqrt(2.0)) - r.e.makeupDb(0);
        };
        const double d0 = quiet(r0), d1 = quiet(r1);
        std::printf("  Reso at the low edge: %+.1f dB -> %+.1f dB\n", d0, d1);
        LAB_CHECK(d1 - d0 > 15.0, "Reso peak only %.1f dB", d1 - d0);
    }
    {   // Spread pulls left and right apart, Flip swaps them
        for (int flip = 0; flip < 2; ++flip)
        {
            Run r;
            r.v[kSpread] = 2; r.v[kFlip] = (float)flip;                  // left band 250 .. 1000, right 1000 .. 4000
            r.go(48000, [](int i) { return sine(i, 400.0); });
            const double l = lab::test::rmsDb(r.oL, 24000), rr = lab::test::rmsDb(r.oR, 24000);
            std::printf("  Spread +2, Flip %d, 400 Hz: L %.1f R %.1f dB\n", flip, l, rr);
            LAB_CHECK(flip ? rr - l > 30.0 : l - rr > 30.0, "Spread / Flip wrong");
        }
    }
    {   // the LFO sweeps the band: a fixed tone above it comes and goes
        Run r;
        r.v[kLfoDepth] = 4; r.v[kLfoRate] = 1.0f;
        r.go(96000, [](int i) { return sine(i, 4000.0); });
        double lo = 0.0, hi = -300.0;
        for (size_t i = 24000; i + 2400 <= r.oL.size(); i += 2400)
        {
            std::vector<float> w(r.oL.begin() + (long)i, r.oL.begin() + (long)(i + 2400));
            const double db = lab::test::rmsDb(w, 0);
            lo = std::min(lo, db); hi = std::max(hi, db);
        }
        std::printf("  LFO 4 oct on a 4 kHz tone: %.1f .. %.1f dB\n", lo, hi);
        LAB_CHECK(hi - lo > 30.0, "LFO does not move the band");
    }
    {   // switching Slope and Mode under a tone: no jump larger than the tone's own steps by much
        Run r;
        float worst = 0.0f;
        for (int k = 0; k < 12; ++k)
        {
            r.v[kSlope] = (float)(k % 3); r.v[kMode] = (float)((k / 3) % 2);
            r.go(4800, [](int i) { return sine(i, 200.0); });
        }
        for (size_t i = 1; i < r.oL.size(); ++i) worst = std::max(worst, std::fabs(r.oL[i] - r.oL[i - 1]));
        std::printf("  Slope / Mode switching: largest sample step %.3f\n", (double)worst);
        LAB_CHECK(worst < 0.1f, "switching clicks: %.3f", (double)worst);
    }
    {   // worst case: full resonance, full drive, full-scale input, fast wide LFO, controls jumping
        float pk = 0.0f;
        for (int drive = 0; drive < 2; ++drive)
        {
            Run r;
            r.v[kReso] = 100; r.v[kDrive] = 24.0f * (float)drive; r.v[kWidth] = 0.1f; r.v[kSmooth] = 0;
            r.v[kLfoDepth] = 4; r.v[kLfoRate] = 20; r.v[kLfoShape] = 3;
            for (int k = 0; k < 20; ++k)
            {
                r.v[kCenter] = k % 2 ? 23.0f : 20000.0f;
                if (k > 9) r.v[kCenter] = 300.0f;
                r.go(48000, [](int i) { return (i / 80) % 2 ? 1.0f : -1.0f; });
            }
            pk = std::max(pk, std::max(lab::test::peakOf(r.oL), lab::test::peakOf(r.oR)));
        }
        std::printf("  Reso 100, full-scale square, 20 s twice: peak %.2f\n", (double)pk);
        LAB_CHECK(std::isfinite(pk) && pk < 6.0f, "runaway: peak %.2f", (double)pk);
    }
    {   // speed on this computer
        Run r;
        r.v[kReso] = 50; r.v[kDrive] = 12; r.v[kLfoDepth] = 3; r.v[kLfoRate] = 5; r.v[kSpread] = 1;
        r.oL.reserve(48000 * 20); r.oR.reserve(48000 * 20);
        const auto t0 = std::chrono::steady_clock::now();
        r.go(48000 * 20, [](int i) { return (float)((i % 218) / 218.0 - 0.5); });
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("  engine, 48 dB with the LFO running: %.2f %% of one core on this computer\n", s / 20.0 * 100.0);
    }
    return lab::test::common<Engine>() ? 1 : 0;
}

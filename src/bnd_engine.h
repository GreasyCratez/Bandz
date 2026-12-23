// bnd_engine.h - Bandz: the sound, the parameter table and the factory programs.
//
// A very steep band filter for sound design: keep one band of the sound (Pass) or cut it out (Reject), move it with
// the XY pad or the LFO, and pull the left and right bands apart.
//
// Signal flow (stereo, one filter pair per channel):
//
//                 Drive                  Pass:    high-pass (low edge) --> low-pass (high edge)
//   in --> gain --> soft clip --+-->  or Reject:  low-pass (low edge) + high-pass (high edge), side by side
//                                                 --> level makeup --> Flip (swap L / R) --> wet
//
//   low edge = Center x 2^(-Width/2), high edge = Center x 2^(+Width/2), kept inside 20 Hz .. 0.45 x sample rate.
//   Each edge is a cascade of 1, 2 or 4 Butterworth biquads (12, 24 or 48 dB per octave; RBJ cookbook formulas).
//
// Controls (the order is permanent once released: append only):
//   Center     middle of the band, 23 Hz .. 20 kHz                                          (pad, left / right)
//   Width      how wide the band is, 0.1 .. 10 octaves                                      (pad, up / down)
//   Slope      steepness of the edges: 12, 24 or 48 dB per octave
//   Mode       Pass keeps the band, Reject removes it
//   Spread     moves the left band down and the right band up (negative: the other way), up to 2 octaves apart
//   Reso       a peak at each edge
//   Drive      gain into a soft clip before the filter; the level is pulled back afterwards
//   Smooth     lag on the band's movement (Center and Width), 0 .. 2 s
//   LFO Rate   speed of the LFO that moves Center
//   LFO Depth  how far it sweeps, 0 .. 4 octaves from bottom to top
//   LFO Shape  Sine, Triangle, Ramp, Steps (a new random place each cycle), Drift (smooth random)
//   Flip       swaps the left and right outputs
//
// Level makeup: a band filter throws away most of the sound, so the wet is raised by a fixed amount worked out from
// where the band is (not from the input): a narrow band up to +10 dB, a wide one hardly at all. It does not change
// the shape of the filter (docs/DESIGN.md).
// CPU: at most 16 biquads per sample; no transcendental functions per sample.
//
// SPDX-License-Identifier: MIT
#ifndef BND_ENGINE_H
#define BND_ENGINE_H

#include "lab_kit.h"

#include <cstdio>

namespace bnd {

using namespace lab;

enum P { kCenter, kWidth, kSlope, kMode, kSpread, kReso, kDrive, kSmooth, kLfoRate, kLfoDepth, kLfoShape, kFlip, kNum };

static constexpr const char* const kSlopeNames[] = { "12 dB", "24 dB", "48 dB" };
static constexpr const char* const kModeNames[] = { "Pass", "Reject" };
static constexpr const char* const kShapeNames[] = { "Sine", "Triangle", "Ramp", "Steps", "Drift" };

class Engine
{
public:
    static constexpr int kNum = bnd::kNum;
    static constexpr int kPadX = kCenter, kPadY = kWidth;
    static constexpr Desc kDesc[kNum] = {
        { "center",   "Center",    23.0f, 20000.0f, 1000.0f, kLog,    uHz,   true,  nullptr },
        { "width",    "Width",     0.1f,  10.0f,    2.0f,    kLog,    uNone, true,  nullptr },
        { "slope",    "Slope",     0.0f,  2.0f,     2.0f,    kChoice, uNone, false, kSlopeNames },
        { "mode",     "Mode",      0.0f,  1.0f,     0.0f,    kChoice, uNone, false, kModeNames },
        { "spread",   "Spread",    -2.0f, 2.0f,     0.0f,    kLin,    uNone, true,  nullptr },
        { "reso",     "Reso",      0.0f,  100.0f,   0.0f,    kLin,    uPct,  true,  nullptr },
        { "drive",    "Drive",     0.0f,  24.0f,    0.0f,    kLin,    uDb,   true,  nullptr },
        { "smooth",   "Smooth",    0.0f,  2000.0f,  30.0f,   kSkew,   uMs,   true,  nullptr },
        { "lforate",  "LFO Rate",  0.02f, 20.0f,    0.5f,    kLog,    uHz,   true,  nullptr },
        { "lfodepth", "LFO Depth", 0.0f,  4.0f,     0.0f,    kLin,    uNone, true,  nullptr },
        { "lfoshape", "LFO Shape", 0.0f,  4.0f,     0.0f,    kChoice, uNone, false, kShapeNames },
        { "flip",     "Flip",      0.0f,  1.0f,     0.0f,    kSwitch, uNone, false, nullptr },
    };
    static bool format(int i, float v, char* out, size_t len)
    {
        if (i == kWidth || i == kLfoDepth) { std::snprintf(out, len, "%.1f oct", (double)v); return true; }
        if (i == kSpread)
        {
            if (std::fabs(v) < 0.005f) std::snprintf(out, len, "0 oct");
            else std::snprintf(out, len, "%+.2f oct", (double)v);
            return true;
        }
        return false;
    }

    struct Prog { const char* name; float v[kNum]; float mix, glide, wander; };
    //                      cent   width slp md spread reso drive smth rate   depth shp flip    mix  glide wander
    static constexpr Prog kProgs[] = {
        { "Open Band",       { 1000, 2.0f, 2, 0,  0,     0,   0,   30,  0.5f,  0,    0,  0 },   100, 2.0f, 0 },
        { "Telephone Wire",  { 1100, 2.6f, 2, 0,  0,     20,  9,   30,  0.5f,  0,    0,  0 },   100, 1.0f, 0 },
        { "Warm Window",     { 420,  4.0f, 0, 0,  0.3f,  0,   4,   80,  0.1f,  0.5f, 0,  0 },   100, 2.5f, 0 },
        { "Hollow Middle",   { 900,  2.5f, 2, 1,  0,     25,  0,   60,  0.15f, 1.0f, 0,  0 },   100, 3.0f, 0 },
        { "Slow Tide",       { 700,  2.2f, 1, 0,  0.5f,  20,  0,   200, 0.08f, 3.0f, 0,  0 },   100, 5.0f, 15 },
        { "Split Horizon",   { 600,  3.8f, 2, 0,  1.0f,  15,  0,   60,  0.2f,  0.6f, 1,  0 },   100, 3.0f, 0 },
        { "Rising Stairs",   { 800,  1.6f, 2, 0,  0.4f,  40,  0,   10,  4.0f,  2.5f, 3,  0 },   100, 1.0f, 0 },
        { "Sawtooth Sweep",  { 650,  2.0f, 1, 0,  0,     45,  3,   10,  1.0f,  3.0f, 2,  0 },   100, 1.5f, 0 },
        { "Twin Notches",    { 1400, 1.2f, 1, 1,  -1.2f, 40,  0,   40,  0.3f,  2.0f, 1,  1 },   100, 2.0f, 0 },
        { "Singing Edges",   { 560,  1.7f, 1, 0,  0,     22,  0,   120, 0.12f, 1.5f, 0,  0 },   90,  4.0f, 20 },
        { "Burnt Speaker",   { 850,  2.4f, 2, 0,  -0.3f, 25,  15,  30,  0.5f,  0,    0,  0 },   100, 0.5f, 0 },
        { "Wandering Lens",  { 1000, 2.0f, 2, 0,  0.8f,  25,  0,   400, 0.25f, 2.0f, 4,  0 },   100, 6.0f, 60 },
    };
    static constexpr int kNumProgs = (int)(sizeof(kProgs) / sizeof(kProgs[0]));

    void prepare(float fs) { fs_ = fs; reset(); }

    void reset()
    {
        for (int c = 0; c < 2; ++c)
            for (int b = 0; b < 2; ++b) { bank_[c][b] = Bank(); }
        rng_.seed(0xba9d5u);
        phase_ = 0.0f;
        stepA_ = rng_.b(); stepB_ = rng_.b();
        lfo_ = 0.0f;
        fade_ = 1.0f;
        snap_ = true;
    }

    // The level makeup now applied to a channel, in dB (for the tests: filter response = measured - this).
    float makeupDb(int ch) const { return makeupDb_[ch & 1]; }

    // n <= lab::kChunk; in and out never overlap. Writes the wet signal only.
    void process(const float* v, const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        const float center = std::log2(clampf(v[kCenter], 23.0f, 20000.0f));
        const float width = clampf(v[kWidth], 0.1f, 10.0f);
        const int slope = (int)(clampf(v[kSlope], 0.0f, 2.0f) + 0.5f);
        const int mode = v[kMode] >= 0.5f ? 1 : 0;
        const float spread = clampf(v[kSpread], -2.0f, 2.0f);
        const float reso = clampf(v[kReso], 0.0f, 100.0f) * 0.01f;
        const float driveDb = clampf(v[kDrive], 0.0f, 24.0f);
        const float smooth = clampf(v[kSmooth], 0.0f, 2000.0f) * 0.001f;
        const float rate = clampf(v[kLfoRate], 0.02f, 20.0f);
        const float depth = clampf(v[kLfoDepth], 0.0f, 4.0f);
        const int shape = (int)(clampf(v[kLfoShape], 0.0f, 4.0f) + 0.5f);
        const float flip = v[kFlip] >= 0.5f ? 1.0f : 0.0f;

        const float blockRate = fs_ / (float)n;
        const float move = OnePole::coef(std::max(0.005f, smooth * 0.33f), blockRate);
        const float quick = OnePole::coef(0.012f, blockRate);
        const float lfoA = OnePole::coef(0.003f, blockRate);
        const float drive = dbToGain(driveDb);
        // a nominal level of 0.18 comes out of the clipper where it went in
        const float comp = 0.18f / softLimit(0.18f * drive);

        if (snap_)
        {
            center_ = center; width_ = width; spread_ = spread; reso_ = reso; depth_ = depth;
            drive_ = drive; comp_ = comp; flip_ = flip; slope_ = slope; mode_ = mode;
        }
        center_ += move * (center - center_);
        width_ += move * (width - width_);
        spread_ += quick * (spread - spread_);
        reso_ += quick * (reso - reso_);
        depth_ += quick * (depth - depth_);

        phase_ += rate * (float)n / fs_;
        if (phase_ >= 1.0f) { phase_ -= std::floor(phase_); stepA_ = stepB_; stepB_ = rng_.b(); }
        lfo_ += lfoA * (lfoValue(shape) - lfo_);
        const float centreNow = center_ + 0.5f * depth_ * lfo_;

        // Slope or Mode changed: fade out, swap the filters, fade in (about 4 ms each way)
        const float fadeStep = 1.0f / (0.004f * fs_);
        bool wantSwap = slope != slope_ || mode != mode_;
        if (wantSwap && fade_ <= 0.0f)
        {
            slope_ = slope; mode_ = mode;
            for (int c = 0; c < 2; ++c)
                for (int b = 0; b < 2; ++b) bank_[c][b] = Bank();
            wantSwap = false;
            fresh_ = true;
        }
        const bool fresh = snap_ || fresh_;
        fresh_ = false;
        for (int c = 0; c < 2; ++c)
            design(c, centreNow + (c == 0 ? -0.5f : 0.5f) * spread_, fresh);
        snap_ = false;

        const float dDrive = (drive - drive_) / (float)n, dComp = (comp - comp_) / (float)n;
        const float flipStep = 1.0f / (0.01f * fs_);
        const int sections = 1 << slope_;
        const float* in[2] = { inL, inR };
        float wet[2][kChunk];
        for (int c = 0; c < 2; ++c)
        {
            float g = drive_, k = comp_;
            float a[kChunk], b[kChunk];
            for (int i = 0; i < n; ++i)
            {
                g += dDrive; k += dComp;
                a[i] = softLimit(in[c][i] * g) * k;
            }
            if (mode_ == 0)
            {
                bank_[c][0].run(a, sections, n);
                bank_[c][1].run(a, sections, n);
            }
            else
            {
                std::memcpy(b, a, sizeof(float) * (size_t)n);
                bank_[c][0].run(a, sections, n);
                bank_[c][1].run(b, sections, n);
                for (int i = 0; i < n; ++i) a[i] += b[i];
            }
            float m = gain_[c];
            const float dm = (gainTo_[c] - gain_[c]) / (float)n;
            for (int i = 0; i < n; ++i)
            {
                m += dm;
                wet[c][i] = 0.9f * softUnity(a[i] * m * (1.0f / 0.9f));      // straight below 0.63, never beyond 0.89
            }
            gain_[c] = gainTo_[c];
        }
        drive_ = drive; comp_ = comp;

        for (int i = 0; i < n; ++i)
        {
            fade_ = clampf(fade_ + (wantSwap ? -fadeStep : fadeStep), 0.0f, 1.0f);
            flip_ += clampf(flip - flip_, -flipStep, flipStep);
            outL[i] = lerp(wet[0][i], wet[1][i], flip_) * fade_;
            outR[i] = lerp(wet[1][i], wet[0][i], flip_) * fade_;
        }
    }

private:
    static constexpr int kSections = 4;

    // A cascade of up to four biquads (transposed direct form II) whose coefficients ramp across the block.
    struct Bank
    {
        float c[kSections][5] = {};     // b0 b1 b2 a1 a2, where the ramp starts
        float t[kSections][5] = {};     // where it ends
        float z[kSections][2] = {};
        void run(float* x, int sections, int n)
        {
            const float step = 1.0f / (float)n;
            for (int s = 0; s < sections; ++s)
            {
                float b0 = c[s][0], b1 = c[s][1], b2 = c[s][2], a1 = c[s][3], a2 = c[s][4];
                const float d0 = (t[s][0] - b0) * step, d1 = (t[s][1] - b1) * step, d2 = (t[s][2] - b2) * step,
                            d3 = (t[s][3] - a1) * step, d4 = (t[s][4] - a2) * step;
                float z1 = z[s][0], z2 = z[s][1];
                for (int i = 0; i < n; ++i)
                {
                    b0 += d0; b1 += d1; b2 += d2; a1 += d3; a2 += d4;
                    const float in = x[i];
                    const float y = b0 * in + z1;
                    z1 = b1 * in - a1 * y + z2;
                    z2 = b2 * in - a2 * y;
                    x[i] = y;
                }
                z[s][0] = z1; z[s][1] = z2;
                for (int k = 0; k < 5; ++k) c[s][k] = t[s][k];
            }
        }
    };

    float lfoValue(int shape) const
    {
        const float p = phase_;
        switch (shape)
        {
            case 1: return p < 0.25f ? 4.0f * p : (p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f);
            case 2: return 2.0f * p - 1.0f;
            case 3: return stepB_;
            case 4: return lerp(stepA_, stepB_, p * p * (3.0f - 2.0f * p));
            default: return std::sin(kTwoPi * p);
        }
    }

    // Share of a typical programme's energy between two points (in octaves, log2 Hz): flat per octave up to 300 Hz,
    // falling 3 dB per octave above, from 30 Hz to 16 kHz.
    static float energy(float oct)
    {
        const float lo = 4.907f, knee = 8.229f, hi = 13.966f;        // log2 of 30, 300, 16000
        const float x = clampf(oct, lo, hi);
        if (x <= knee) return x - lo;
        return (knee - lo) + (1.0f - std::exp2(knee - x)) * 1.4427f;
    }

    // Coefficients and level makeup for one channel, once per call.
    void design(int ch, float centreOct, bool fresh)
    {
        const float loOct = std::log2(20.0f), hiOct = std::log2(0.45f * fs_);
        const float e0 = clampf(centreOct - 0.5f * width_, loOct, hiOct);
        const float e1 = clampf(centreOct + 0.5f * width_, loOct, hiOct);

        const float share = clampf((energy(e1) - energy(e0)) / energy(14.0f), 0.0f, 1.0f);
        const float kept = mode_ == 0 ? share : 1.0f - share;
        const float lift = clampf(-8.0f * std::log10(std::max(kept, 0.001f)), 0.0f, mode_ == 0 ? 10.0f : 6.0f);
        makeupDb_[ch] = lift - 10.0f * reso_;                            // the edge peaks add level of their own
        gainTo_[ch] = dbToGain(makeupDb_[ch]);
        if (fresh) gain_[ch] = gainTo_[ch];

        const bool reject = mode_ == 1;
        edge(bank_[ch][0], std::exp2(e0), !reject, fresh);              // Pass: high-pass at the low edge
        edge(bank_[ch][1], std::exp2(e1), reject, fresh);               // Pass: low-pass at the high edge
    }

    void edge(Bank& bk, float hz, bool highPass, bool fresh)
    {
        // Butterworth section Qs, lowest first; the last one is the one Reso raises
        static constexpr float kQ[3][kSections] = { { 0.7071f, 0, 0, 0 },
                                                    { 0.5412f, 1.3066f, 0, 0 },
                                                    { 0.5098f, 0.6013f, 0.9000f, 2.5629f } };
        const float w = kTwoPi * hz / fs_;
        const float cs = std::cos(w), sn = std::sin(w);
        const int sections = 1 << slope_;
        const float peak = std::exp2(3.5f * reso_);
        for (int s = 0; s < sections; ++s)
        {
            const float q = kQ[slope_][s] * (s == sections - 1 ? peak : 1.0f);
            const float alpha = sn / (2.0f * q);
            const float inv = 1.0f / (1.0f + alpha);
            const float b1 = (highPass ? -(1.0f + cs) : 1.0f - cs) * inv;
            const float b0 = (highPass ? -0.5f : 0.5f) * b1;
            const float t[5] = { b0, b1, b0, -2.0f * cs * inv, (1.0f - alpha) * inv };
            for (int k = 0; k < 5; ++k)
            {
                bk.t[s][k] = t[k];
                if (fresh) bk.c[s][k] = t[k];
            }
        }
    }

    float fs_ = 44100.0f;
    Bank bank_[2][2];
    Rng rng_;
    float phase_ = 0.0f, stepA_ = 0.0f, stepB_ = 0.0f, lfo_ = 0.0f;
    float center_ = 10.0f, width_ = 2.0f, spread_ = 0.0f, reso_ = 0.0f, depth_ = 0.0f;
    float drive_ = 1.0f, comp_ = 1.0f, flip_ = 0.0f, fade_ = 1.0f;
    float gain_[2] = { 1.0f, 1.0f }, gainTo_[2] = { 1.0f, 1.0f }, makeupDb_[2] = {};
    int slope_ = 2, mode_ = 0;
    bool snap_ = true, fresh_ = false;
};

}  // namespace bnd

#endif  // BND_ENGINE_H

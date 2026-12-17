// DRENAZHA – 2x -> 1x half-band decimator (from SHEMSINT)
#pragma once
#include "DspUtil.h"
#include <algorithm>
#include <iterator>

namespace drz
{
// ------------------------------------------------------------------------------------
// 2× → 1× half-band FIR decimator (Kaiser windowed sinc, 127 taps)
// ------------------------------------------------------------------------------------
class Decimator2x
{
public:
    static constexpr int N = 127;
    Decimator2x()
    {
        const double beta = 8.6, fc = 0.5 * 22000.0 / 24000.0 * 0.5 * 2.0; // normalized to fs_in: 0.229
        double sum = 0;
        auto bessel0 = [] (double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
        for (int i = 0; i < N; ++i)
        {
            double m = i - (N - 1) / 2.0;
            double sinc = (m == 0) ? 2 * fc * 0.5 : std::sin (2 * drz::kPiD * fc * 0.5 * m) / (drz::kPiD * m);
            double w = bessel0 (beta * std::sqrt (1 - (2 * m / (N - 1)) * (2 * m / (N - 1)))) / bessel0 (beta);
            h[i] = (float) (sinc * w); sum += h[i];
        }
        for (auto& v : h) v = (float) (v / sum);
        reset();
    }
    void reset() { std::fill (std::begin (buf), std::end (buf), 0.0f); pos = 0; }
    // push two input samples, get one output
    inline float process (float a, float b)
    {
        push (a); push (b);
        float acc = 0;
        int p = pos;
        for (int i = 0; i < N; ++i) { p = (p - 1) & (kBuf - 1); acc += h[i] * buf[p]; }
        return acc;
    }
private:
    static constexpr int kBuf = 256;
    float h[N]; float buf[kBuf]; int pos = 0;
    inline void push (float v) { buf[pos] = v; pos = (pos + 1) & (kBuf - 1); }
};

} // namespace drz

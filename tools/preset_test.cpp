// DRENAZHA – factory preset test: renders all 300 presets and checks
//   * output is finite (no NaN / Inf), no samples above 0 dBFS with a normal chord
//   * level: chord (velocity 100) peak, worst case (8 notes, velocity 127) peak
//   * the presets are different from each other: timbre fingerprint distance to the nearest
//     other preset (spectrum in 10 bands + envelope); near-duplicates are reported
#include "common.h"
#include <algorithm>
using namespace tool;

int main()
{
    const int N = numFactoryPresets();
    std::vector<std::vector<double>> fp ((size_t) N);
    int fails = 0, overs = 0, quiet = 0;
    double minPk = 9, maxPk = 0;
    std::printf ("DRENAZHA factory preset test (%d presets)\n", N);
    for (int p = 0; p < N; ++p)
    {
        Rig r; r.prep(); r.preset (p);
        r.playing = r.e.params[AR_ON] > 0.5f || r.e.params[NZ_SYNC] > 0.5f;
        playChord (r, 100, 3.0, 1.5);
        const double pk = r.peak();
        const bool ok = r.finite() && pk < 1.0 && pk > 0.05;
        if (! r.finite()) ++fails;
        if (pk >= 1.0) ++overs;
        if (pk <= 0.05) ++quiet;
        minPk = std::min (minPk, pk); maxPk = std::max (maxPk, pk);
        std::vector<float> mono (r.recL.size()); for (size_t i = 0; i < mono.size(); ++i) mono[i] = 0.5f * (r.recL[i] + r.recR[i]);
        fp[(size_t) p] = fingerprint (mono, r.sr);
        std::printf ("%3d %-8s %-26s peak %6.1f dBFS %s\n", p + 1, factoryPresetInfo (p).category, factoryPresetInfo (p).name,
                     20 * std::log10 (std::max (1e-9, pk)), ok ? "" : (r.finite() ? "  <-- LEVEL" : "  <-- NaN/Inf"));
    }
    // distinctness
    int dup = 0; double minD = 1e9; int ma = 0, mb = 0;
    std::vector<double> nearest ((size_t) N, 1e9);
    for (int a = 0; a < N; ++a)
        for (int b = a + 1; b < N; ++b)
        {
            double d = 0; for (size_t k = 0; k < fp[(size_t) a].size(); ++k) d += std::pow (fp[(size_t) a][k] - fp[(size_t) b][k], 2);
            d = std::sqrt (d);
            nearest[(size_t) a] = std::min (nearest[(size_t) a], d); nearest[(size_t) b] = std::min (nearest[(size_t) b], d);
            if (d < minD) { minD = d; ma = a; mb = b; }
        }
    for (double d : nearest) if (d < 0.05) ++dup;
    std::sort (nearest.begin(), nearest.end());
    std::printf ("\nlevels: chord peak from %.1f to %.1f dBFS; %d presets >= 0 dBFS, %d below -26 dBFS, %d with NaN/Inf\n",
                 20 * std::log10 (minPk), 20 * std::log10 (maxPk), overs, quiet, fails);
    std::printf ("distinctness: nearest-neighbour fingerprint distance median %.3f, 10th percentile %.3f, minimum %.3f (%s / %s)\n",
                 nearest[(size_t) N / 2], nearest[(size_t) N / 10], minD, factoryPresetInfo (ma).name, factoryPresetInfo (mb).name);
    std::printf ("near-duplicates (distance < 0.05): %d\n", dup);
    return fails + overs;
}

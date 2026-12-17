// DRENAZHA – preset level calibration.  Renders every factory preset with a 4-note chord
// (velocity 100) and writes tools/trims.json so that chord peaks near -6 dBFS (PATCH level),
// then checks the worst case (8 notes, velocity 127) against -1 dBFS.
//   drenazha_calibrate_presets <path/to/tools/trims.json>
#include "common.h"
using namespace tool;

int main (int argc, char** argv)
{
    const std::string out = argc > 1 ? argv[1] : "tools/trims.json";
    std::string json = "{\n";
    for (int p = 0; p < numFactoryPresets(); ++p)
    {
        Rig r; r.prep(); r.preset (p);
        float v[NUM_PARAMS]; applyFactoryPreset (p, v);
        const float current = v[PATCH_LVL];
        r.e.params[PATCH_LVL] = 1.0f;                         // measure at unity
        r.playing = r.e.params[AR_ON] > 0.5f || r.e.params[NZ_SYNC] > 0.5f;
        playChord (r, 100, 3.0, 1.5);
        const double pk = std::max (1e-6, r.peak());
        double trim = 0.5 / pk;                                 // -6 dBFS
        // worst case: 8 notes, velocity 127, across three registers
        Rig w; w.prep(); w.preset (p); w.e.params[PATCH_LVL] = (float) trim; w.playing = r.playing;
        for (int n : { 36, 43, 48, 55, 60, 64, 67, 72 }) w.msg (0, 0x90, n, 127);
        w.run (3.0); for (int n : { 36, 43, 48, 55, 60, 64, 67, 72 }) w.msg (0, 0x80, n, 0); w.run (1.5);
        const double wpk = w.peak();
        if (wpk > 0.89) trim *= 0.89 / wpk;                     // keep the worst case at or below -1 dBFS
        trim = std::min (4.0, std::max (0.05, trim));
        char line[128]; std::snprintf (line, sizeof line, "  \"%d\": %.4f%s\n", p, trim, p + 1 < numFactoryPresets() ? "," : "");
        json += line;
        std::printf ("%3d %-8s %-28s chord pk %6.3f  worst %6.3f  trim %.3f (was %.3f)\n", p, factoryPresetInfo (p).category, factoryPresetInfo (p).name, pk, wpk, trim, current);
    }
    json += "}\n";
    FILE* f = std::fopen (out.c_str(), "w"); if (! f) return 1; std::fputs (json.c_str(), f); std::fclose (f);
    return 0;
}

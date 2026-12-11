// kb_nan_scan - checks the rendered kick for NaN / Inf values.
// A NaN in the output buffer would make the host (and its meters) see silence,
// while the plugin's own meter (peak with std::max) would still show a level.
#include <cstdio>
#include <cmath>
#include <algorithm>

#include "../core/kb_engine.h"

int main() {
    int bad = 0;

    for (int style = 0; style < kb::styleCount(); ++style) {
        for (int chaos = 0; chaos <= 2; ++chaos) {
            kb::Engine engine;
            engine.prepare (48000.0);
            auto& p = engine.mutableParams();
            p.style = style;
            p.chaosCount = chaos;
            p.bpm = 132.f;

            engine.renderKick (42 + style * 7 + chaos);

            const auto& l = engine.postL();
            const auto& r = engine.postR();
            int nan = 0, inf = 0;
            float peak = 0.f;

            auto scan = [&] (const std::vector<float>& v) {
                for (float s : v) {
                    if (std::isnan (s)) ++nan;
                    else if (std::isinf (s)) ++inf;
                    else peak = std::max (peak, std::fabs (s));
                }
            };
            scan (l);
            scan (r);

            std::printf ("style %d chaos %d: len %zu/%zu  nan %d  inf %d  peak %.5f\n",
                         style, chaos, l.size(), r.size(), nan, inf, peak);

            if (nan > 0 || inf > 0) ++bad;
        }
    }

    std::printf ("%s\n", bad == 0 ? "NO NON-FINITE VALUES" : "NON-FINITE VALUES FOUND");
    return bad == 0 ? 0 : 1;
}

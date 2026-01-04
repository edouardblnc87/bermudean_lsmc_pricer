#include <cassert>
#include <cmath>
#include <iostream>

#include "SABRSimulator.hpp"

int main() {
    std::cout << "[test_sabr] Starting...\n";

    // 1) Boundary conditions test: F_t > 0 and alpha_t > 0
    {
        SABRSimulator::Parameters p;
        p.F_init = 100.0;
        p.alpha_init = 0.2;
        p.beta = 0.5;
        p.nu = 0.4;
        p.correl = -0.3;

        SABRSimulator sim(p, 123);
        auto [F, alpha] = sim.simulate_F_Path(2000, 1.0);

        double minF = 1e100, minA = 1e100;
        for (size_t i = 0; i < F.size(); ++i) {
            minF = std::min(minF, F[i]);
            minA = std::min(minA, alpha[i]);
            assert(F[i] > 0.0);
            assert(alpha[i] > 0.0);
        }

        std::cout << "[test_sabr] Boundary OK: min(F)=" << minF
                  << " min(alpha)=" << minA << "\n";
    }

    // 2) Consistency test: if nu=0, alpha must remain constant
    {
        SABRSimulator::Parameters p;
        p.F_init = 100.0;
        p.alpha_init = 0.2;
        p.beta = 0.5;
        p.nu = 0.0; 
        p.correl = 0.2;

        SABRSimulator sim(p, 123);
        auto [F, alpha] = sim.simulate_F_Path(500, 1.0);

        double maxErr = 0.0;
        for (double a : alpha) {
            maxErr = std::max(maxErr, std::abs(a - p.alpha_init));
        }

        std::cout << "[test_sabr] nu=0 consistency: max |alpha-alpha0|=" << maxErr << "\n";
        assert(maxErr < 1e-12);
    }

    std::cout << "[test_sabr] PASSED\n";
    return 0;
}

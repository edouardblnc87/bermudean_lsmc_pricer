#include <cassert>
#include <cmath>
#include <iostream>

#include "RandomGenerator.hpp"

int main() {
    std::cout << "[test_random] Starting...\n";
    RandomGenerator rng(42);

    // 1) Normal mean/variance sanity check
    {
        const int N = 200000;
        double mean = 0.0, m2 = 0.0;

        for (int i = 0; i < N; ++i) {
            double z = rng.generateNormal().first;
            mean += z;
            m2 += z * z;
        }
        mean /= N;
        double var = m2 / N - mean * mean;

        std::cout << "[test_random] Normal stats: mean=" << mean << " var=" << var << " (target 0,1)\n";
        assert(std::abs(mean) < 2e-2);
        assert(std::abs(var - 1.0) < 2e-2);
    }

    // 2) Correlated normals check
    {
        const int N = 200000;
        const double rho = 0.7;

        double sx=0.0, sy=0.0, sxx=0.0, syy=0.0, sxy=0.0;

        for (int i = 0; i < N; ++i) {
            auto p = rng.generateCorrelatedNormals((float)rho);
            const double x = p.first;
            const double y = p.second;

            sx += x; sy += y;
            sxx += x*x; syy += y*y;
            sxy += x*y;
        }

        const double mx = sx / N;
        const double my = sy / N;
        const double cov = (sxy / N) - mx * my;
        const double vx  = (sxx / N) - mx * mx;
        const double vy  = (syy / N) - my * my;
        const double corr = cov / std::sqrt(vx * vy);

        std::cout << "[test_random] Correlation: sample=" << corr << " target=" << rho << "\n";
        assert(std::abs(corr - rho) < 2e-2);
    }

    std::cout << "[test_random] PASSED\n";
    return 0;
}

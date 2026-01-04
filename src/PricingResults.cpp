#include "PricingResults.hpp"
#include <cmath>
#include <numeric>
#include <iomanip>

static double mean(const std::vector<double>& x) {
    if (x.empty()) return 0.0;
    double s = std::accumulate(x.begin(), x.end(), 0.0);
    return s / static_cast<double>(x.size());
}

static double sample_variance(const std::vector<double>& x, double m) {
    // unbiased sample variance
    const std::size_t n = x.size();
    if (n < 2) return 0.0;
    double acc = 0.0;
    for (double v : x) {
        double d = v - m;
        acc += d * d;
    }
    return acc / static_cast<double>(n - 1);
}

PricingResults PricingResults::fromPathwiseValues(
    const std::vector<double>& discounted_values_at_time0,
    int n_steps,
    int block_size
) {
    PricingResults res;
    res.n_paths = static_cast<int>(discounted_values_at_time0.size());
    res.n_steps = n_steps;

    if (res.n_paths == 0) return res;

    const double m = mean(discounted_values_at_time0);
    const double var = sample_variance(discounted_values_at_time0, m);
    const double sd = std::sqrt(var);

    res.price = m;
    res.std_dev_payoff = sd;
    res.std_error = (res.n_paths > 0) ? sd / std::sqrt(static_cast<double>(res.n_paths)) : 0.0;

    // Running estimates in blocks
    if (block_size <= 0) block_size = res.n_paths;

    double running_sum = 0.0;
    double running_sum_sq = 0.0;

    for (int i = 0; i < res.n_paths; ++i) {
        const double v = discounted_values_at_time0[i];
        running_sum += v;
        running_sum_sq += v * v;

        const int N = i + 1;

        if (N % block_size == 0 || N == res.n_paths) {
            const double meanN = running_sum / static_cast<double>(N);

            // sample variance from running sums:
            // unbiased estimate 
            double varN = 0.0;
            if (N >= 2) {
                varN = (running_sum_sq - static_cast<double>(N) * meanN * meanN)
                       / static_cast<double>(N - 1);
                if (varN < 0.0) varN = 0.0; // numerical sanity check
            }
            const double sdN = std::sqrt(varN);
            const double seN = (N > 0) ? sdN / std::sqrt(static_cast<double>(N)) : 0.0;

            res.N_grid.push_back(N);
            res.price_running.push_back(meanN);
            res.stderr_running.push_back(seN);
        }
    }

    return res;
}

void PricingResults::printSummary(std::ostream& os) const {
    os << "\n===== PricingResults Summary =====\n";
    os << "Paths      : " << n_paths << "\n";
    os << "Steps      : " << n_steps << "\n";
    os << std::fixed << std::setprecision(6);
    os << "Price      : " << price << "\n";
    os << "Std error  : " << std_error << "\n";
    os << "Std dev    : " << std_dev_payoff << "\n";

    if (!exercise_stats.empty()) {
        os << "\n-- Exercise diagnostics --\n";
        os << "t_index   exercised(%)   mean_F_exercised\n";
        for (const auto& s : exercise_stats) {
            os << std::setw(7) << s.t_index << "   "
               << std::setw(11) << (100.0 * s.exercised_fraction) << "   "
               << std::setw(17) << s.exercised_mean_F << "\n";
        }
    }

    if (!N_grid.empty()) {
        os << "\n-- Convergence (last point) --\n";
        os << "N = " << N_grid.back()
           << "  running_price = " << price_running.back()
           << "  running_se = " << stderr_running.back() << "\n";
    }

    os << "=================================\n";
}

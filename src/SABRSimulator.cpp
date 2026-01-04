#include "SABRSimulator.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>

SABRSimulator::SABRSimulator(const Parameters& params, int seed)
    : rd_generator_(seed), params_(params) {}

static void writePathToCSV(const std::vector<double>& path, const std::string& filename) {
    std::ofstream file(filename);
    for (size_t i = 0; i < path.size(); ++i) {
        file << i << "," << path[i] << "\n";
    }
}

std::pair<std::vector<double>, std::vector<double>> SABRSimulator::simulate_F_Path(const int steps, const double T) {

    const double dt = T / steps;
    const double sqrt_dt = std::sqrt(dt);

    std::vector<double> F_path(steps + 1);
    std::vector<double> alpha_path(steps + 1);

    // Small floor to enforce positivity
    const double eps = 1e-12;

    double F = std::max(params_.F_init, eps);
    double alpha = std::max(params_.alpha_init, eps);

    F_path[0] = F;
    alpha_path[0] = alpha;

    for (int i = 0; i < steps; ++i) {

        auto normals = rd_generator_.generateCorrelatedNormals(
            params_.correl,
            {0.0f, 1.0f},
            {0.0f, 1.0f}
        );

        const double Z1 = normals.first;
        const double Z2 = normals.second;

        // Exact lognormal update for alpha
        if (params_.nu != 0.0) {
            const double drift = -0.5 * params_.nu * params_.nu * dt;
            const double diff  = params_.nu * sqrt_dt * Z2;
            alpha *= std::exp(drift + diff);
        }
        alpha = std::max(alpha, eps);

        // Euler update for F, then floor
        const double F_for_pow = std::max(F, eps);
        F += alpha * std::pow(F_for_pow, params_.beta) * sqrt_dt * Z1;
        F = std::max(F, eps);

        F_path[i + 1] = F;
        alpha_path[i + 1] = alpha;
    }

    return {F_path, alpha_path};
}


std::pair<std::vector<std::vector<double>>, std::vector<std::vector<double>>> SABRSimulator::simulate_F_Paths(
    const int n_paths,
    const int steps,
    const double T,
    const bool store,
    const std::string& filename) {

    std::vector<std::vector<double>> F_paths;
    std::vector<std::vector<double>> alpha_paths;

    F_paths.reserve(n_paths);
    alpha_paths.reserve(n_paths);

    std::ofstream file;
    if (store) {
        file.open(filename);
    }

    for (int i = 0; i < n_paths; ++i) {
        auto [F_path, alpha_path] = simulate_F_Path(steps, T);
        F_paths.push_back(F_path);
        alpha_paths.push_back(alpha_path);

        if (store) {
            for (int j = 0; j <= steps; ++j) {
                file << i << "," << j << "," << F_path[j] << "," << alpha_path[j] << "\n";
            }
        }
    }

    return {F_paths, alpha_paths};
}

#include "LSMPricer.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

LSMPricer::LSMPricer(SABRSimulator& simulator, BermudanOption& option, double rate): 
    simulator_(simulator), 
    option_(option), 
    r_(rate) {}

static std::pair<std::size_t, std::size_t> shape(const Matrix& paths) {
    if (paths.empty()) {
        return {0, 0};
    }
    return {paths.size(), paths.front().size()};
}

std::vector<double> LSMPricer::initialize_maturity_value(const Matrix& F_paths) {
    auto [n_paths, n_steps] = shape(F_paths);

    // We re not gonna use this variable
    (void)n_steps;

    std::vector<double> V(n_paths);
    for (std::size_t i = 0; i < n_paths; ++i) {
        V[i] = option_.payoff(F_paths[i].back());
    }
    return V;
}

// Laguerre recurrence basis function
static std::vector<double> laguerre_basis(double x, int degree) {
    std::vector<double> L(degree + 1, 0.0);
    L[0] = 1.0;
    if (degree >= 1) L[1] = 1.0 - x;
    for (int n = 2; n <= degree; ++n) {
        L[n] = ((2.0 * n - 1.0 - x) * L[n - 1] - (n - 1.0) * L[n - 2]) / n;
    }
    return L;
}

std::vector<double> LSMPricer::basisFunctions(double F, double alpha) const {
    const double K = option_.strike();
    const double x = F / K;

    const double a0 = std::max(1e-12, simulator_.params().alpha_init);
    const double y = alpha / a0;

    const int deg = std::max(1, cfg_.degree);

    if (cfg_.basis == BasisType::POLY_F_NORM) {
        std::vector<double> phi(deg + 1);
        phi[0] = 1.0;
        for (int d = 1; d <= deg; ++d) {
            phi[d] = std::pow(x, d);
        }
        return phi;
    }

    if (cfg_.basis == BasisType::LAGUERRE) {
        return laguerre_basis(x, deg);
    }

    
    // Last choice of basis, 2 dimensional 
    std::vector<double> phi;
    phi.reserve((deg + 1) * (deg + 2) / 2);
    for (int total = 0; total <= deg; ++total) {
        for (int i = 0; i <= total; ++i) {
            const int j = total - i;
            phi.push_back(std::pow(x, i) * std::pow(y, j));
        }
    }
    return phi;
}

static Matrix invertMatrix(const Matrix& A) {
    const std::size_t n = A.size();

    if (n == 0 || A[0].size() != n) {
        throw std::invalid_argument("Matrix must be square");
    }

    Matrix aug(n, std::vector<double>(2 * n, 0.0));

    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            aug[i][j] = A[i][j];
        }
        aug[i][n + i] = 1.0;
    }

    for (std::size_t i = 0; i < n; ++i) {
        double pivot = aug[i][i];
        if (std::fabs(pivot) < 1e-12) {
            throw std::runtime_error("Singular matrix in regression");
        }

        for (std::size_t j = 0; j < 2 * n; ++j) {
            aug[i][j] /= pivot;
        }

        for (std::size_t k = 0; k < n; ++k) {
            if (k == i) continue;
            double factor = aug[k][i];
            for (std::size_t j = 0; j < 2 * n; ++j) {
                aug[k][j] -= factor * aug[i][j];
            }
        }
    }

    Matrix inv(n, std::vector<double>(n));
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            inv[i][j] = aug[i][n + j];
        }
    }

    return inv;
}

std::vector<double> LSMPricer::regressionFit(const Matrix& X, const std::vector<double>& Y) {
    const std::size_t n = X.size();

    if (n == 0) {
        throw std::invalid_argument("Empty regression matrix");
    }
    const std::size_t m = X[0].size();

    Matrix XtX(m, std::vector<double>(m, 0.0));

    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < m; ++j) {
            for (std::size_t k = 0; k < m; ++k) {
                XtX[j][k] += X[i][j] * X[i][k];
            }
        }
    }

    std::vector<double> XtY(m, 0.0);

    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < m; ++j) {
            XtY[j] += X[i][j] * Y[i];
        }
    }

    Matrix XtX_inv = invertMatrix(XtX);

    std::vector<double> beta(m, 0.0);

    for (std::size_t i = 0; i < m; ++i) {
        for (std::size_t j = 0; j < m; ++j) {
            beta[i] += XtX_inv[i][j] * XtY[j];
        }
    }

    return beta;
}

static void printPriceDiagnostics(const Matrix& F_paths, const BermudanOption& option, int n_steps) {
    const int n_paths = static_cast<int>(F_paths.size());
    if (n_paths == 0) return;

    double mean_FT = 0.0;
    double var_FT = 0.0;
    int itm_T = 0;

    for (int p = 0; p < n_paths; ++p) {
        const double FT = F_paths[p].back();
        mean_FT += FT;
        var_FT += FT * FT;

        if (option.payoff(FT) > 0.0) {
            itm_T++;
        }
    }

    mean_FT /= n_paths;
    var_FT = var_FT / n_paths - mean_FT * mean_FT;
    const double std_FT = std::sqrt(std::max(0.0, var_FT));

    const double F0 = F_paths[0][0];

    std::cout << "\n===== PRICE DIAGNOSTICS =====\n";
    std::cout << "Paths               : " << n_paths << "\n";
    std::cout << "Steps               : " << n_steps << "\n";
    std::cout << "E[F_T]              : " << mean_FT << "\n";
    std::cout << "Std[F_T]            : " << std_FT << "\n";
    std::cout << "Approx rel vol      : " << (F0 > 0.0 ? std_FT / F0 : 0.0) << "\n";
    std::cout << "ITM paths at T      : " << itm_T << " (" << 100.0 * itm_T / n_paths << "%)\n";
    std::cout << "=============================\n";
}

static std::string basisName(LSMPricer::BasisType b) {
    switch (b) {
        case LSMPricer::BasisType::POLY_F_NORM: return "POLY_F_NORM";
        case LSMPricer::BasisType::POLY_2D:     return "POLY_2D";
        case LSMPricer::BasisType::LAGUERRE:    return "LAGUERRE";
    }
    return "UNKNOWN";
}

PricingResults LSMPricer::price(int n_steps, int n_paths) {

    const double T = option_.maturity();
    const double dt = T / n_steps;

    auto [F_paths, Alpha_paths] = simulator_.simulate_F_Paths(n_paths, n_steps, T);
    if (verbose_) {
        printPriceDiagnostics(F_paths, option_, n_steps);
    }

    if (verbose_) std::cout << "[LSM] Regression basis=" << basisName(cfg_.basis)
              << " degree=" << cfg_.degree << "\n";

    std::vector<int> exercise_index = option_.exerciseIndices(n_steps);

    std::vector<double> V = initialize_maturity_value(F_paths);

    std::vector<PricingResults::ExerciseStats> exercise_stats;

    for (int k = static_cast<int>(exercise_index.size()) - 2; k >= 0; --k) {
        const int t = exercise_index[k];
        const int t_next = exercise_index[k + 1];
        const int dstep = t_next - t;
        const double discount_factor = std::exp(-r_ * dstep * dt);

        Matrix X;
        std::vector<double> Y;

        X.reserve(n_paths);
        Y.reserve(n_paths);

        for (int path = 0; path < n_paths; path++) {
            const double F = F_paths[path][t];
            const double alpha = Alpha_paths[path][t];
            const double exercise_value = option_.payoff(F);

            if (exercise_value > 0.0) {
                const std::vector<double> phi = basisFunctions(F, alpha);
                X.push_back(phi);
                Y.push_back(discount_factor * V[path]);
            }
        }

        std::vector<double> beta_regress;
        std::size_t basis_dim = 0;
        if (!X.empty()) {
            basis_dim = X[0].size();
        }

        bool did_regress = false;
        if (basis_dim > 0 && X.size() >= basis_dim) {
            try {
                beta_regress = regressionFit(X, Y);
                did_regress = true;
            } catch (const std::exception& e) {
                if (verbose_) std::cout << "[LSM] Regression failed at t_index=" << t
                          << " reason: " << e.what() << "\n";
                beta_regress.clear();
            }
        }

        if (verbose_) std::cout << "[LSM] t_index=" << t
                  << " ITM_samples=" << X.size()
                  << " basis_dim=" << basis_dim
                  << " regressed=" << (did_regress ? "yes" : "no")
                  << "\n";

        int exercised_now = 0;
        double sum_F_exercised = 0.0;

        for (int p = 0; p < n_paths; ++p) {
            const double F = F_paths[p][t];
            const double alpha = Alpha_paths[p][t];
            const double exercise_value = option_.payoff(F);

            if (exercise_value <= 0.0) {
                V[p] = discount_factor * V[p];
                continue;
            }

            // If regression not available keep discounted continuation,
            //avoid the use of ill condtionned regression
            
            if (beta_regress.empty()) {
                V[p] = discount_factor * V[p];
                continue;
            }

            double continuation_hat = 0.0;
            const std::vector<double> phi = basisFunctions(F, alpha);
            for (std::size_t j = 0; j < beta_regress.size(); ++j) {
                continuation_hat += beta_regress[j] * phi[j];
            }

            if (exercise_value >= continuation_hat) {
                V[p] = exercise_value;
                exercised_now++;
                sum_F_exercised += F;
            } else {
                V[p] = discount_factor * V[p];
            }
        }

        PricingResults::ExerciseStats stats;
        stats.t_index = t;
        stats.exercised_fraction = static_cast<double>(exercised_now) / n_paths;
        stats.exercised_mean_F = (exercised_now > 0) ? sum_F_exercised / exercised_now : 0.0;
        exercise_stats.push_back(stats);
    }

    const int t0 = exercise_index.empty() ? 0 : exercise_index.front();

    if (t0 > 0) {
        const double disc0 = std::exp(-r_ * t0 * dt);
        for (int p = 0; p < n_paths; ++p) {
            V[p] = disc0 * V[p];
        }
    }

    PricingResults results = PricingResults::fromPathwiseValues(V, n_steps, 1000);
    results.exercise_stats = exercise_stats;
    if (verbose_) {
        results.printSummary(std::cout);
    }

    return results;
}

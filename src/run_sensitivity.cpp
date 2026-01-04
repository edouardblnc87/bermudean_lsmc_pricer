#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "SABRSimulator.hpp"
#include "BermudanOption.hpp"
#include "LSMPricer.hpp"

static std::string basisName(LSMPricer::BasisType b) {
    switch (b) {
        case LSMPricer::BasisType::POLY_F_NORM: return "POLY_F_NORM";
        case LSMPricer::BasisType::POLY_2D:     return "POLY_2D";
        case LSMPricer::BasisType::LAGUERRE:    return "LAGUERRE";
    }
    return "UNKNOWN";
}

struct RunSpec {
    std::string param;
    double value;
    SABRSimulator::Parameters p;
};

static PricingResults runOnce(
    const SABRSimulator::Parameters& params,
    unsigned int seed,
    const LSMPricer::RegressionConfig& cfg,
    int n_steps,
    int n_paths
) {
    SABRSimulator sim(params, seed);

    BermudanOption option(
        BermudanOption::Option_Type::CALL,
        100.0,
        1.0,
        {0.25, 0.50, 0.75, 1.0}
    );

    LSMPricer pricer(sim, option, 0.05);
    pricer.setVerbose(false);
    pricer.setRegressionConfig(cfg);
    return pricer.price(n_steps, n_paths);
}

int main(int argc, char** argv) {
    //   ./run_sensitivity [outdir] [N] [seed]
    // Defaults: outdir=../results, N=100000, seed=42

    std::filesystem::path outdir = (argc >= 2) ? argv[1] : "../results";
    const int N = (argc >= 3) ? std::stoi(argv[2]) : 100000;
    const unsigned int seed = (argc >= 4) ? (unsigned int)std::stoul(argv[3]) : 42u;

    std::filesystem::create_directories(outdir);

    const std::filesystem::path csvPath = outdir / "sensitivity.csv";
    std::ofstream out(csvPath);
    if (!out) {
        std::cerr << "Cannot open " << csvPath << " for writing.\n";
        return 1;
    }

    // Baseline parameters (same as convergence)
    SABRSimulator::Parameters base;
    base.F_init     = 100.0;
    base.alpha_init = 0.20;
    base.correl     = -0.3;
    base.beta       = 0.5;
    base.nu         = 0.4;

    const int n_steps = 100;

    // Fix regression setup 
    const LSMPricer::RegressionConfig cfg{LSMPricer::BasisType::POLY_F_NORM, 3};

    std::cout << "[run_sensitivity] outdir=" << outdir
              << " N=" << N
              << " steps=" << n_steps
              << " basis=" << basisName(cfg.basis)
              << " deg=" << cfg.degree
              << " seed=" << seed
              << "\n";

    out << "mode,basis,degree,N,seed,param,value,price,std_error,std_dev\n";
    out.flush();

    //  Baseline
    const auto baseRes = runOnce(base, seed, cfg, n_steps, N);
    out << "BASE," << basisName(cfg.basis) << "," << cfg.degree << "," << N << "," << seed
        << ",BASE," << 0.0
        << "," << baseRes.price
        << "," << baseRes.std_error
        << "," << baseRes.std_dev_payoff
        << "\n";
    out.flush();

    std::cout << "[run_sensitivity] Baseline price=" << baseRes.price
              << " stderr=" << baseRes.std_error
              << "\n\n";

    //  Grid sweeps
    std::vector<RunSpec> grid;

    // alpha_init 
    for (double a : {0.10, 0.15, 0.20, 0.25, 0.30}) {
        auto p = base;
        p.alpha_init = a;
        grid.push_back({"alpha_init", a, p});
    }

    // beta 
    for (double b : {0.20, 0.35, 0.50, 0.65, 0.80}) {
        auto p = base;
        p.beta = b;
        grid.push_back({"beta", b, p});
    }

    // nu 
    for (double nu : {0.10, 0.20, 0.40, 0.60, 0.80}) {
        auto p = base;
        p.nu = nu;
        grid.push_back({"nu", nu, p});
    }

    // rho 
    for (double rho : {-0.70, -0.30, 0.0, 0.30, 0.70}) {
        auto p = base;
        p.correl = rho;
        grid.push_back({"rho", rho, p});
    }

    std::cout << "[run_sensitivity] GRID runs: " << grid.size() << "\n";
    for (const auto& spec : grid) {
        const auto res = runOnce(spec.p, seed, cfg, n_steps, N);

        out << "GRID," << basisName(cfg.basis) << "," << cfg.degree << "," << N << "," << seed
            << "," << spec.param << "," << spec.value
            << "," << res.price
            << "," << res.std_error
            << "," << res.std_dev_payoff
            << "\n";
        out.flush();

        std::cout << "  " << spec.param << "=" << spec.value
                  << " price=" << res.price
                  << " stderr=" << res.std_error
                  << "\n";
    }

    // --- Local finite-difference sensitivities at baseline ---
    struct FD { std::string param; double h; };
    const std::vector<FD> fds = {
        {"alpha_init", 0.01},
        {"beta",       0.02},
        {"nu",         0.02},
        {"rho",        0.05}
    };

    std::cout << "\n[run_sensitivity] FD sensitivities (central diff)\n";
    for (const auto& fd : fds) {
        auto p_plus = base;
        auto p_minus = base;

        if (fd.param == "alpha_init") {
            p_plus.alpha_init  += fd.h;
            p_minus.alpha_init -= fd.h;
        } else if (fd.param == "beta") {
            p_plus.beta  += fd.h;
            p_minus.beta -= fd.h;
        } else if (fd.param == "nu") {
            p_plus.nu  += fd.h;
            p_minus.nu -= fd.h;
        } else if (fd.param == "rho") {
            p_plus.correl  += fd.h;
            p_minus.correl -= fd.h;
        }

        // Keep rho within [-0.999, 0.999] to avoid pathological correlation
        p_plus.correl  = std::max(-0.999, std::min(0.999, p_plus.correl));
        p_minus.correl = std::max(-0.999, std::min(0.999, p_minus.correl));

        const auto res_plus  = runOnce(p_plus, seed, cfg, n_steps, N);
        const auto res_minus = runOnce(p_minus, seed, cfg, n_steps, N);

        const double deriv = (res_plus.price - res_minus.price) / (2.0 * fd.h);

        out << "FD," << basisName(cfg.basis) << "," << cfg.degree << "," << N << "," << seed
            << "," << fd.param << "," << fd.h
            << "," << deriv
            << "," << 0.0
            << "," << 0.0
            << "\n";
        out.flush();

        std::cout << "  dPrice/d" << fd.param << " ~ " << deriv << " (h=" << fd.h << ")\n";
    }

    std::cout << "\n[run_sensitivity] Done. CSV saved to: " << csvPath << "\n";
    return 0;
}

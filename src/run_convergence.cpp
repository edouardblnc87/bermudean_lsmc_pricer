#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include "SABRSimulator.hpp"
#include "BermudanOption.hpp"
#include "LSMPricer.hpp"

static std::string basisName(LSMPricer::BasisType b) {

    //Choose the basis Function 
    switch (b) {
        case LSMPricer::BasisType::POLY_F_NORM: return "POLY_F_NORM";
        case LSMPricer::BasisType::POLY_2D:     return "POLY_2D";
        case LSMPricer::BasisType::LAGUERRE:    return "LAGUERRE";
    }
    return "UNKNOWN";
}

int main(int argc, char** argv) {


    
    std::filesystem::path outdir = (argc >= 2) ? argv[1] : "../results";
    std::filesystem::create_directories(outdir);

    const std::filesystem::path csvPath = outdir / "convergence.csv";
    std::ofstream out(csvPath);
    if (!out) {
        std::cerr << "Cannot open " << csvPath << " for writing.\n";
        return 1;
    }

    out << "basis,degree,N,price,std_error,std_dev,se_sqrtN\n";
    out.flush();

    SABRSimulator::Parameters params;
    params.F_init     = 100.0;
    params.alpha_init = 0.20;
    params.correl     = -0.3;
    params.beta       = 0.5;
    params.nu         = 0.4;

    SABRSimulator simulator(params, 42);

    BermudanOption option(
        BermudanOption::Option_Type::CALL,
        100.0,
        1.0,
        {0.25, 0.50, 0.75, 1.0}
    );

    LSMPricer pricer(simulator, option, 0.05);
    pricer.setVerbose(true);


    const int n_steps = 100;

    const int Ns[] = {10000, 20000, 30000, 40000, 50000, 60000, 70000, 80000, 90000, 100000};

    const LSMPricer::RegressionConfig cfgs[] = {
        {LSMPricer::BasisType::POLY_F_NORM, 2},
        {LSMPricer::BasisType::POLY_F_NORM, 3},
        {LSMPricer::BasisType::POLY_2D,     2},
        {LSMPricer::BasisType::LAGUERRE,    3}
    };

    std::cout << "[run_convergence] Writing CSV to: " << csvPath << "\n";

    for (const auto& cfg : cfgs) {
        pricer.setRegressionConfig(cfg);
        std::cout << "\n[run_convergence] Basis=" << basisName(cfg.basis)
                  << " degree=" << cfg.degree << "\n";

        for (int N : Ns) {
            auto res = pricer.price(n_steps, N);
            const double se_sqrtN = res.std_error * std::sqrt((double)N);

            out << basisName(cfg.basis) << ","
                << cfg.degree << ","
                << N << ","
                << res.price << ","
                << res.std_error << ","
                << res.std_dev_payoff << ","
                << se_sqrtN
                << "\n";
            out.flush();

            std::cout << "  N=" << N
                      << " price=" << res.price
                      << " stderr=" << res.std_error
                      << " stderr*sqrt(N)=" << se_sqrtN
                      << "\n";
        }
    }

    std::cout << "\n[run_convergence] Done. CSV saved to: " << csvPath << "\n";
    return 0;
}

#pragma once

#include <fstream>
#include "RandomGenerator.hpp"

class SABRSimulator{

    public:

        struct Parameters{
            double F_init;
            double alpha_init;
            double correl;
            double beta;
            double nu;


        };

        SABRSimulator(const Parameters& params, int seed = 42);

        std::pair<std::vector<double>, std::vector<double>> simulate_F_Path(const int steps, const double T);
        std::pair<std::vector<std::vector<double>>, std::vector<std::vector<double>>> simulate_F_Paths(const int n_paths, const int steps, const double T, const bool store = true, const std::string& filename = "SABR_paths.csv");

        const Parameters& params() const { return params_; }


    private:

        RandomGenerator rd_generator_;
        Parameters params_;

    

};
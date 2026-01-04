#pragma once

#include <vector>
#include <string>
#include <ostream>

class PricingResults {
public:
    double price = 0.0;             
    double std_error = 0.0;         
    double std_dev_payoff = 0.0;    
    int n_paths = 0;
    int n_steps = 0;

    
    std::vector<int> N_grid;
    std::vector<double> price_running;
    std::vector<double> stderr_running;
    
    struct ExerciseStats {
        int t_index = 0;
        double exercised_fraction = 0.0;
        double exercised_mean_F = 0.0;   
    };
    std::vector<ExerciseStats> exercise_stats;

    void printSummary(std::ostream& os) const;

    static PricingResults fromPathwiseValues(
        const std::vector<double>& discounted_values_at_time0,
        int n_steps,
        int block_size = 1000
    );
};

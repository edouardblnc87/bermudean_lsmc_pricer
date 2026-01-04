#pragma once

#include <vector>
#include <string>

#include "SABRSimulator.hpp"
#include "BermudanOption.hpp"
#include "PricingResults.hpp"

using Matrix = std::vector<std::vector<double>>;

class LSMPricer {
public:
    enum class BasisType {
        POLY_F_NORM, 
        POLY_2D,     
        LAGUERRE     
    };

    struct RegressionConfig {
        BasisType basis = BasisType::POLY_F_NORM;
        int degree = 3; 
    };

    LSMPricer(SABRSimulator& simulator, BermudanOption& option, double rate);

    //Getter and setter of the config and the verbose
    void setRegressionConfig(const RegressionConfig& cfg) { cfg_ = cfg; }
    const RegressionConfig& getRegressionConfig() const { return cfg_; }

    void setVerbose(bool v) { verbose_ = v; }
    bool verbose() const { return verbose_; }

    PricingResults price(int n_steps, int n_paths);

    std::vector<double> regressionFit(const Matrix& X, const std::vector<double>& Y);

    std::vector<double> basisFunctions(double F, double alpha) const;

    std::vector<double> initialize_maturity_value(const Matrix& F_paths);

private:
    SABRSimulator& simulator_;
    BermudanOption& option_;
    double r_;

    // attribute to render print or not
    bool verbose_ = true;
    RegressionConfig cfg_;
};


#pragma once
#include <utility>
#include <random>

class RandomGenerator{

    private:
        std::mt19937 engine;
        std::uniform_real_distribution<float> standard_uniform_distrib;
        int seed;


    public:
        RandomGenerator(int seed);
        float generateUniforme(float a = 0.0f, float b = 1.0f);
        std::pair<float, float> generateNormal(std::pair<float, float> param_1 = {0.0f, 1.0f},std::pair<float, float> param_2 = {0.0f, 1.0f} );
        std::pair<float, float> generateCorrelatedNormals(float rho , std::pair<float, float> param_1 = {0.0f, 1.0f},std::pair<float, float> param_2 = {0.0f, 1.0f});

};
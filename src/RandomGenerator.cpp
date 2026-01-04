#include "RandomGenerator.hpp"
#include <cmath>
#include <numbers>
#include <math.h>

RandomGenerator::RandomGenerator(int seed)
{
    this->engine = std::mt19937(seed);
    this->standard_uniform_distrib = std::uniform_real_distribution<float>(0.0f, 1.0f);
}

float RandomGenerator::generateUniforme(float a, float b)
{
    if ((a != 0.0f) & (b != 1.0f))
    {
        std::uniform_real_distribution<float> new_distrib(a, b);
        return new_distrib(this->engine);
    }
    else
    {
        return this->standard_uniform_distrib(this->engine);
    }
}

std::pair<float, float> RandomGenerator::generateNormal(std::pair<float, float> param_1, std::pair<float, float> param_2)
{

    float uniform_1 = this->generateUniforme();
    float uniform_2 = this->generateUniforme();

    float r = std::sqrt(-2 * std::log(uniform_1));
    float normal_1 = r * std::cos(2 * M_PI * uniform_2);
    float normal_2 = r * std::sin(2 * M_PI * uniform_2);

    normal_1 = param_1.first + param_1.second * normal_1;
    normal_2 = param_2.first + param_2.second * normal_2;
    return {normal_1, normal_2};
}


std::pair<float, float> RandomGenerator::generateCorrelatedNormals(float rho, std::pair<float, float> param_1, std::pair<float, float> param_2 ){
    std::pair<float, float> normals= this->generateNormal(param_1, param_2);
    return {normals.first, rho * normals.first + std::sqrt(1 - rho * rho) * normals.second
 };
}

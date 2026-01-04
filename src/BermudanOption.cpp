#include "BermudanOption.hpp"
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <utility>

BermudanOption::BermudanOption(Option_Type type,
                               double strike,
                               double maturity,
                               std::vector<double> exerciseTimes)
    : type_(type), K_(strike), T_(maturity), exercise_times_(std::move(exerciseTimes))
{
    if (T_ <= 0.0) throw std::invalid_argument("Maturity must be > 0");
    if (K_ <= 0.0) throw std::invalid_argument("Strike must be > 0");
    if (exercise_times_.empty()) throw std::invalid_argument("Need at least one exercise time");

    for (double t : exercise_times_) {
        if (!(t > 0.0 && t <= T_)) {
            throw std::invalid_argument("Exercise times must be in (0, T]");
        }
    }
    if (!std::is_sorted(exercise_times_.begin(), exercise_times_.end())) {
        throw std::invalid_argument("Exercise times must be sorted increasing");
    }
}

double BermudanOption::payoff(double F) const
{
    if (type_ == Option_Type::CALL) {
        return std::max(F - K_, 0.0);
    }
    return std::max(K_ - F, 0.0);
}

std::vector<int> BermudanOption::exerciseIndices(int steps) const
{
    if (steps <= 0) throw std::invalid_argument("steps must be > 0");

    const double dt = T_ / steps;
    std::vector<int> idx;
    idx.reserve(exercise_times_.size());

    for (double t : exercise_times_) {

        int i = static_cast<int>(std::llround(t / dt));
        i = std::max(0, std::min(steps, i));
        idx.push_back(i);
    }

    std::sort(idx.begin(), idx.end());
    idx.erase(std::unique(idx.begin(), idx.end()), idx.end());
    return idx;
}

bool BermudanOption::isExerciseStep(int i, int steps) const
{
    auto idx = exerciseIndices(steps);
    return std::binary_search(idx.begin(), idx.end(), i);
}

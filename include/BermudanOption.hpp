#pragma once
#include <vector>

class BermudanOption {
    public:
        enum class Option_Type { CALL, PUT };

        BermudanOption(Option_Type type, double strike, double maturity, std::vector<double> exerciseTimes);

        double strike()   const { return K_; }
        double maturity() const { return T_; }
        Option_Type type() const { return type_; }

        double payoff(double spot) const;

        const std::vector<double>& exerciseTimes() const { return exercise_times_; }

        std::vector<int> exerciseIndices(int steps) const;

        bool isExerciseStep(int i, int steps) const;

    private:
        Option_Type type_;
        double K_;
        double T_;
        std::vector<double> exercise_times_; 
};
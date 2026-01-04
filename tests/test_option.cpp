#include <cassert>
#include <iostream>

#include "BermudanOption.hpp"

int main() {
    std::cout << "[test_option] Starting...\n";

    // Payoff sanity
    {
        BermudanOption call(BermudanOption::Option_Type::CALL, 100.0, 1.0, {0.5, 1.0});
        assert(call.payoff(120.0) == 20.0);
        assert(call.payoff(80.0) == 0.0);

        BermudanOption put(BermudanOption::Option_Type::PUT, 100.0, 1.0, {0.5, 1.0});
        assert(put.payoff(80.0) == 20.0);
        assert(put.payoff(120.0) == 0.0);

        std::cout << "[test_option] Payoff checks OK\n";
    }

    // Exercise index mapping test
    {
        BermudanOption opt(
            BermudanOption::Option_Type::CALL,
            100.0,
            1.0,
            {0.25, 0.5, 1.0}
        );

        // steps=4 -> dt=0.25 so times map to indices {1,2,3,4}
        auto idx = opt.exerciseIndices(4);
        std::cout << "[test_option] exerciseIndices(steps=4): ";
        for (auto v : idx) std::cout << v << " ";
        std::cout << "\n";

        assert(idx.size() == 3);
        assert(idx[0] == 1);
        assert(idx[1] == 2);
        assert(idx[2] == 4);
    }

    std::cout << "[test_option] PASSED\n";
    return 0;
}

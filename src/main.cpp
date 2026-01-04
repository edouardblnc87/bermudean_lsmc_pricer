#include <iostream>
#include "SABRSimulator.hpp"
#include "BermudanOption.hpp"
#include "LSMPricer.hpp"

int main()
{
    try {
        SABRSimulator::Parameters params;
        params.F_init     = 100.0;
        params.alpha_init = 0.20;
        params.correl     = -0.3;
        params.beta       = 0.5;
        params.nu         = 0.4;

        SABRSimulator simulator(params, 42);


        std::vector<double> exercise_times = {0.25, 0.50, 0.75, 1.0};

        BermudanOption option(
            BermudanOption::Option_Type::CALL,
            100.0,   
            1.0,     
            exercise_times
        );


        double r = 0.05;
        LSMPricer pricer(simulator, option, r);
        

        
        int n_steps = 100;     
        int n_paths = 100000;   

    
        pricer.price(n_steps, n_paths);

        
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }

    return 0;
}

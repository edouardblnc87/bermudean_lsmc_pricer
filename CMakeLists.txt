cmake_minimum_required(VERSION 3.17)
project(SABR_Bermudan_LSM CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


add_library(sabr_lsm
  src/RandomGenerator.cpp
  src/SABRSimulator.cpp
  src/BermudanOption.cpp
  src/LSMPricer.cpp
  src/PricingResults.cpp
)

target_include_directories(sabr_lsm PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(main src/main.cpp)
target_link_libraries(main PRIVATE sabr_lsm)

add_executable(run_convergence src/run_convergence.cpp)
target_link_libraries(run_convergence PRIVATE sabr_lsm)

add_executable(run_sensitivity src/run_sensitivity.cpp)
target_link_libraries(run_sensitivity PRIVATE sabr_lsm)

enable_testing()

add_executable(test_random tests/test_random.cpp)
target_link_libraries(test_random PRIVATE sabr_lsm)
add_test(NAME test_random COMMAND test_random)

add_executable(test_sabr tests/test_sabr.cpp)
target_link_libraries(test_sabr PRIVATE sabr_lsm)
add_test(NAME test_sabr COMMAND test_sabr)

add_executable(test_option tests/test_option.cpp)
target_link_libraries(test_option PRIVATE sabr_lsm)
add_test(NAME test_option COMMAND test_option)

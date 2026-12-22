cmake_minimum_required(VERSION 3.16)

project(cpp_market_making_simulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(market_sim market_sim_v6.cpp)
add_executable(sensitivity_analysis sensitivity_analysis.cpp)
add_executable(benchmark benchmark.cpp)

foreach(target market_sim sensitivity_analysis benchmark)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()

include(CTest)
if(BUILD_TESTING)
    add_test(NAME simulator_smoke_test COMMAND market_sim)
endif()

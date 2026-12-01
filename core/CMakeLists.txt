cmake_minimum_required(VERSION 3.16)
project(colo_core CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "-O2")
add_compile_options(-Wall -Wextra -Wpedantic)

add_library(colo
  src/Dataset.cpp src/DatasetFiles.cpp src/GridIndex.cpp src/CliqueEnumerator.cpp
  src/ExactMiner.cpp src/ThresholdSampler.cpp src/SampleEstimator.cpp
  src/ErrorBound.cpp src/NewPlaceEvaluator.cpp src/ChangeAttributor.cpp src/PatternState.cpp src/GainBound.cpp src/DemoSession.cpp)
target_include_directories(colo PUBLIC include)

add_executable(colo_tests tests/test_main.cpp)
target_link_libraries(colo_tests colo)

add_executable(run_new_place apps/run_new_place.cpp)
target_link_libraries(run_new_place colo)
add_executable(find_example apps/find_example.cpp)
target_link_libraries(find_example colo)
add_executable(run_scale apps/run_scale.cpp)
target_link_libraries(run_scale colo)
add_executable(dump_region apps/dump_region.cpp)
target_link_libraries(dump_region colo)
add_executable(run_change apps/run_change.cpp)
target_link_libraries(run_change colo)

cmake_minimum_required(VERSION 3.16)
project(Xbox360RecorderCore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(recorder_core src/recorder_core.cpp)
target_include_directories(recorder_core PUBLIC src)

add_executable(core_test tests/core_test.cpp)
target_link_libraries(core_test PRIVATE recorder_core)

enable_testing()
add_test(NAME recorder_core_test COMMAND core_test)

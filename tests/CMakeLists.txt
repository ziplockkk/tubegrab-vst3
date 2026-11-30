cmake_minimum_required(VERSION 3.22)
project(TubeGrabWorkerTest VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)

add_subdirectory(${JUCE_DIR} JUCE EXCLUDE_FROM_ALL)

juce_add_console_app(worker_test PRODUCT_NAME "worker_test" NEEDS_CURL TRUE)
target_sources(worker_test PRIVATE
    WorkerTest.cpp
    ../Source/Worker.cpp
    ../Source/Tools.cpp
    ../Source/ProcessRunner.cpp)
target_include_directories(worker_test PRIVATE ../Source)
target_compile_definitions(worker_test PRIVATE JUCE_WEB_BROWSER=0)
if(MSVC)
    target_compile_options(worker_test PRIVATE /utf-8)
endif()
target_link_libraries(worker_test PRIVATE juce::juce_core juce::juce_events)

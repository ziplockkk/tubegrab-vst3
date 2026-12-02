cmake_minimum_required(VERSION 3.22)

# Статический рантайм MSVC: плагину не нужен VC++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# macOS: минимальная версия системы (до project()). Universal-сборка задаётся
# снаружи: -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")

project(TubeGrab VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: либо локальная копия (-DJUCE_DIR=...), либо скачивается автоматически
set(JUCE_DIR "" CACHE PATH "Путь к локальной копии JUCE (необязательно)")
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.6
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(TUBEGRAB_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND TUBEGRAB_FORMATS AU)   # FL Studio на Mac понимает и VST3, и AU
endif()

juce_add_plugin(TubeGrab
    COMPANY_NAME              "DavidLab"
    PLUGIN_MANUFACTURER_CODE  Dvlb
    PLUGIN_CODE               Tbgr
    PRODUCT_NAME              "TubeGrab"
    BUNDLE_ID                 com.davidlab.tubegrab
    # Значок приложения (.exe/.app) и бандлов на macOS: крупный — для больших размеров,
    # упрощённый — для 16–64 px. Исходники: Resources/icon.svg, Resources/icon_small.svg
    ICON_BIG                  "${CMAKE_CURRENT_SOURCE_DIR}/Resources/icon_1024.png"
    ICON_SMALL                "${CMAKE_CURRENT_SOURCE_DIR}/Resources/icon_small_64.png"
    FORMATS                   ${TUBEGRAB_FORMATS}
    IS_SYNTH                  TRUE
    NEEDS_MIDI_INPUT          TRUE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES           Instrument Sampler
    NEEDS_CURL                TRUE
    COPY_PLUGIN_AFTER_BUILD   FALSE)

target_sources(TubeGrab PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Worker.cpp
    Source/Tools.cpp
    Source/ProcessRunner.cpp)

target_compile_definitions(TubeGrab PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_USE_FLAC=1)

if(MSVC)
    # Исходники в UTF-8 (русские строки интерфейса)
    target_compile_options(TubeGrab PRIVATE /utf-8)
endif()

# Логотип для окна плагина
juce_add_binary_data(TubeGrabAssets SOURCES Resources/icon_small_64.png)

target_link_libraries(TubeGrab
    PRIVATE
        TubeGrabAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

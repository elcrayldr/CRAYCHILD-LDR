cmake_minimum_required(VERSION 3.22)
project(CrayLdrFairchild670 VERSION 0.0.1 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(CRAY_BUILD_PLUGIN "Build the JUCE VST3 plugin" ON)
option(CRAY_BUILD_DSP_TESTS "Build standalone DSP tests and calibration tool" ON)

if (CRAY_BUILD_PLUGIN)
    # Prefer a local JUCE checkout when present; otherwise fetch pinned JUCE 8.0.6.
    include(FetchContent)
    if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
        add_subdirectory(JUCE)
    else()
        FetchContent_Declare(JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG 8.0.6
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(JUCE)
    endif()

    juce_add_plugin(CrayLdrFairchild670
        COMPANY_NAME "CRAY LDR"
        BUNDLE_ID "com.crayldr.fairchild670"
        PLUGIN_MANUFACTURER_CODE Cray
        PLUGIN_CODE Fc67
        FORMATS VST3
        PRODUCT_NAME "CRAY LDR FAIRCHILD 670"
        IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE)

    target_sources(CrayLdrFairchild670 PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)

    target_compile_definitions(CrayLdrFairchild670 PUBLIC
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)

    target_link_libraries(CrayLdrFairchild670 PRIVATE
        juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

    if (CRAY_BUILD_DSP_TESTS)
        add_executable(test_oversampling Tests/test_oversampling.cpp)
        target_compile_features(test_oversampling PRIVATE cxx_std_17)
        target_link_libraries(test_oversampling PRIVATE juce::juce_dsp juce::juce_audio_basics)
    endif()
endif()

if (CRAY_BUILD_DSP_TESTS)
    # Standalone DSP tests do not require JUCE or a plugin build.
    enable_testing()
    add_executable(test_dsp Tests/test_dsp.cpp)
    target_compile_features(test_dsp PRIVATE cxx_std_17)
    add_test(NAME dsp COMMAND test_dsp)

    add_executable(test_stage Tests/test_stage.cpp)
    target_compile_features(test_stage PRIVATE cxx_std_17)
    add_test(NAME stage COMMAND test_stage)

    add_executable(test_limiter Tests/test_limiter.cpp)
    target_compile_features(test_limiter PRIVATE cxx_std_17)
    add_test(NAME limiter COMMAND test_limiter)

    add_executable(test_transformer Tests/test_transformer.cpp)
    target_compile_features(test_transformer PRIVATE cxx_std_17)
    add_test(NAME transformer COMMAND test_transformer)
    if (CRAY_BUILD_PLUGIN)
        add_test(NAME oversampling COMMAND test_oversampling)
    endif()

    add_executable(calibrate tools/calibrate.cpp)
    target_compile_features(calibrate PRIVATE cxx_std_17)
endif()

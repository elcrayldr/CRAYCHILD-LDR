cmake_minimum_required(VERSION 3.22)
project(CrayLdrFairchild670 VERSION 0.0.1 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Prefer a local JUCE checkout when present; otherwise fetch the pinned JUCE 8.0.6 source.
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

juce_add_binary_data(CrayLdrPanelArtwork SOURCES Assets/GUI/PanelArtwork.zip Assets/GUI/fondo_craychild.png)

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
    juce::juce_audio_utils juce::juce_dsp CrayLdrPanelArtwork
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# Standalone DSP unit tests (no JUCE needed)
enable_testing()
add_executable(test_dsp Tests/test_dsp.cpp)
target_compile_features(test_dsp PRIVATE cxx_std_17)
add_test(NAME dsp COMMAND test_dsp)
add_executable(test_stage Tests/test_stage.cpp)
target_compile_features(test_stage PRIVATE cxx_std_17)
add_test(NAME stage COMMAND test_stage)
add_executable(test_dafx_signal Tests/test_dafx_signal.cpp)
target_compile_features(test_dafx_signal PRIVATE cxx_std_17)
add_test(NAME dafx_signal COMMAND test_dafx_signal)
add_executable(test_limiter Tests/test_limiter.cpp)
target_compile_features(test_limiter PRIVATE cxx_std_17)
add_test(NAME limiter COMMAND test_limiter)
add_executable(test_shared_transformer Tests/test_shared_transformer.cpp)
target_compile_features(test_shared_transformer PRIVATE cxx_std_17)
add_test(NAME shared_transformer COMMAND test_shared_transformer)
add_executable(test_hs52_coupled_winding Tests/test_hs52_coupled_winding.cpp)
target_compile_features(test_hs52_coupled_winding PRIVATE cxx_std_17)
add_test(NAME hs52_coupled_winding COMMAND test_hs52_coupled_winding)
add_executable(test_hs52_multiport_connection Tests/test_hs52_multiport_connection.cpp)
target_compile_features(test_hs52_multiport_connection PRIVATE cxx_std_17)
add_test(NAME hs52_multiport_connection COMMAND test_hs52_multiport_connection)
add_executable(test_hs52_nonlinear_multiport Tests/test_hs52_nonlinear_multiport.cpp)
target_compile_features(test_hs52_nonlinear_multiport PRIVATE cxx_std_17)
add_test(NAME hs52_nonlinear_multiport COMMAND test_hs52_nonlinear_multiport)
add_executable(test_tube_wdf_port Tests/test_tube_wdf_port.cpp)
target_compile_features(test_tube_wdf_port PRIVATE cxx_std_17)
add_test(NAME tube_wdf_port COMMAND test_tube_wdf_port)
add_executable(test_fairchild6386_bias Tests/test_fairchild6386_bias.cpp)
target_compile_features(test_fairchild6386_bias PRIVATE cxx_std_17)
add_test(NAME fairchild6386_bias COMMAND test_fairchild6386_bias)
add_executable(calibrate tools/calibrate.cpp)
target_compile_features(calibrate PRIVATE cxx_std_17)

# Measured WDF alias-error / CPU sweep for selecting the nonlinear-stage oversampling factor.
add_executable(benchmark_oversampling tools/benchmark_oversampling.cpp)
target_compile_features(benchmark_oversampling PRIVATE cxx_std_17)
target_link_libraries(benchmark_oversampling PRIVATE juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# Inspect original PSD-exported PNG layers and their transparent-canvas bounds.
add_executable(inspect_gui_artwork tools/inspect_gui_artwork.cpp)
target_link_libraries(inspect_gui_artwork PRIVATE juce::juce_graphics CrayLdrPanelArtwork)

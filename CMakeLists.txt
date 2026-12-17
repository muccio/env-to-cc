cmake_minimum_required(VERSION 3.22)

project(Env2CC VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENV2CC_BUILD_TESTS "Build standalone DSP unit tests" ON)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

set(ENV2CC_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND ENV2CC_FORMATS AU)
endif()

juce_add_plugin(Env2CC
    VERSION ${PROJECT_VERSION}
    COMPANY_NAME "MuccioAudio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Mucc
    PLUGIN_CODE EvCc
    FORMATS ${ENV2CC_FORMATS}
    PRODUCT_NAME "Env2CC"
)

target_sources(Env2CC
    PRIVATE
        src/dsp/EnvelopeExtractor.h
        src/PluginProcessor.h
        src/PluginProcessor.cpp
        src/PluginEditor.h
        src/PluginEditor.cpp
)

target_compile_definitions(Env2CC
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Env2CC
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(ENV2CC_BUILD_TESTS)
    enable_testing()
    add_executable(env2cc_tests tests/test_envelope_extractor.cpp)
    target_include_directories(env2cc_tests PRIVATE src)
    add_test(NAME EnvelopeExtractorTests COMMAND env2cc_tests)
endif()

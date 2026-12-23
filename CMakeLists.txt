cmake_minimum_required(VERSION 3.22)

# These must be set BEFORE project(): once project() has run its compiler
# checks, the target architecture is fixed and a later assignment is ignored
# (which is how 1.1 and 1.2 ended up shipping an arm64-only macOS build).
# APPLE is not defined yet here, so key off the host system instead; on any
# other host these variables are simply unused.
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin" AND NOT DEFINED CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build a universal binary")
endif()

project(MIKROSATELLIT VERSION 1.3.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE)
    message(STATUS "macOS architectures: ${CMAKE_OSX_ARCHITECTURES}")
endif()

option(MKS_BUILD_TESTS "Build the offline render / snapshot test tool" OFF)

# --- JUCE: local copy (./JUCE), -DJUCE_PATH=..., or download -------------------
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
elseif(DEFINED JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(MKS_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND MKS_FORMATS AU)
endif()

juce_add_plugin(Mikrosatellit
    COMPANY_NAME "trockenmoos"
    COMPANY_WEBSITE "https://www.trockenmoos.com"
    PLUGIN_MANUFACTURER_CODE Trkm
    PLUGIN_CODE Mksl
    FORMATS ${MKS_FORMATS}
    PRODUCT_NAME "MIKROSATELLIT"
    VERSION ${PROJECT_VERSION}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)

set(MKS_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_sources(Mikrosatellit PRIVATE ${MKS_SOURCES})

set(MKS_DEFS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_compile_definitions(Mikrosatellit PUBLIC ${MKS_DEFS})
target_compile_definitions(Mikrosatellit PUBLIC MKS_VERSION="${PROJECT_VERSION}")

target_link_libraries(Mikrosatellit
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# --- optional: headless render + GUI snapshot tool --------------------------------
if(MKS_BUILD_TESTS)
    juce_add_console_app(MksRenderTest PRODUCT_NAME "MksRenderTest")
    target_sources(MksRenderTest PRIVATE tests/RenderTest.cpp ${MKS_SOURCES})
    target_compile_definitions(MksRenderTest PRIVATE ${MKS_DEFS})
    target_compile_definitions(MksRenderTest PRIVATE MKS_VERSION="${PROJECT_VERSION}")
    target_link_libraries(MksRenderTest PRIVATE juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags)
endif()

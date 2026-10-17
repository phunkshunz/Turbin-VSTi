cmake_minimum_required(VERSION 3.22)

project(VALV VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: bygg in C++-runtime i pluginet
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# JUCE hämtas automatiskt vid bygget
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

# Testprogrammet (tools/) bygger bara ljudmotorn utan fönster: VALV_TOOLS=ON
option(VALV_TOOLS "Bygg bara testprogrammet för ljudmotorn" OFF)

if(VALV_TOOLS)
    juce_add_console_app(ValvTest PRODUCT_NAME "ValvTest")
    target_sources(ValvTest PRIVATE tools/ValvTest.cpp)
    target_include_directories(ValvTest PRIVATE src)
    target_compile_definitions(ValvTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(ValvTest
        PRIVATE juce::juce_audio_formats juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    return()
endif()

juce_add_plugin(Valv
    COMPANY_NAME "Phunkshunz AUDIO"
    PRODUCT_NAME "VALV"
    BUNDLE_ID "com.phunkshunz.valv"
    PLUGIN_MANUFACTURER_CODE Phnk
    PLUGIN_CODE Valv
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    FORMATS VST3 AU Standalone)

target_sources(Valv
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp)

target_compile_definitions(Valv
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Valv
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Bild av panelen (bara för utveckling på Linux): VALV_SNAPSHOT=ON
option(VALV_SNAPSHOT "Bygg ett program som sparar en bild av panelen" OFF)
if(VALV_SNAPSHOT)
    juce_add_console_app(ValvShot PRODUCT_NAME "ValvShot")
    target_sources(ValvShot PRIVATE tools/Snapshot.cpp)
    target_link_libraries(ValvShot PRIVATE Valv juce::juce_audio_utils)
endif()

# MSVC: läs källkoden som UTF-8
if(MSVC)
    if(TARGET Valv)
        target_compile_options(Valv PRIVATE /utf-8 /bigobj)
    endif()
endif()

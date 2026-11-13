cmake_minimum_required(VERSION 3.22)

project(TURBIN VERSION 2.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE hämtas automatiskt vid bygget (eller från JUCE_DIR om den finns lokalt)
if(DEFINED JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory(${JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# Linux: bygg även LV2
set(PHZ_EXTRA_FORMATS "")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(PHZ_EXTRA_FORMATS LV2)
endif()
# DEMO: cmake -DTURBIN_DEMO=ON ger TURBIN-DEMO, ett eget plugin som kan ligga bredvid fullversionen
option(TURBIN_DEMO "Bygg demoversionen" OFF)
if(TURBIN_DEMO)
    set(TURBIN_PRODUCT "TURBIN-DEMO")
    set(TURBIN_BUNDLE "com.phunkshunz.turbindemo")
    set(TURBIN_CODE Tdmo)
    set(TURBIN_LV2 "https://phunkshunz.github.io/lv2/TurbinDemo")
else()
    set(TURBIN_PRODUCT "TURBIN")
    set(TURBIN_BUNDLE "com.phunkshunz.turbin")
    set(TURBIN_CODE Trbn)
    set(TURBIN_LV2 "https://phunkshunz.github.io/lv2/Turbin")
endif()

juce_add_plugin(Turbin
    COMPANY_NAME "Phunkshunz AUDIO"
    PRODUCT_NAME "${TURBIN_PRODUCT}"
    BUNDLE_ID "${TURBIN_BUNDLE}"
    PLUGIN_MANUFACTURER_CODE Phnk
    PLUGIN_CODE ${TURBIN_CODE}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    LV2URI "${TURBIN_LV2}"
    FORMATS VST3 AU Standalone ${PHZ_EXTRA_FORMATS})

target_sources(Turbin
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp)

if(TURBIN_DEMO)
    target_compile_definitions(Turbin PUBLIC TURBIN_DEMO=1)
endif()

target_compile_definitions(Turbin
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Turbin
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Linux används bara för utveckling och tester: inget ljudkort, inga X-tillägg
if(UNIX AND NOT APPLE AND TARGET Turbin)
    target_compile_definitions(Turbin PUBLIC JUCE_ALSA=0 JUCE_JACK=0
        JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0 JUCE_USE_XSHM=0)
endif()

# MSVC: läs källkoden som UTF-8, så att å, ä och ö blir rätt
if(MSVC)
    if(TARGET Turbin)
        target_compile_options(Turbin PRIVATE /utf-8 /bigobj)
    endif()
endif()

# Testverktyg: cmake -B build -DTURBIN_TESTS=ON
option(TURBIN_TESTS "Bygg testverktygen" OFF)
if(TURBIN_TESTS)
    foreach(tool TurbinTest TurbinSnapshot)
        juce_add_console_app(${tool} PRODUCT_NAME "${tool}")
        target_include_directories(${tool} PRIVATE src tests)
        target_sources(${tool} PRIVATE src/PluginProcessor.cpp src/PluginEditor.cpp)
        target_compile_definitions(${tool} PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_MODAL_LOOPS_PERMITTED=1
            TURBIN_TEST_UNLOCKED=1 JucePlugin_Name="TURBIN" JUCE_ALSA=0 JUCE_JACK=0
            JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0 JUCE_USE_XSHM=0)
        target_link_libraries(${tool} PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)
        if(MSVC)
            target_compile_options(${tool} PRIVATE /utf-8 /bigobj)
        endif()
    endforeach()
    target_sources(TurbinTest PRIVATE tests/turbin_test.cpp)
    target_sources(TurbinSnapshot PRIVATE tests/gui_snapshot.cpp)
endif()

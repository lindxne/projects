cmake_minimum_required(VERSION 3.22)

project(LindoneSnapkey VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Static MSVC runtime so VST3 and Standalone run on Windows without VC++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

set(SNAPKEY_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SNAPKEY_FORMATS AU)
endif()

juce_add_plugin(LindoneSnapkey
    COMPANY_NAME "Lindone"
    COMPANY_WEBSITE "https://github.com/lindxne"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE LIND
    PLUGIN_CODE Lnsk
    FORMATS ${SNAPKEY_FORMATS}
    PRODUCT_NAME "Lindone Snapkey"
    VST3_CATEGORIES Fx Analyzer Tools
)

juce_add_binary_data(LindoneSnapkeyAssets
    NAMESPACE snapkey_assets
    SOURCES
        resources/Manrope-Medium.ttf
        resources/Manrope-ExtraBold.ttf
)

target_sources(LindoneSnapkey
    PRIVATE
        src/dsp/KeyDetector.h
        src/dsp/KeyDetector.cpp
        src/dsp/BpmDetector.h
        src/dsp/BpmDetector.cpp
        src/dsp/AudioTrimmer.h
        src/dsp/AudioTrimmer.cpp
        src/ui/GlassLookAndFeel.h
        src/ui/WaveformView.h
        src/ui/WaveformView.cpp
        src/PluginProcessor.h
        src/PluginProcessor.cpp
        src/PluginEditor.h
        src/PluginEditor.cpp
)

target_compile_definitions(LindoneSnapkey
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_USE_MP3AUDIOFORMAT=1
        JUCE_USE_FLAC=1
        JUCE_USE_OGGVORBIS=1
        JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(LindoneSnapkey
    PRIVATE
        LindoneSnapkeyAssets
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_plugin_client
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Unit test executable
enable_testing()

juce_add_console_app(lindone_snapkey_tests
    PRODUCT_NAME "lindone_snapkey_tests"
)

target_sources(lindone_snapkey_tests
    PRIVATE
        src/dsp/KeyDetector.h
        src/dsp/KeyDetector.cpp
        src/dsp/BpmDetector.h
        src/dsp/BpmDetector.cpp
        src/dsp/AudioTrimmer.h
        src/dsp/AudioTrimmer.cpp
        tests/TestMain.cpp
)

target_include_directories(lindone_snapkey_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(lindone_snapkey_tests
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_USE_MP3AUDIOFORMAT=1
        JUCE_USE_FLAC=1
        JUCE_USE_OGGVORBIS=1
)

target_link_libraries(lindone_snapkey_tests
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

add_test(NAME LindoneSnapkeyTests COMMAND lindone_snapkey_tests)

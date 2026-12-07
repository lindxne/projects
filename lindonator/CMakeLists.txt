cmake_minimum_required(VERSION 3.22)
project(Lindonator VERSION 0.4.0)

set(CMAKE_CXX_STANDARD 17)
# static MSVC runtime: the plugin loads on machines without the VC++ redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")

option(LINDONATOR_TOOLS "Build screenshot + offline test tools" ON)

if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(formats VST3 Standalone)
if(APPLE)
    list(APPEND formats AU)
endif()

juce_add_plugin(Lindonator
    COMPANY_NAME "lindxne"
    PRODUCT_NAME "Lindonator"
    PLUGIN_MANUFACTURER_CODE Lndx
    PLUGIN_CODE Lndn
    FORMATS ${formats}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    VST3_CATEGORIES Fx
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(LindonatorAssets SOURCES
    Resources/Manrope-Medium.ttf
    Resources/Manrope-ExtraBold.ttf
    Resources/Shrikhand-Regular.ttf
    Resources/LilitaOne-Regular.ttf
    Resources/DMSerifDisplay-Regular.ttf
    Resources/GreatVibes-Regular.ttf
    Resources/Poppins-ExtraBold.ttf
    Resources/Limelight-Regular.ttf
    Resources/ArchivoBlack-Regular.ttf
    Resources/Cinzel.ttf
    Resources/Orbitron.ttf
    Resources/Raleway-Light.ttf)

set(core_sources Source/States.cpp Source/Presets.cpp Source/Engine.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_sources(Lindonator PRIVATE ${core_sources})

set(common_defs
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_compile_definitions(Lindonator PUBLIC ${common_defs})
target_link_libraries(Lindonator PRIVATE
    LindonatorAssets
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

if(LINDONATOR_TOOLS)
    foreach(tool LindonatorShots LindonatorTest)
        juce_add_console_app(${tool} PRODUCT_NAME ${tool})
        target_sources(${tool} PRIVATE Tools/${tool}.cpp ${core_sources})
        target_compile_definitions(${tool} PRIVATE ${common_defs} JucePlugin_Name="Lindonator" JucePlugin_Build_Standalone=0
            JUCE_STANDALONE_APPLICATION=1)
        target_include_directories(${tool} PRIVATE Source)
        target_link_libraries(${tool} PRIVATE LindonatorAssets juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
    endforeach()
endif()

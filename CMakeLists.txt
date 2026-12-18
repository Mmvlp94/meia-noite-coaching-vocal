cmake_minimum_required(VERSION 3.22)
project(CoachingVocal VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(DEFINED JUCE_LOCAL_DIR)
    add_subdirectory(${JUCE_LOCAL_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.9
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# Kit visual Meia Noite (fontes embutidas)
juce_add_binary_data(MNKitData
    NAMESPACE MNKitBinary
    HEADER_NAME MNKitBinary.h
    SOURCES
        MNKit/Fonts/BebasNeue-Regular.ttf
        MNKit/Fonts/Inter-Regular.ttf
        MNKit/Fonts/Inter-SemiBold.ttf)

juce_add_plugin(CoachingVocal
    COMPANY_NAME "Meia Noite Producoes"
    COMPANY_WEBSITE "https://www.meianoiteproducoes.com"
    PLUGIN_MANUFACTURER_CODE Mnpd
    PLUGIN_CODE Mncv
    FORMATS VST3
    PRODUCT_NAME "Meia Noite Coaching Vocal"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Tools)

juce_generate_juce_header(CoachingVocal)

target_sources(CoachingVocal PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(CoachingVocal PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

if(MSVC)
    target_compile_options(CoachingVocal PRIVATE /utf-8)
endif()

target_link_libraries(CoachingVocal
    PRIVATE
        MNKitData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

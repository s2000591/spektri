cmake_minimum_required(VERSION 3.22)
project(Spektri VERSION 0.5.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Staattinen MSVC-ajonaikainen kirjasto: Visual C++ -uudelleenjakelua ei tarvita
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(SP_BUILD_TESTS "Build offline render test" OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.17-security
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# yhteinen kirjasto (git submodule)
set(KIRJASTO ${CMAKE_CURRENT_SOURCE_DIR}/lib/kirjasto/include)
if(NOT EXISTS ${KIRJASTO}/KhFilters.h)
    message(FATAL_ERROR "Kirjasto puuttuu: aja  git submodule update --init")
endif()

juce_add_plugin(Spektri
    COMPANY_NAME "Attic Workshop"
    PRODUCT_NAME "Spektri"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE S2k5
    PLUGIN_CODE Spk1
    VST3_CATEGORIES Instrument Synth
    FORMATS VST3 Standalone)

target_sources(Spektri PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(Spektri PRIVATE ${KIRJASTO})
target_compile_definitions(Spektri PUBLIC
    SP_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Spektri
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(SP_BUILD_TESTS)
    juce_add_console_app(RenderTest PRODUCT_NAME "RenderTest")
    target_sources(RenderTest PRIVATE tests/RenderTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(RenderTest PRIVATE Source ${KIRJASTO})
    target_compile_definitions(RenderTest PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 SP_NO_PLUGIN_ENTRY=1 SP_VERSION="${PROJECT_VERSION}")
    target_link_libraries(RenderTest PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()

cmake_minimum_required(VERSION 3.22)
project(TUNERR VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# OFF = instrument (FL Studio generator, plays the built-in synth)
# ON  = effect (processes audio from a mixer insert / Patcher)
option(TUNERR_EFFECT "Build as audio effect instead of instrument" OFF)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

if(TUNERR_EFFECT)
    set(TUNERR_NAME "TUNERR FX")
    set(TUNERR_IS_SYNTH FALSE)
    set(TUNERR_CATEGORY "Fx")
    set(TUNERR_CODE "TnrF")
else()
    set(TUNERR_NAME "TUNERR")
    set(TUNERR_IS_SYNTH TRUE)
    set(TUNERR_CATEGORY "Instrument Synth")
    set(TUNERR_CODE "Tnr1")
endif()

juce_add_plugin(TUNERR
    COMPANY_NAME "Tunerr"
    PLUGIN_MANUFACTURER_CODE Tnrr
    PLUGIN_CODE ${TUNERR_CODE}
    FORMATS VST3
    PRODUCT_NAME "${TUNERR_NAME}"
    IS_SYNTH ${TUNERR_IS_SYNTH}
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES ${TUNERR_CATEGORY}
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(TUNERR PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

if(TUNERR_EFFECT)
    set(TUNERR_EFFECT_DEF 1)
else()
    set(TUNERR_EFFECT_DEF 0)
endif()

target_compile_definitions(TUNERR PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    TUNERR_EFFECT=${TUNERR_EFFECT_DEF})

target_link_libraries(TUNERR
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

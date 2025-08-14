
cmake_minimum_required(VERSION 3.22)
project(ArcadeStyleSampler VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# --- Options
option(BUILD_AU "Build Audio Unit" ON)
option(BUILD_VST3 "Build VST3" ON)
option(WITH_ONNX "Enable ONNX Runtime integration" OFF)

include(FetchContent)

# Try to find JUCE; otherwise fetch it
set(JUCE_WANT_COPYRIGHT_NOTICE OFF CACHE BOOL "" FORCE)
find_package(JUCE CONFIG)
if (NOT JUCE_FOUND)
    message(STATUS "JUCE not found, fetching JUCE with FetchContent...")
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 7.0.12
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# --- Sources
file(GLOB SRC CONFIGURE_DEPENDS
    "Source/*.cpp"
    "Source/*.h"
)

juce_add_plugin(ArcadeStyleSampler
    PRODUCT_NAME "ArcadeStyleSampler"
    COMPANY_NAME "Manu"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Manu
    PLUGIN_CODE ASSP
    FORMATS $<$<BOOL:${BUILD_VST3}>:VST3> $<$<BOOL:${BUILD_AU}>:AU>
    VST3_CATEGORIES "Instrument|Sampler"
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    SOURCES ${SRC}
)

target_compile_definitions(ArcadeStyleSampler
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1
        JUCE_DISPLAY_SPLASH_SCREEN=0
        $<$<BOOL:${WITH_ONNX}>:WITH_ONNX=1>
)

target_link_libraries(ArcadeStyleSampler
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
)

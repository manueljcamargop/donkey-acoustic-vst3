cmake_minimum_required(VERSION 3.22)

if(APPLE AND NOT DEFINED CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS Universal Binary architectures")
endif()
if(APPLE AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment target")
endif()

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "Static MSVC runtime")
endif()

project(DonKeyAcoustic VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options($<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

option(DONKEY_BUILD_TESTS "Build automated C++ DSP & sampler unit tests" ON)
set(DONKEY_JUCE_DIR "" CACHE PATH "Optional path to a pre-downloaded JUCE checkout")

if(DONKEY_JUCE_DIR AND EXISTS "${DONKEY_JUCE_DIR}/CMakeLists.txt")
    add_subdirectory("${DONKEY_JUCE_DIR}" JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

file(GLOB_RECURSE DONKEY_SAMPLE_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/samples/*.ogg"
)

if(NOT DONKEY_SAMPLE_FILES)
    message(FATAL_ERROR "No OGG sample files found in assets/samples/.")
endif()

set(DONKEY_BRANDING_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/branding/don-key-icon-256.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/branding/guitar-studio-bg.jpg"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/branding/knob-cap.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/branding/CREDITS.txt"
)

juce_add_binary_data(DonKeyAcousticAssets
    NAMESPACE DonKeyAssets
    SOURCES ${DONKEY_SAMPLE_FILES} ${DONKEY_BRANDING_FILES}
)
set_target_properties(DonKeyAcousticAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

if(APPLE)
    set(DONKEY_PLUGIN_FORMATS VST3 AU Standalone)
else()
    set(DONKEY_PLUGIN_FORMATS VST3 Standalone)
endif()

juce_add_plugin(DonKeyAcoustic
    COMPANY_NAME "Don Key Plugins"
    COMPANY_WEBSITE "https://github.com/manueljcamargop/donkey-acoustic-vst3"
    BUNDLE_ID "com.donkeyplugins.donkeyacoustic"
    PLUGIN_MANUFACTURER_CODE DnKy
    PLUGIN_CODE DkAc
    FORMATS ${DONKEY_PLUGIN_FORMATS}
    PRODUCT_NAME "Don Key Acoustic"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Instrument|Synth"
    AU_MAIN_TYPE "kAudioUnitType_MusicDevice"
)

target_sources(DonKeyAcoustic PRIVATE
    Source/Parameters.h
    Source/dsp/GuitarSampleBank.h
    Source/dsp/GuitarSampleBank.cpp
    Source/dsp/BodyResonanceFilter.h
    Source/dsp/AcousticChorus.h
    Source/dsp/AcousticEngine.h
    Source/dsp/AcousticEngine.cpp
    Source/midi/GuitarPatternLibrary.h
    Source/midi/GuitarPatternLibrary.cpp
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/ui/PhotorealLookAndFeel.h
    Source/ui/PhotorealLookAndFeel.cpp
    Source/ui/GuitarStringsOverlay.h
    Source/ui/GuitarStringsOverlay.cpp
    Source/ui/AmberOledDisplay.h
    Source/ui/AuditionStrip.h
    Source/ui/CreditsOverlay.h
    Source/PluginEditor.h
    Source/PluginEditor.cpp
)

target_include_directories(DonKeyAcoustic PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)

target_compile_definitions(DonKeyAcoustic PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_OGGVORBIS=1
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(DonKeyAcoustic
    PRIVATE
        DonKeyAcousticAssets
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        $<$<PLATFORM_ID:Darwin>:juce::juce_recommended_lto_flags>
        juce::juce_recommended_warning_flags
)

if(DONKEY_BUILD_TESTS)
    juce_add_console_app(DonKeyAcousticTests
        PRODUCT_NAME "Don Key Acoustic Tests"
    )

    target_sources(DonKeyAcousticTests PRIVATE
        Source/Parameters.h
        Source/dsp/GuitarSampleBank.h
        Source/dsp/GuitarSampleBank.cpp
        Source/dsp/BodyResonanceFilter.h
        Source/dsp/AcousticChorus.h
        Source/dsp/AcousticEngine.h
        Source/dsp/AcousticEngine.cpp
        Source/midi/GuitarPatternLibrary.h
        Source/midi/GuitarPatternLibrary.cpp
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/ui/PhotorealLookAndFeel.h
        Source/ui/PhotorealLookAndFeel.cpp
        Source/ui/GuitarStringsOverlay.h
        Source/ui/GuitarStringsOverlay.cpp
        Source/ui/AmberOledDisplay.h
        Source/ui/AuditionStrip.h
        Source/ui/CreditsOverlay.h
        Source/PluginEditor.h
        Source/PluginEditor.cpp
        Tests/EngineTests.cpp
    )

    target_include_directories(DonKeyAcousticTests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    )

    target_compile_definitions(DonKeyAcousticTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_USE_OGGVORBIS=1
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
    )

    target_link_libraries(DonKeyAcousticTests
        PRIVATE
            DonKeyAcousticAssets
            juce::juce_audio_utils
            juce::juce_audio_processors
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags
    )

    enable_testing()
    add_test(NAME DonKeyAcousticUnitTests COMMAND DonKeyAcousticTests)
endif()

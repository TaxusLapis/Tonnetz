cmake_minimum_required(VERSION 3.22)
project(Tonnetz VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# C++-Laufzeit fest einbinden: Plugin und Programm starten ohne installiertes Visual C++ Redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# JUCE wird beim ersten Konfigurieren einmalig von GitHub geladen (nur diese Version, ohne Historie).
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.15
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

set(TONNETZ_SOURCES
    Source/FretboardComponent.cpp
    Source/KeyboardComponent.cpp
    Source/PluginEditor.cpp
    Source/PluginProcessor.cpp
    Source/ScaleDesigner.cpp
    Source/ScaleLibrary.cpp
    Source/Theory.cpp
    Source/TonnetzComponent.cpp)

# Ableton lädt keine VST3-MIDI-Effekte: darum "Instrument" mit MIDI-Ein- und -Ausgang und stillem Audio.
juce_add_plugin(Tonnetz
    COMPANY_NAME "Eigenbau"
    PRODUCT_NAME "Tonnetz"
    PLUGIN_MANUFACTURER_CODE Eign
    PLUGIN_CODE Tnz1
    FORMATS VST3 Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Tools
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Tonnetz PRIVATE ${TONNETZ_SOURCES})

set(TONNETZ_DEFINITIONS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_compile_definitions(Tonnetz PUBLIC ${TONNETZ_DEFINITIONS})
if(MSVC)
    target_compile_options(Tonnetz PRIVATE /utf-8)   # Umlaute und ♭/♯ im Quelltext als UTF-8 lesen
endif()

target_link_libraries(Tonnetz
    PRIVATE juce::juce_audio_utils
    PUBLIC  juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)

# Testprogramm: dieselben Quelltexte, aber als Konsolenprogramm, das sich selbst prüft.
juce_add_console_app(TonnetzTests PRODUCT_NAME "TonnetzTests")
target_sources(TonnetzTests PRIVATE Tests/TonnetzTests.cpp ${TONNETZ_SOURCES})
# Nur im Test: Nachrichten selbst abarbeiten, damit Dialoge geöffnet und wieder geschlossen werden können
target_compile_definitions(TonnetzTests PRIVATE ${TONNETZ_DEFINITIONS} JUCE_MODAL_LOOPS_PERMITTED=1)
if(MSVC)
    target_compile_options(TonnetzTests PRIVATE /utf-8)
endif()
target_link_libraries(TonnetzTests
    PRIVATE juce::juce_audio_utils
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)

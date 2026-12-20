cmake_minimum_required(VERSION 3.22)

# macOS: ein Universal Binary für Apple-Silicon- und Intel-Macs, lauffähig ab macOS 10.13.
# Beides muss vor project() feststehen; auf der Kommandozeile lässt es sich überschreiben.
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Zielarchitekturen für macOS")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Älteste unterstützte macOS-Version")
endif()

project(Tonnetz VERSION 1.6.0 LANGUAGES C CXX)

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
    Source/Sequencer.cpp
    Source/SequencerPanel.cpp
    Source/Strings.cpp
    Source/Theory.cpp
    Source/TonnetzComponent.cpp)

set(TONNETZ_DEFINITIONS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)

# Die eingebauten Sprachen (Deutsch, Englisch) als JSON-Dateien, fest ins Plugin übersetzt.
# Eigene Sprachen legen Nutzer als weitere JSON-Datei in Dokumente/Tonnetz/Sprachen ab.
juce_add_binary_data(TonnetzLanguages
    NAMESPACE   TonnetzLanguages
    HEADER_NAME TonnetzLanguages.h
    SOURCES     Resources/Sprachen/de.json
                Resources/Sprachen/en.json)

# Gemeinsame Einstellungen für jedes Plugin-Ziel: Quelltexte, Schalter, Bibliotheken.
function(tonnetz_configure_plugin target)
    target_sources(${target} PRIVATE ${TONNETZ_SOURCES})
    target_compile_definitions(${target} PUBLIC ${TONNETZ_DEFINITIONS})
    if(MSVC)
        target_compile_options(${target} PRIVATE /utf-8)   # Umlaute und ♭/♯ im Quelltext als UTF-8 lesen
    endif()
    target_link_libraries(${target}
        PRIVATE juce::juce_audio_utils
                TonnetzLanguages
        PUBLIC  juce::juce_recommended_config_flags
                juce::juce_recommended_lto_flags
                juce::juce_recommended_warning_flags)
endfunction()

# Ableton lädt keine VST3-MIDI-Effekte: darum "Instrument" mit MIDI-Ein- und -Ausgang und stillem Audio.
# Auf dem Mac zusätzlich als Audio Unit (AU), dasselbe Instrument für AU-Programme.
set(TONNETZ_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND TONNETZ_FORMATS AU)
endif()

juce_add_plugin(Tonnetz
    COMPANY_NAME "Eigenbau"
    PRODUCT_NAME "Tonnetz"
    BUNDLE_ID com.eigenbau.tonnetz
    PLUGIN_MANUFACTURER_CODE Eign
    PLUGIN_CODE Tnz1
    FORMATS ${TONNETZ_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Tools
    COPY_PLUGIN_AFTER_BUILD FALSE)
tonnetz_configure_plugin(Tonnetz)

# Nur Mac: Logic Pro leitet den MIDI-Ausgang von Instrumenten nicht weiter, hat dafür aber einen
# MIDI-FX-Slot vor dem Instrument. Dieselbe Oberfläche als AU-MIDI-Effekt ('aumi') ohne Audio-Kanäle.
if(APPLE)
    juce_add_plugin(TonnetzMidiFX
        COMPANY_NAME "Eigenbau"
        PRODUCT_NAME "Tonnetz MIDI FX"
        BUNDLE_ID com.eigenbau.tonnetz.midifx
        PLUGIN_MANUFACTURER_CODE Eign
        PLUGIN_CODE Tnz2
        FORMATS AU
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT TRUE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE)
    tonnetz_configure_plugin(TonnetzMidiFX)
    target_compile_definitions(TonnetzMidiFX PRIVATE TONNETZ_MIDI_FX=1)
endif()

# Testprogramm: dieselben Quelltexte, aber als Konsolenprogramm, das sich selbst prüft.
# Auf dem Mac zusätzlich als MIDI-Effekt übersetzt, so wie das Ziel "Tonnetz MIDI FX".
function(tonnetz_add_tests target midi_fx)
    juce_add_console_app(${target} PRODUCT_NAME "${target}")
    target_sources(${target} PRIVATE Tests/TonnetzTests.cpp ${TONNETZ_SOURCES})
    # Nur im Test: Nachrichten selbst abarbeiten, damit Dialoge geöffnet und wieder geschlossen werden können
    target_compile_definitions(${target} PRIVATE ${TONNETZ_DEFINITIONS} JUCE_MODAL_LOOPS_PERMITTED=1
                                                 TONNETZ_MIDI_FX=${midi_fx}
                                                 TONNETZ_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    if(MSVC)
        target_compile_options(${target} PRIVATE /utf-8)
    endif()
    target_link_libraries(${target}
        PRIVATE juce::juce_audio_utils
                TonnetzLanguages
                juce::juce_recommended_config_flags
                juce::juce_recommended_warning_flags)
endfunction()

tonnetz_add_tests(TonnetzTests 0)
if(APPLE)
    tonnetz_add_tests(TonnetzTestsMidiFX 1)
endif()

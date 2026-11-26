cmake_minimum_required(VERSION 3.22)

project(StemSplitter VERSION 1.0.0 LANGUAGES C CXX OBJC OBJCXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Target native Intel x86_64 architecture for Logic Pro 12.3.1 on macOS 15.8
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "x86_64")
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment version")

# Reuse JUCE 8 already installed locally in vocal-leveler
set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../vocal-leveler/plugin/ThirdParty/JUCE" CACHE PATH "Path to JUCE 8")
if(NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE 8 não encontrado em: ${JUCE_DIR}")
endif()

add_subdirectory("${JUCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/JUCE")

juce_add_plugin(StemSplitter
    COMPANY_NAME "Daniel Zivko Audio"
    COMPANY_WEBSITE "https://danielzivko.audio"
    COMPANY_EMAIL "contact@danielzivko.audio"
    BUNDLE_ID "com.danielzivko.stemsplitter"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Dzkv
    PLUGIN_CODE Stsp
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Stem Splitter"
)

target_sources(StemSplitter
    PRIVATE
        Source/StemCatalog.h
        Source/LogicProjectScanner.h
        Source/LogicProjectScanner.mm
        Source/StemPlayer.h
        Source/StemPlayer.cpp
        Source/SeparationRunner.h
        Source/SeparationRunner.cpp
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
)

set(STEM_SPLITTER_PYTHON_BIN "/Users/danielzivko/.gemini/antigravity/scratch/music_pipeline/venv_sep/bin/python" CACHE STRING "Python binary with audio-separator")
set(STEM_SPLITTER_MODELS_DIR "/Users/danielzivko/.gemini/antigravity/scratch/music_pipeline/models/audio-separator" CACHE STRING "Directory containing separation checkpoints")
set(STEM_SPLITTER_WORKER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../worker" CACHE STRING "Fallback directory containing stem_worker.py")

target_compile_definitions(StemSplitter
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        STEM_SPLITTER_PYTHON_BIN="${STEM_SPLITTER_PYTHON_BIN}"
        STEM_SPLITTER_MODELS_DIR="${STEM_SPLITTER_MODELS_DIR}"
        STEM_SPLITTER_WORKER_DIR="${STEM_SPLITTER_WORKER_DIR}"
)

target_link_libraries(StemSplitter
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_plugin_client
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
)

if(APPLE)
    target_link_libraries(StemSplitter
        PRIVATE
            "-framework ApplicationServices"
            "-framework Cocoa"
            "-framework Foundation"
            "-framework CoreFoundation"
    )
endif()

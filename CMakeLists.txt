cmake_minimum_required(VERSION 3.22)

project(AutoMixStageSuite VERSION 3.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# ==============================================================================
# PLUGIN 1: AutoMix Stage Track (Individual Track Processor)
# ==============================================================================
juce_add_plugin(AutoMixStageTrack
    COMPANY_NAME "CyberMix Audio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Cmix
    PLUGIN_CODE Amst
    FORMATS VST3 Standalone
    PRODUCT_NAME "AutoMix Stage Track"
)

juce_generate_juce_header(AutoMixStageTrack)

target_sources(AutoMixStageTrack
    PRIVATE
        Source/TrackProcessor.cpp
        Source/TrackProcessor.h
        Source/TrackEditor.cpp
        Source/TrackEditor.h
        Source/StageLookAndFeel.cpp
        Source/StageLookAndFeel.h
        Source/StageEngine.cpp
        Source/StageEngine.h
        Source/StageSharedMem.h
        Source/PresetManager.cpp
        Source/PresetManager.h
)

target_compile_definitions(AutoMixStageTrack
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(AutoMixStageTrack
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# ==============================================================================
# PLUGIN 2: AutoMix Stage Master (Dedicated Master/Bus Stage Controller)
# ==============================================================================
juce_add_plugin(AutoMixStageMaster
    COMPANY_NAME "CyberMix Audio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Cmix
    PLUGIN_CODE Amsm
    FORMATS VST3 Standalone
    PRODUCT_NAME "AutoMix Stage Master"
)

juce_generate_juce_header(AutoMixStageMaster)

target_sources(AutoMixStageMaster
    PRIVATE
        Source/MasterProcessor.cpp
        Source/MasterProcessor.h
        Source/MasterEditor.cpp
        Source/MasterEditor.h
        Source/StageLookAndFeel.cpp
        Source/StageLookAndFeel.h
        Source/StageSharedMem.h
        Source/PresetManager.cpp
        Source/PresetManager.h
)

target_compile_definitions(AutoMixStageMaster
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(AutoMixStageMaster
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

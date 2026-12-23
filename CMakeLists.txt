# ==============================================================================
#  Zenoclone by Andrea Bardi
#  Multieffetto VST3 (emulazione del JAM Pedals Zenotron) — solo Windows.
#  JUCE 9.0.7 (versione fissa, vendored in third_party/JUCE).
# ==============================================================================

cmake_minimum_required(VERSION 3.22)

project(Zenoclone VERSION 1.0.0 LANGUAGES C CXX)

# Il progetto è costruito esclusivamente per Windows (formato VST3).
if(NOT WIN32)
    message(FATAL_ERROR "Zenoclone viene costruito solo per Windows.")
endif()

# Lo standard richiesto dalla specifica è C++20.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE 9.0.7 vendored nella source tree.
add_subdirectory(third_party/JUCE)
get_directory_property(ZENOCLONE_JUCE_VERSION DIRECTORY third_party/JUCE DEFINITION JUCE_VERSION)
if(NOT ZENOCLONE_JUCE_VERSION VERSION_EQUAL "9.0.7")
    message(FATAL_ERROR "Questo progetto richiede JUCE 9.0.7.")
endif()

juce_add_plugin(Zenoclone
    VERSION ${PROJECT_VERSION}
    COMPANY_NAME "Andrea Bardi"
    BUNDLE_ID "com.ABSoft.Zenoclone"
    PRODUCT_NAME "Zenoclone"
    DESCRIPTION "Emulazione del multieffetto JAM Pedals Zenotron"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    PLUGIN_MANUFACTURER_CODE ABSo
    PLUGIN_CODE Zeno
    VST3_CATEGORIES Fx
    FORMATS VST3)

# Evita il file incrementale .ilk dentro il bundle VST3 in Debug.
if(MSVC)
    target_link_options(Zenoclone_VST3 PRIVATE "$<$<CONFIG:Debug>:/INCREMENTAL:NO>")
endif()

target_sources(Zenoclone
    PRIVATE
        source/PluginProcessor.cpp
        source/PluginEditor.cpp
        source/parameters/ParameterLayout.cpp)

target_compile_definitions(Zenoclone
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        # Nessun formato VST2 in questo progetto: disabilita il "replace VST2"
        # (come nel template ufficiale JUCE) per evitare l'errore di
        # incompatibilita' degli ID di automazione VST2/VST3.
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Zenoclone
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

enable_testing()
juce_add_console_app(ZenocloneTests PRODUCT_NAME "ZenocloneTests")
target_sources(ZenocloneTests PRIVATE tests/DSPTests.cpp source/PluginProcessor.cpp
    source/PluginEditor.cpp source/parameters/ParameterLayout.cpp)
target_include_directories(ZenocloneTests PRIVATE source)
target_compile_definitions(ZenocloneTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JucePlugin_Name="Zenoclone"
    JucePlugin_Manufacturer="$<TARGET_PROPERTY:Zenoclone,JUCE_COMPANY_NAME>")
target_link_libraries(ZenocloneTests PRIVATE juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags)
add_test(NAME ZenocloneTests COMMAND ZenocloneTests)

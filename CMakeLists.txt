cmake_minimum_required(VERSION 3.22)
project(DRENAZHA VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
# Universal Binary (Apple Silicon arm64 + Intel x86_64) unless the caller overrides it
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()

# ---- JUCE: a local checkout if JUCE_DIR is given, otherwise CMake downloads JUCE 8.0.4 ----
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# AAX: only if you have the AAX SDK (Avid developer account) – cmake -DDRENAZHA_AAX_SDK=/path/to/aax-sdk
set(DRENAZHA_FORMATS VST3 AU Standalone)
if(DEFINED DRENAZHA_AAX_SDK)
    juce_set_aax_sdk_path(${DRENAZHA_AAX_SDK})
    list(APPEND DRENAZHA_FORMATS AAX)
endif()

juce_add_plugin(DRENAZHA
    COMPANY_NAME                "fiftyONE3"
    COMPANY_WEBSITE             "https://github.com/Kowloyd"
    VERSION                     1.0.0
    PRODUCT_NAME                "DRENAZHA"
    BUNDLE_ID                   "com.fiftyone3.drenazha"
    PLUGIN_MANUFACTURER_CODE    FiO3
    PLUGIN_CODE                 Drnz
    FORMATS                     ${DRENAZHA_FORMATS}
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     TRUE
    VST3_CATEGORIES             Instrument Synth
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
    AAX_CATEGORY                AAX_ePlugInCategory_SWGenerators)

juce_add_binary_data(DRENAZHA_Assets SOURCES
    Resources/Montserrat-ExtraBold.ttf
    Resources/Montserrat-SemiBold.ttf
    Resources/Montserrat-Regular.ttf)
set_target_properties(DRENAZHA_Assets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_sources(DRENAZHA PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.cpp)
target_include_directories(DRENAZHA PRIVATE Source)

target_compile_definitions(DRENAZHA PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

# Containers / CI images without the ALSA and X11-extension headers (headless builds)
option(DRENAZHA_MINIMAL_LINUX_DEPS "Build without ALSA/JACK/Xrandr/Xinerama/Xcursor" OFF)
if(DRENAZHA_MINIMAL_LINUX_DEPS)
    target_compile_definitions(DRENAZHA PUBLIC JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
endif()

target_link_libraries(DRENAZHA
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_formats
        DRENAZHA_Assets
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---- DSP / MIDI tests and the offline demo renderer (plain C++, no JUCE) ----
option(DRENAZHA_BUILD_TESTS "Build the engine tests and tools" ON)
if(DRENAZHA_BUILD_TESTS)
    enable_testing()
    foreach(t engine_test param_test preset_test render_demos calibrate_presets)
        add_executable(drenazha_${t} tools/${t}.cpp Source/Presets.cpp)
        target_include_directories(drenazha_${t} PRIVATE Source)
        if(NOT MSVC)
            target_compile_options(drenazha_${t} PRIVATE -O2)
        endif()
    endforeach()
    add_test(NAME engine COMMAND drenazha_engine_test)
    add_test(NAME parameters COMMAND drenazha_param_test)
    add_test(NAME presets COMMAND drenazha_preset_test)
endif()

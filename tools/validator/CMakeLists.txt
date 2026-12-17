# DRENAZHA host-side validator: loads the built VST3, runs functional checks, renders GUI snapshots.
cmake_minimum_required(VERSION 3.22)
project(DRENAZHA_VALIDATOR VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
add_subdirectory(${JUCE_DIR} JUCE)
juce_add_console_app(drenazha_validator PRODUCT_NAME "drenazha_validator")
target_sources(drenazha_validator PRIVATE Main.cpp)
target_compile_definitions(drenazha_validator PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(drenazha_validator PRIVATE juce::juce_audio_processors juce::juce_audio_utils juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags)

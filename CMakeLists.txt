cmake_minimum_required(VERSION 3.22)
project(ChillingDragon VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
if(JUCE_DIR_LOCAL)
  add_subdirectory(${JUCE_DIR_LOCAL} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
juce_add_plugin(ChillingDragon
  PRODUCT_NAME "Chilling Dragon" COMPANY_NAME "Chilling Dragon Audio"
  PLUGIN_MANUFACTURER_CODE Chdr PLUGIN_CODE Cdr1 FORMATS VST3 Standalone
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE VST3_CATEGORIES Instrument)
juce_add_binary_data(CDAssets SOURCES Resources/background.jpg)
target_sources(ChillingDragon PRIVATE Source/Engine.cpp Source/Processor.cpp Source/Editor.cpp)
target_compile_definitions(ChillingDragon PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(ChillingDragon PRIVATE CDAssets juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags)
# Copia las muestras dentro del .vst3 (Contents/Resources) y junto al Standalone
add_custom_command(TARGET ChillingDragon_VST3 POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory
  ${CMAKE_SOURCE_DIR}/Samples "$<TARGET_FILE_DIR:ChillingDragon_VST3>/../Resources/Samples")
add_custom_command(TARGET ChillingDragon_Standalone POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory
  ${CMAKE_SOURCE_DIR}/Samples "$<TARGET_FILE_DIR:ChillingDragon_Standalone>/Samples")

juce_add_console_app(CDTest)
target_sources(CDTest PRIVATE Tests/test.cpp Source/Engine.cpp Source/Processor.cpp Source/Editor.cpp)
target_compile_definitions(CDTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(CDTest PRIVATE CDAssets juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)

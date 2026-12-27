cmake_minimum_required(VERSION 3.22)
project(BlownReed VERSION 0.1.2 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
enable_testing()

# The reeds, the filters and the treatments: plain C++, no JUCE.
add_library(reed_dsp INTERFACE)
target_include_directories(reed_dsp INTERFACE dsp)
if(MSVC)
  target_compile_options(reed_dsp INTERFACE $<$<COMPILE_LANGUAGE:CXX>:/fp:contract>)
endif()
add_executable(dsp_tests tests/dsp_tests.cpp)
target_link_libraries(dsp_tests PRIVATE reed_dsp)
add_test(NAME dsp COMMAND dsp_tests)

option(REED_BUILD_PLUGIN "Build the JUCE plugin and its tests" ON)
if(REED_BUILD_PLUGIN)
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.7 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)

  # Rendered artwork, made by art/bench.py and art/pack.py.
  file(GLOB REED_IMAGES CONFIGURE_DEPENDS art/images/*)
  juce_add_binary_data(artwork HEADER_NAME ArtData.h NAMESPACE artdata SOURCES ${REED_IMAGES})

  # The codes identify the plugin inside saved songs. Never change them.
  juce_add_plugin(BlownReed
    PRODUCT_NAME "Blown Reed"
    COMPANY_NAME "Radiophonic Instruments"     # shared by all of them, so that hosts can list them together
    BUNDLE_ID "local.blownreed.plugin"
    PLUGIN_MANUFACTURER_CODE Hbrd
    PLUGIN_CODE Brd1
    FORMATS VST3 Standalone
    VST3_CATEGORIES Instrument Synth
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE)
  target_sources(BlownReed PRIVATE plugin/Processor.cpp plugin/Editor.cpp)
  target_compile_definitions(BlownReed PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(BlownReed PRIVATE reed_dsp artwork juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

  # The manual goes with each, for the Help button. A target of its own, so that a new manual is copied even when nothing else has changed.
  set(REED_MANUAL "${CMAKE_CURRENT_SOURCE_DIR}/manual/Blown Reed Manual.pdf")
  add_custom_target(reed_manual ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:BlownReed_VST3>/../Resources"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${REED_MANUAL}" "$<TARGET_FILE_DIR:BlownReed_VST3>/../Resources/Blown Reed Manual.pdf"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${REED_MANUAL}" "$<TARGET_FILE_DIR:BlownReed_Standalone>" VERBATIM)
  add_dependencies(reed_manual BlownReed_VST3 BlownReed_Standalone)

  juce_add_console_app(plugin_tests PRODUCT_NAME "plugin_tests")
  target_sources(plugin_tests PRIVATE tests/plugin_tests.cpp)
  target_link_libraries(plugin_tests PRIVATE BlownReed reed_dsp artwork juce::juce_audio_utils)
  add_test(NAME plugin COMMAND plugin_tests)
endif()

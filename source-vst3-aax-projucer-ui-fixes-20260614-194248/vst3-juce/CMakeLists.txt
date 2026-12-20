cmake_minimum_required(VERSION 3.22)

project(DB5035Compressor VERSION 1.3.2)

option(DB5035_FETCH_JUCE "Download JUCE with CMake FetchContent" ON)
option(DB5035_ENABLE_VINTAGE_UI "Build the optional hardware-inspired UI and its resources" ON)
set(DB5035_JUCE_PATH "" CACHE PATH "Path to a local JUCE checkout when DB5035_FETCH_JUCE is OFF")

set(DB5035_PLUGIN_FORMATS VST3 AAX Standalone CLAP)
if(APPLE)
    list(APPEND DB5035_PLUGIN_FORMATS AU)
endif()

if(DB5035_FETCH_JUCE)
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.13
    )
    FetchContent_MakeAvailable(JUCE)
else()
    if(NOT DB5035_JUCE_PATH)
        message(FATAL_ERROR "Set DB5035_JUCE_PATH to a local JUCE checkout, or enable DB5035_FETCH_JUCE.")
    endif()
    add_subdirectory("${DB5035_JUCE_PATH}" JUCE)
endif()

add_subdirectory(../clap-juce-extensions clap-juce-extensions)

juce_add_plugin(DB5035Compressor
    COMPANY_NAME "Qing Audio"
    BUNDLE_ID "com.codexaudio.db5035qingcompressor"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE CdxA
    PLUGIN_CODE Db3Q
    FORMATS ${DB5035_PLUGIN_FORMATS}
    VST3_CATEGORIES Fx Dynamics
    AAX_CATEGORY AAX_ePlugInCategory_Dynamics
    PRODUCT_NAME "DB-5035 Qing Compressor"
)

# Static discovery must work before the plug-in is loaded, with Agent Read OFF.
# These are resources, not a service. The client runs only on explicit request.
set(db5035_agent_files
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/agent-guide.json"
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/db5035_agent.py")
if(APPLE)
    set_source_files_properties(${db5035_agent_files} PROPERTIES
        HEADER_FILE_ONLY TRUE MACOSX_PACKAGE_LOCATION Resources)
    foreach(format VST3 AU)
        target_sources(DB5035Compressor_${format} PRIVATE ${db5035_agent_files})
    endforeach()
else()
    set(agent_dest "$<TARGET_FILE_DIR:DB5035Compressor_VST3>/../Resources")
    add_custom_target(DB5035AgentResources
        COMMAND ${CMAKE_COMMAND} -E make_directory "${agent_dest}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${db5035_agent_files} "${agent_dest}"
        VERBATIM)
    add_dependencies(DB5035Compressor_VST3 DB5035AgentResources)
endif()

clap_juce_extensions_plugin(
    TARGET DB5035Compressor
    CLAP_ID "com.codexaudio.qing-compressor"
    CLAP_FEATURES audio-effect stereo
)

if(DB5035_ENABLE_VINTAGE_UI)
    juce_add_binary_data(DB5035Resources
        SOURCES
            Source/Resources/panel.png
            Source/Resources/OpenSans-Regular.ttf
            Source/Resources/OpenSans-LightItalic.ttf
    )
endif()

juce_generate_juce_header(DB5035Compressor)

target_sources(DB5035Compressor
    PRIVATE
        Source/BS1770LoudnessMatch.h
        Source/DiodeBridgeCompressor.h
        Source/AgentHistory.h
        Source/AgentEndpoint.h
        Source/AgentEndpoint.cpp
        Source/DisplayReader.cpp
        Source/DisplayProviderV1.h
        Source/ReadDisplayVST3.h
        Source/MultiKey.cpp
        Source/MultiKey.h
        Source/KeyPanel.h
        Source/QQChainScopeMultiSidechainApiV1.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
)

target_compile_features(DB5035Compressor PRIVATE cxx_std_17)
target_include_directories(DB5035Compressor PRIVATE
    "${JUCE_MODULES_DIR}/juce_audio_processors_headless/format_types/VST3_SDK")

if(MSVC)
    target_compile_options(DB5035Compressor PRIVATE /utf-8)
endif()

target_compile_definitions(DB5035Compressor
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        DB5035_ENABLE_VINTAGE_UI=$<BOOL:${DB5035_ENABLE_VINTAGE_UI}>
)

target_link_libraries(DB5035Compressor
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        clap_juce_extensions
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(DB5035_ENABLE_VINTAGE_UI)
    target_link_libraries(DB5035Compressor PRIVATE DB5035Resources)
endif()

enable_testing()

add_executable(DB5035MatchSelfTest
    tests/bs1770_match_selftest.cpp
)

target_compile_features(DB5035MatchSelfTest PRIVATE cxx_std_17)
target_include_directories(DB5035MatchSelfTest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

if(MSVC)
    target_compile_options(DB5035MatchSelfTest PRIVATE /utf-8)
endif()

add_test(NAME DB5035MatchSelfTest COMMAND DB5035MatchSelfTest)

add_executable(DB5035ProcessorTest tests/processor_toggle_test.cpp)
target_compile_features(DB5035ProcessorTest PRIVATE cxx_std_17)
target_include_directories(DB5035ProcessorTest PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "$<TARGET_PROPERTY:DB5035Compressor,INCLUDE_DIRECTORIES>")
target_compile_definitions(DB5035ProcessorTest PRIVATE
    "$<TARGET_PROPERTY:DB5035Compressor,COMPILE_DEFINITIONS>")
target_link_libraries(DB5035ProcessorTest PRIVATE DB5035Compressor)
if(MSVC)
    target_compile_options(DB5035ProcessorTest PRIVATE /utf-8)
endif()
add_test(NAME DB5035ProcessorTest COMMAND DB5035ProcessorTest)

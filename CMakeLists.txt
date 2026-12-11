cmake_minimum_required(VERSION 3.22)
project(KickBuilder VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/third_party/JUCE" CACHE PATH "Path to the JUCE checkout")
if(NOT EXISTS "${JUCE_PATH}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found. Run tools/fetch_deps.sh first.")
endif()

add_subdirectory(${JUCE_PATH} ${CMAKE_BINARY_DIR}/juce)

# -----------------------------------------------------------------
# MinGW: link the runtime statically.
# Without this the VST3 pulls in libwinpthread-1.dll, libgcc_s_seh-1.dll and
# libstdc++-6.dll, which most DAWs do not find next to the plugin bundle.
if(MINGW)
    string(APPEND CMAKE_MODULE_LINKER_FLAGS " -static")
    string(APPEND CMAKE_EXE_LINKER_FLAGS " -static")
endif()

# ----------------------------------------------------------------- shared DSP core
add_library(kb_core STATIC
    core/kb_dsp.cpp
    core/kb_kick.cpp
    core/kb_fx.cpp
    core/kb_conv.cpp
    core/kb_engine.cpp
    core/kb_wav.cpp
)
target_include_directories(kb_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)

# ----------------------------------------------------------------- the VST3 plugin
# When cross compiling, JUCE cannot run its Windows manifest helper on the host,
# so the moduleinfo.json is written by tools/make_vst3_manifest.py instead.
if(CMAKE_CROSSCOMPILING)
    set(KB_VST3_AUTO_MANIFEST FALSE)
else()
    set(KB_VST3_AUTO_MANIFEST TRUE)
endif()

juce_add_plugin(KickBuilder
    COMPANY_NAME "Kick Builder Project"
    BUNDLE_ID "com.kickbuilder.plugin"
    PLUGIN_MANUFACTURER_CODE Kbkb
    PLUGIN_CODE Kbbu
    FORMATS VST3
    PRODUCT_NAME "Kick Builder"
    DESCRIPTION "Techno kick generator: style rules, chaos layers and a 9 module FX rack"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_AUTO_MANIFEST ${KB_VST3_AUTO_MANIFEST}
    VST3_CATEGORIES "Instrument" "Drum" "Synth"
)

target_sources(KickBuilder PRIVATE
    plugin/KickBuilderProcessor.cpp
    plugin/KickBuilderProcessorSync.cpp
    plugin/KickBuilderEditor.cpp
)
target_link_libraries(KickBuilder PRIVATE kb_core juce::juce_audio_utils juce::juce_dsp)
target_compile_definitions(KickBuilder PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_USE_DIRECT2D=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_USE_FLAC=0
    JUCE_USE_OGGVORBIS=0
    JUCE_USE_MP3AUDIOFORMAT=0
    JUCE_USE_WINDOWS_MEDIA_FORMAT=0
)

# ----------------------------------------------------------------- standalone app
juce_add_gui_app(KickBuilderStandalone
    PRODUCT_NAME "Kick Builder"
    COMPANY_NAME "Kick Builder Project"
    BUNDLE_ID "com.kickbuilder.standalone"
    FORMATS Standalone
    NEEDS_MIDI_INPUT TRUE
)

target_sources(KickBuilderStandalone PRIVATE
    plugin/KickBuilderProcessor.cpp
    plugin/KickBuilderProcessorSync.cpp
    plugin/KickBuilderEditor.cpp
    standalone/Main.cpp
)
target_link_libraries(KickBuilderStandalone PRIVATE kb_core juce::juce_audio_utils juce::juce_dsp)
target_compile_definitions(KickBuilderStandalone PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_USE_DIRECT2D=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_USE_FLAC=0
    JUCE_USE_OGGVORBIS=0
    JUCE_USE_MP3AUDIOFORMAT=0
    JUCE_USE_WINDOWS_MEDIA_FORMAT=0
)

# ----------------------------------------------------------------- CLI renderer
add_executable(kb_cli tools/kb_cli.cpp)
target_link_libraries(kb_cli PRIVATE kb_core)
target_include_directories(kb_cli PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/core)

# ----------------------------------------------------------------- plugin tests
# The JUCE version decides which test can be built: JUCE 8 moved the VST3 plugin
# format out of the framework, so the full host round trip is a JUCE 7 build.
file(STRINGS "${JUCE_PATH}/CMakeLists.txt" _kb_juce_version_line REGEX "project\\(JUCE VERSION")
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" KB_JUCE_VERSION "${_kb_juce_version_line}")
message(STATUS "Kick Builder: building against JUCE ${KB_JUCE_VERSION}")

juce_add_console_app(kb_plugin_test PRODUCT_NAME "kb_plugin_test")
target_sources(kb_plugin_test PRIVATE
    tools/kb_plugin_test.cpp
    plugin/KickBuilderProcessor.cpp
    plugin/KickBuilderProcessorSync.cpp
    plugin/KickBuilderEditor.cpp
)
target_link_libraries(kb_plugin_test PRIVATE kb_core juce::juce_audio_processors juce::juce_audio_utils juce::juce_dsp)
target_compile_definitions(kb_plugin_test PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_USE_DIRECT2D=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_USE_FLAC=0
    JUCE_USE_OGGVORBIS=0
    JUCE_USE_MP3AUDIOFORMAT=0
    JUCE_USE_WINDOWS_MEDIA_FORMAT=0
)

# NOTE: JUCE 8 removed the VST3 plugin format from the framework (it now lives in
# the separate JUCE-VST3-Client repository), so a full VST3 host round trip cannot be
# built from this tree alone. kb_plugin_test covers the processor and checks the
# built binary, and the built bundle is additionally verified by loading it into a
# DAW.

# JUCE 8 removed the VST3 plugin format from the framework (it now lives in the
# separate JUCE-VST3-Client repository), so the host round trip only exists for
# the JUCE 7 build - which is exactly the build that produces the Windows VST3.
if (KB_JUCE_VERSION VERSION_LESS 8.0 AND NOT MINGW)
    juce_add_console_app(kb_vst3_host_test PRODUCT_NAME "kb_vst3_host_test")
    target_sources(kb_vst3_host_test PRIVATE tools/kb_vst3_host_test.cpp)
    target_link_libraries(kb_vst3_host_test PRIVATE juce::juce_audio_processors)
    target_compile_definitions(kb_vst3_host_test PUBLIC
        JUCE_PLUGINHOST_VST3=1
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_USE_FLAC=0
        JUCE_USE_OGGVORBIS=0
        JUCE_USE_MP3AUDIOFORMAT=0
        JUCE_USE_WINDOWS_MEDIA_FORMAT=0
    )
endif()

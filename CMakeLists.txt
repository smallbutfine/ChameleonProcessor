# ChameleonProcessor — JUCE plugin with WebView2 UI
# Standalone build: vendors JUCE (submodule) + APC framework headers (common/)
cmake_minimum_required(VERSION 3.22)
project(ChameleonProcessor VERSION 0.1.2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE is a git submodule at _tools/JUCE — load it into this build.
# (find_package(JUCE) never worked here: nothing installs a JUCEConfig.cmake,
#  so juce_add_plugin and every juce:: target were undefined.)
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/_tools/JUCE/CMakeLists.txt")
    message(FATAL_ERROR
        "JUCE submodule not found at _tools/JUCE. "
        "Run: git submodule update --init --recursive")
endif()
add_subdirectory(_tools/JUCE EXCLUDE_FROM_ALL)

# ============================================
# OPTIONAL FEATURES
# ============================================
option(ChameleonProcessor_ENABLE_CLAP "Build ChameleonProcessor in CLAP format" ON)
option(ChameleonProcessor_UI_KIT "Build ChameleonProcessor with the APC UI kit bridge" ON)

# ============================================
# PLATFORM DETECTION
# ============================================
if(WIN32)
    set(JUCE_USE_WIN_WEBVIEW2 ON CACHE BOOL "" FORCE)
    add_definitions(-DJUCE_USE_WIN_WEBVIEW2=1)
    add_definitions(-DJUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1)
elseif(APPLE)
    add_definitions(-DJUCE_USE_CURL=0)
elseif(UNIX AND NOT APPLE)
    add_definitions(-DJUCE_USE_CURL=0)
    add_definitions(-DJUCE_JACK=1)
endif()

add_definitions(-DJUCE_WEB_BROWSER=1)
add_definitions(-DJUCE_VST3_CAN_REPLACE_VST2=0)
add_definitions(-D_USE_MATH_DEFINES=1)

# ============================================
# PLUGIN TARGET
# ============================================
juce_add_plugin (ChameleonProcessor
    COMPANY_NAME "Martin Haverland"
    PLUGIN_MANUFACTURER_CODE SmBF
    PLUGIN_CODE ChmP
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "ChameleonProcessor"
    VERSION 0.1.2
    NEEDS_WEBVIEW2 TRUE
    NEEDS_WEB_BROWSER TRUE
)

# UI KIT (APC WebView bridge) — must come after juce_add_plugin created the target
if(ChameleonProcessor_UI_KIT)
    target_compile_definitions(ChameleonProcessor PUBLIC APC_UI_KIT=1)
endif()

# CLAP (requires clap-juce-extensions submodule — ON by default in standalone)
# Formerly guarded by COMMAND clap_juce_extensions_plugin, but the extension was
# never add_subdirectory()'d, so the command never existed and the
# ChameleonProcessor_CLAP target the CI workflow builds was never created.
if(ChameleonProcessor_ENABLE_CLAP)
    if(NOT EXISTS "${CMAKE_SOURCE_DIR}/_tools/clap-juce-extensions/CMakeLists.txt")
        message(FATAL_ERROR
            "clap-juce-extensions submodule not found. Run: "
            "git submodule update --init --recursive "
            "(or configure with -DChameleonProcessor_ENABLE_CLAP=OFF)")
    endif()
    add_subdirectory(_tools/clap-juce-extensions EXCLUDE_FROM_ALL)
    clap_juce_extensions_plugin (TARGET ChameleonProcessor
        CLAP_ID "com.smallbutfine.chameleonprocessor"
        CLAP_FEATURES audio-effect)
endif()

# ============================================
# Embed web UI files into binary
# ============================================
juce_add_binary_data (ChameleonProcessor_WebUI
    SOURCES
        Source/ui/public/index.html
        Source/ui/public/preset-browser.html
        Source/ui/public/apc-ui/apc-core.css
        Source/ui/public/apc-ui/apc-components.css
        Source/ui/public/apc-ui/apc-widgets.css
        Source/ui/public/apc-ui/apc-viz.css
        Source/ui/public/apc-ui/fonts/inter-400.woff2
        Source/ui/public/apc-ui/fonts/inter-500.woff2
        Source/ui/public/apc-ui/fonts/inter-600.woff2
        Source/ui/public/apc-ui/fonts/jetbrains-mono-400.woff2
        Source/ui/public/apc-ui/fonts/jetbrains-mono-500.woff2
        Source/ui/public/apc-ui/apc-bridge.js
        Source/ui/public/apc-ui/apc-chrome.js
        Source/ui/public/apc-ui/apc-controls.js
        Source/ui/public/apc-ui/apc-fit.js
        Source/ui/public/apc-ui/apc-help.js
        Source/ui/public/apc-ui/apc-kit.js
        Source/ui/public/apc-ui/apc-license-ui.js
        Source/ui/public/apc-ui/apc-mock-viz.js
        Source/ui/public/apc-ui/apc-mock.js
        Source/ui/public/apc-ui/apc-presets.js
        Source/ui/public/apc-ui/apc-settings.js
        Source/ui/public/apc-ui/apc-update-ui.js
        Source/ui/public/apc-ui/apc-viz.js
        Source/ui/public/apc-ui/apc-widgets.js
)

# ============================================
# SOURCE FILES
# ============================================
target_sources (ChameleonProcessor
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/ParameterIDs.hpp
)

# ============================================
# INCLUDE DIRECTORIES
# ============================================
target_include_directories(ChameleonProcessor
    PUBLIC
        Source
    PRIVATE
        common
)

# ============================================
# LINK LIBRARIES
# ============================================
target_link_libraries (ChameleonProcessor
    PRIVATE
        ChameleonProcessor_WebUI
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_plugin_client
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

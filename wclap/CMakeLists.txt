# oXygen as a WCLAP, see circuit-forge/cmake/circuit-forge.cmake for the two configurations. It needs no submodules.
cmake_minimum_required(VERSION 3.25)
project(oxygen-wclap VERSION 1.2.3 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")

set(CIRCUIT_FORGE_JUCE_DEFINITIONS
    JucePlugin_Name="oXygen" JucePlugin_Desc="oXygen" JucePlugin_Manufacturer="Wamphyre"
    JucePlugin_VersionString="${PROJECT_VERSION}" JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=0
    JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=1)
include("${CIRCUIT_FORGE}/cmake/circuit-forge-juce.cmake")

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(SRC "${ROOT}/Source")
set(BUNDLE "${CMAKE_BINARY_DIR}/oxygen.wclap")

file(GLOB MODULES "${SRC}/Modules/*.cpp")
add_library(oxygen_processor OBJECT "${SRC}/PluginProcessor.cpp" "${SRC}/AI/InferenceEngine.cpp" "${SRC}/AI/ReferenceAudio.cpp" ${MODULES})
target_include_directories(oxygen_processor PUBLIC "${CMAKE_CURRENT_LIST_DIR}/shim" "${CMAKE_CURRENT_BINARY_DIR}/generated" "${SRC}")
# The module's queues also carry the audio to the page, which may be late: 131072 samples are 2.7 s at 48 kHz
target_compile_definitions(oxygen_processor PUBLIC
    $<$<NOT:$<STREQUAL:${CIRCUIT_FORGE_VARIANT},editor>>:OXYGEN_HEADLESS=1 OXYGEN_AUDIO_QUEUE_SIZE=131072>)
target_compile_options(oxygen_processor PRIVATE -w)
target_link_libraries(oxygen_processor PUBLIC circuit_forge_juce)

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    circuit_forge_binary_data(BINARY_DATA BinaryData "${ROOT}/assets/oxygen_icon.svg" "${ROOT}/assets/reference_icon.svg")
    # The original names two fonts it doesn't bring, so it shows the system's default. That is DejaVu Sans here.
    set(FONTS "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans.ttf" "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans-Bold.ttf")
    circuit_forge_binary_data(WEB_FONTS WebFonts ${FONTS})
    file(GLOB GUI "${SRC}/GUI/*.cpp")
    add_executable(oxygen_editor editor.cpp "${SRC}/PluginEditor.cpp" ${GUI} ${BINARY_DATA} ${WEB_FONTS})
    target_compile_options(oxygen_editor PRIVATE -w)
    target_link_libraries(oxygen_editor PRIVATE oxygen_processor)
    circuit_forge_editor(oxygen_editor BUNDLE "${BUNDLE}" PAGE "${CMAKE_CURRENT_LIST_DIR}/index.html")
else()
    add_executable(oxygen_module module.cpp "${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp")
    target_link_libraries(oxygen_module PRIVATE oxygen_processor)
    circuit_forge_module(oxygen_module BUNDLE "${BUNDLE}")
    add_custom_command(TARGET oxygen_module POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "${ROOT}/LICENSE" "${BUNDLE}/LICENSE" VERBATIM)
endif()

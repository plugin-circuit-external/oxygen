/*
    What the editor (ui.wasm) and the engine (module.wasm) exchange beside parameters and states. Both hold a complete
    OxygenAudioProcessor, but the editor's never plays: it is what the editor edits and shows, and the assistant's analysis
    runs on it.

        rack     UI -> module   i32 scale of the interface in percent, then the names of the rack's modules, one per line
        monitor  UI -> module   i32 MatchedMonitor::Mode, the A/B comparison, which isn't in the state
        audio    module -> UI   AudioHeader and samples: the plugin's input and output, for the analyser and the assistant

    Everything here runs on the main thread.
*/

#pragma once

#include "PluginProcessor.h"

#include <wclap_juce/protocol.h>

#include <cstring>

namespace oxygen_sync
{
enum Frame : uint8_t
{
    kRack = juce::webclap::protocol::firstPluginType,
    kMonitor,
    kAudio
};

/** Followed by the samples (float) of every channel that is `sent`. */
struct AudioHeader
{
    static constexpr uint32_t numChannels = 4; // input left and right, output left and right
    static constexpr uint8_t silent = 0xff, sent = 0xfe; // or the number of an earlier channel that is the same

    double sampleRate;
    float levels[numChannels];
    uint32_t numSamples;
    uint8_t channels[numChannels];
};

/** What the state has beside parameters. */
struct Rack
{
    int32_t scale = 100;
    juce::StringArray modules;

    static Rack of (const OxygenAudioProcessor& p) { return { p.uiScalePercent.load(), p.getCurrentModuleOrder() }; }

    bool operator== (const Rack& other) const { return scale == other.scale && modules == other.modules; }
};
} // namespace oxygen_sync

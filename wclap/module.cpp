/*
    oXygen as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. OXYGEN_HEADLESS leaves out the editors,
    which are ui.wasm (editor.cpp). sync.h lists what the two exchange beside parameters and states.
*/

#include "sync.h"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

#include <atomic>

namespace
{
using namespace oxygen_sync;
using Monitor = oxygen::dsp::MatchedMonitor;

/** Runs on the main thread, while the audio thread may be processing. */
struct Page final : wclap_juce::PageExtension
{
    void receive (juce::AudioProcessor& processor, std::uint8_t type, const void* payload, std::size_t size) override
    {
        auto& p = static_cast<OxygenAudioProcessor&> (processor);
        int32_t number = 0;
        if (size < sizeof (number))
            return;
        std::memcpy (&number, payload, sizeof (number));

        if (type == kRack)
        {
            const auto* names = static_cast<const char*> (payload) + sizeof (number);
            Rack rack { number, juce::StringArray::fromLines (juce::String::fromUTF8 (names, (int) (size - sizeof (number)))) };
            rack.modules.removeEmptyStrings();
            if (number < 100 || number > 200 || number % 25 != 0 || rack == Rack::of (p)) // the scales of the original's menu
                return;

            p.uiScalePercent.store (rack.scale);
            if (rack.modules != p.getCurrentModuleOrder())
                p.setModuleOrder (rack.modules);
            pageEditedState = true;
        }
        else if (type == kMonitor && number >= Monitor::off && number <= Monitor::processed)
        {
            wantedMonitor = static_cast<Monitor::Mode> (number);
            p.monitor.mode.store (wantedMonitor);
        }
    }

    void opened() override
    {
        justOpened = true;
        wantedMonitor = Monitor::off;
    }

    void update (juce::AudioProcessor& processor, const Sender& send) override
    {
        auto& p = static_cast<OxygenAudioProcessor&> (processor);
        lastUpdate = juce::Time::getMillisecondCounter();
        pageIsOpen = true;
        p.monitor.mode.store (wantedMonitor);

        // The queues have been full since the last page closed
        if (std::exchange (justOpened, false))
            takeAudio (p);
        else if (const auto numSamples = takeAudio (p); numSamples > 0)
            sendAudio (p, numSamples, send);
    }

    bool needsMainThread (juce::AudioProcessor&) const noexcept override { return pageIsOpen.load (std::memory_order_relaxed); }

    /** The original's editor switches the comparison off when it closes. Nobody tells the module, but the updates stop. */
    void runMainThread (juce::AudioProcessor& processor) override
    {
        if (! pageIsOpen || juce::Time::getMillisecondCounter() - lastUpdate < 1000)
            return;

        pageIsOpen = false;
        static_cast<OxygenAudioProcessor&> (processor).monitor.mode.store (Monitor::off);
    }

private:
    int takeAudio (OxygenAudioProcessor& p)
    {
        auto &input = p.getInputAudioBufferQueue(), &output = p.getOutputAudioBufferQueue();
        // The output's comes last in a block, so the input has at least as many
        const auto numSamples = juce::jmin (output.getNumReady(), input.getNumReady());
        for (auto& channel : channels)
            channel.resize ((size_t) numSamples);
        if (numSamples > 0)
        {
            input.pop (channels[0].data(), channels[1].data(), numSamples);
            output.pop (channels[2].data(), channels[3].data(), numSamples);
        }
        return numSamples;
    }

    void sendAudio (const OxygenAudioProcessor& p, int numSamples, const Sender& send)
    {
        AudioHeader header {};
        header.sampleRate = p.getSampleRate();
        header.numSamples = (uint32_t) numSamples;
        for (int c = 0; c < 2; ++c)
        {
            header.levels[c] = p.getInputLevel (c);
            header.levels[c + 2] = p.getOutputLevel (c);
        }

        frame.resize (sizeof (header));
        for (size_t c = 0; c < channels.size(); ++c)
        {
            const auto& samples = channels[c];
            header.channels[c] = AudioHeader::sent;
            if (std::all_of (samples.begin(), samples.end(), [] (float s) { return juce::exactlyEqual (s, 0.0f); }))
                header.channels[c] = AudioHeader::silent;
            for (size_t other = 0; other < c && header.channels[c] == AudioHeader::sent; ++other)
                if (header.channels[other] == AudioHeader::sent && samples == channels[other])
                    header.channels[c] = (uint8_t) other;

            if (header.channels[c] == AudioHeader::sent)
            {
                const auto* bytes = reinterpret_cast<const uint8_t*> (samples.data());
                frame.insert (frame.end(), bytes, bytes + samples.size() * sizeof (float));
            }
        }
        std::memcpy (frame.data(), &header, sizeof (header));
        send (kAudio, frame.data(), frame.size());
    }

    std::array<std::vector<float>, AudioHeader::numChannels> channels;
    std::vector<uint8_t> frame;
    std::atomic<bool> pageIsOpen { false };
    Monitor::Mode wantedMonitor = Monitor::off;
    uint32_t lastUpdate = 0;
    bool justOpened = false;
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_AUDIO_EFFECT, CLAP_PLUGIN_FEATURE_MASTERING, CLAP_PLUGIN_FEATURE_STEREO, nullptr };

    static const PluginInfo info {
        "com.Wamphyre.oXygen", // the original's bundle id, it has no CLAP
        JucePlugin_Name,
        JucePlugin_Manufacturer,
        "https://github.com/Wamphyre/oXygen",
        JucePlugin_VersionString,
        "Mastering suite with a rack of processors and an assistant that suggests settings",
        features,
        "/ui/index.html",
        1100,
        1240
    };

    return info;
}

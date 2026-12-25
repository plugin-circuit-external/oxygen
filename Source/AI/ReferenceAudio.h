#pragma once

#include "InferenceEngine.h"

namespace oxygen
{
    bool readReferenceExcerpt(const juce::File& file, juce::AudioBuffer<float>& audio, double& sampleRate,
                              juce::String& error, const InferenceEngine::CancellationCheck& cancelled = {});
    Steps<bool> readReferenceExcerptSteps(const juce::File&, juce::AudioBuffer<float>&, double& sampleRate,
                                          juce::String& error, const InferenceEngine::CancellationCheck&);
}

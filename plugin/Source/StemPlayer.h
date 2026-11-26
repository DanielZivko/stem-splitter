#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>

namespace stemsplitter
{

struct StemAudioData
{
    juce::AudioBuffer<float> buffer;
    double sampleRate = 44100.0;
    juce::File sourceFile;
};

class StemPlayer
{
public:
    StemPlayer();
    ~StemPlayer();

    void prepareToPlay(double hostSampleRate, int maxBlockSize);
    void releaseResources();

    /** Asynchronously decodes & resamples a WAV stem to match hostSampleRate. */
    void loadFileAsync(const juce::File& wavFile,
                       std::function<void(bool success, const juce::String& infoOrError)> onFinished);

    /** Clears currently loaded audio safely. */
    void clear();

    /** Real-time lock-free playback synced to DAW transport playhead. */
    void processBlock(juce::AudioBuffer<float>& output,
                      const juce::AudioPlayHead::PositionInfo* pos,
                      float targetLinearGain,
                      double startOffsetSeconds,
                      bool muted);

    bool hasAudioLoaded() const { return activeData.load(std::memory_order_acquire) != nullptr; }
    double getLoadedDurationSeconds() const { return loadedDurationSec.load(std::memory_order_relaxed); }
    juce::File getLoadedFile() const;

private:
    void swapActiveData(std::unique_ptr<StemAudioData> nextData);

    class LoaderThread;
    std::unique_ptr<LoaderThread> loaderThread;

    std::atomic<double> currentHostSampleRate { 44100.0 };
    std::atomic<double> loadedDurationSec { 0.0 };

    std::atomic<const StemAudioData*> activeData { nullptr };
    std::atomic<int> audioThreadReaders { 0 };

    mutable std::mutex ownerMutex;
    std::unique_ptr<StemAudioData> ownedData;
    juce::File lastRequestedFile;

    // Audio-thread only state
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSmoother;
    int64_t expectedNextSample = -1;
    int fadeInSamplesRemaining = 0;
    static constexpr int kMicroFadeSamples = 64;
};

} // namespace stemsplitter

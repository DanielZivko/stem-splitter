#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <functional>
#include <mutex>

namespace stemsplitter
{

struct SeparationProgress
{
    juce::String stage;      // init | waiting_cache | downloading | loading | separating | cached | done | error
    int progress = 0;        // 0..100
    juce::String message;
    juce::String outputWav;
    juce::StringArray outputWavs;
    juce::String engine;
    bool cached = false;
};

struct SeparationRequest
{
    juce::File audioFile;
    juce::StringArray stemIds;
    juce::String downloadModelId; // If non-empty, runs `--download-model <id>` instead of audio separation
    int overlap = 2;
    juce::File cacheDir;
    juce::File modelsDir;
};

class SeparationRunner : private juce::Thread
{
public:
    SeparationRunner();
    ~SeparationRunner() override;

    using ProgressCallback = std::function<void(const SeparationProgress&)>;

    bool isRunning() const { return runningFlag.load(std::memory_order_acquire); }

    void startSeparation(const SeparationRequest& request, ProgressCallback callback);
    void cancel();

    static juce::File resolvePythonBinary();
    static juce::File resolveWorkerScript();
    static juce::File resolveModelsDirectory();

private:
    void run() override;
    void terminateChildProcess();
    void dispatchProgress(const SeparationProgress& p);

    std::mutex stateMutex;
    SeparationRequest currentRequest;
    ProgressCallback progressCallback;

    std::atomic<bool> runningFlag { false };
    std::atomic<bool> cancelRequested { false };
    std::atomic<int> activeChildPid { -1 };
};

} // namespace stemsplitter

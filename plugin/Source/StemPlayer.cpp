#include "StemPlayer.h"

#include <cmath>
#include <thread>
#include <chrono>

namespace stemsplitter
{

class StemPlayer::LoaderThread : public juce::Thread
{
public:
    explicit LoaderThread(StemPlayer& ownerRef)
        : juce::Thread("StemPlayerLoader"), owner(ownerRef)
    {
    }

    ~LoaderThread() override
    {
        stopThread(4000);
    }

    void requestLoad(const juce::File& file,
                     double targetSr,
                     std::function<void(bool, const juce::String&)> cb)
    {
        {
            std::lock_guard<std::mutex> lock(reqMutex);
            pendingFile = file;
            pendingSampleRate = targetSr;
            pendingCallback = std::move(cb);
            hasPending = true;
            ++requestSeq;
        }
        if (!isThreadRunning())
            startThread(juce::Thread::Priority::normal);
        notify();
    }

    void run() override
    {
        juce::AudioFormatManager formatManager;
        formatManager.registerBasicFormats();
       #if JUCE_MAC
        formatManager.registerFormat(new juce::CoreAudioFormat(), false);
       #endif

        while (!threadShouldExit())
        {
            juce::File file;
            double targetSr = 44100.0;
            std::function<void(bool, const juce::String&)> cb;
            uint64_t seq = 0;

            {
                std::lock_guard<std::mutex> lock(reqMutex);
                if (!hasPending)
                {
                    // Release lock before waiting
                }
                else
                {
                    file = pendingFile;
                    targetSr = pendingSampleRate;
                    cb = std::move(pendingCallback);
                    hasPending = false;
                    seq = requestSeq;
                }
            }

            if (!file.existsAsFile())
            {
                if (cb)
                {
                    juce::MessageManager::callAsync([cb = std::move(cb)]()
                    {
                        cb(false, juce::String::fromUTF8("Arquivo WAV do stem não encontrado."));
                    });
                }
                wait(250);
                continue;
            }

            auto reader = std::unique_ptr<juce::AudioFormatReader>(formatManager.createReaderFor(file));
            if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0.0)
            {
                if (cb)
                {
                    juce::MessageManager::callAsync([cb = std::move(cb)]()
                    {
                        cb(false, "Falha ao decodificar WAV do stem.");
                    });
                }
                wait(250);
                continue;
            }

            const int numCh = std::min(2, std::max(1, static_cast<int>(reader->numChannels)));
            const int srcLen = static_cast<int>(reader->lengthInSamples);
            juce::AudioBuffer<float> srcBuf(2, srcLen);
            srcBuf.clear();

            if (numCh == 1)
            {
                reader->read(&srcBuf, 0, srcLen, 0, true, false);
                srcBuf.copyFrom(1, 0, srcBuf, 0, 0, srcLen);
            }
            else
            {
                reader->read(&srcBuf, 0, srcLen, 0, true, true);
            }

            if (threadShouldExit())
                break;

            auto nextData = std::make_unique<StemAudioData>();
            nextData->sourceFile = file;

            const double srcSr = reader->sampleRate;
            if (targetSr > 0.0 && std::abs(srcSr - targetSr) > 1.0)
            {
                const double ratio = srcSr / targetSr;
                const int dstLen = std::max(1, static_cast<int>(std::ceil(static_cast<double>(srcLen) / ratio)));
                nextData->buffer.setSize(2, dstLen, false, true, false);

                for (int ch = 0; ch < 2; ++ch)
                {
                    juce::LagrangeInterpolator interp;
                    interp.reset();
                    interp.process(ratio, srcBuf.getReadPointer(ch), nextData->buffer.getWritePointer(ch), dstLen);
                }
                nextData->sampleRate = targetSr;
            }
            else
            {
                nextData->buffer = std::move(srcBuf);
                nextData->sampleRate = srcSr;
            }

            // Discard result if a newer load request arrived while decoding
            {
                std::lock_guard<std::mutex> lock(reqMutex);
                if (seq != requestSeq)
                    continue;
            }

            const double durSec = static_cast<double>(nextData->buffer.getNumSamples()) / nextData->sampleRate;
            owner.swapActiveData(std::move(nextData));
            owner.loadedDurationSec.store(durSec, std::memory_order_relaxed);

            if (cb)
            {
                const auto msg = juce::String::fromUTF8("Sincronizado • ")
                                 + juce::String::formatted("%.0f Hz", owner.currentHostSampleRate.load());
                juce::MessageManager::callAsync([cb = std::move(cb), msg]()
                {
                    cb(true, msg);
                });
            }

            wait(250);
        }
    }

private:
    StemPlayer& owner;
    std::mutex reqMutex;
    juce::File pendingFile;
    double pendingSampleRate = 44100.0;
    std::function<void(bool, const juce::String&)> pendingCallback;
    bool hasPending = false;
    uint64_t requestSeq = 0;
};

StemPlayer::StemPlayer()
    : loaderThread(std::make_unique<LoaderThread>(*this))
{
    gainSmoother.reset(44100.0, 0.015);
    gainSmoother.setCurrentAndTargetValue(1.0f);
}

StemPlayer::~StemPlayer()
{
    loaderThread->stopThread(4000);
    swapActiveData(nullptr);
}

void StemPlayer::prepareToPlay(double hostSampleRate, int /*maxBlockSize*/)
{
    if (hostSampleRate <= 0.0)
        hostSampleRate = 44100.0;

    const double prevSr = currentHostSampleRate.exchange(hostSampleRate, std::memory_order_acq_rel);
    gainSmoother.reset(hostSampleRate, 0.015);
    expectedNextSample = -1;
    fadeInSamplesRemaining = kMicroFadeSamples;

    // If Logic's sample rate changed while a stem was already loaded, re-resample cleanly in background
    if (std::abs(prevSr - hostSampleRate) > 1.0)
    {
        juce::File fileToReload;
        {
            std::lock_guard<std::mutex> lock(ownerMutex);
            if (ownedData != nullptr && std::abs(ownedData->sampleRate - hostSampleRate) > 1.0)
                fileToReload = ownedData->sourceFile;
        }
        if (fileToReload.existsAsFile())
            loaderThread->requestLoad(fileToReload, hostSampleRate, nullptr);
    }
}

void StemPlayer::releaseResources()
{
    expectedNextSample = -1;
}

void StemPlayer::loadFileAsync(const juce::File& wavFile,
                               std::function<void(bool, const juce::String&)> onFinished)
{
    {
        std::lock_guard<std::mutex> lock(ownerMutex);
        lastRequestedFile = wavFile;
    }
    loaderThread->requestLoad(wavFile, currentHostSampleRate.load(std::memory_order_acquire), std::move(onFinished));
}

void StemPlayer::clear()
{
    swapActiveData(nullptr);
    loadedDurationSec.store(0.0, std::memory_order_relaxed);
    std::lock_guard<std::mutex> lock(ownerMutex);
    lastRequestedFile = juce::File();
}

juce::File StemPlayer::getLoadedFile() const
{
    std::lock_guard<std::mutex> lock(ownerMutex);
    if (ownedData != nullptr)
        return ownedData->sourceFile;
    return lastRequestedFile;
}

void StemPlayer::swapActiveData(std::unique_ptr<StemAudioData> nextData)
{
    std::unique_ptr<StemAudioData> oldData;
    {
        std::lock_guard<std::mutex> lock(ownerMutex);
        activeData.store(nextData.get(), std::memory_order_release);
        oldData = std::move(ownedData);
        ownedData = std::move(nextData);
    }

    if (oldData != nullptr)
    {
        // Wait briefly on background/UI thread until any active processBlock finishes reading oldData
        int spins = 0;
        while (audioThreadReaders.load(std::memory_order_acquire) > 0 && spins < 500)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            ++spins;
        }
    }
}

void StemPlayer::processBlock(juce::AudioBuffer<float>& output,
                              const juce::AudioPlayHead::PositionInfo* pos,
                              float targetLinearGain,
                              double startOffsetSeconds,
                              bool muted)
{
    output.clear();

    if (muted || pos == nullptr || !pos->getIsPlaying() || !pos->getTimeInSamples().hasValue())
    {
        expectedNextSample = -1;
        return;
    }

    struct ReaderGuard
    {
        std::atomic<int>& counter;
        explicit ReaderGuard(std::atomic<int>& c) : counter(c) { counter.fetch_add(1, std::memory_order_acq_rel); }
        ~ReaderGuard() { counter.fetch_sub(1, std::memory_order_release); }
    } guard(audioThreadReaders);

    const StemAudioData* data = activeData.load(std::memory_order_acquire);
    if (data == nullptr || data->buffer.getNumSamples() <= 0)
    {
        expectedNextSample = -1;
        return;
    }

    const int numOutCh = output.getNumChannels();
    const int numSamples = output.getNumSamples();
    if (numOutCh <= 0 || numSamples <= 0)
        return;

    const double sr = currentHostSampleRate.load(std::memory_order_relaxed);
    const int64_t hostSamplePos = *pos->getTimeInSamples();
    const int64_t offsetSamples = static_cast<int64_t>(std::llround(startOffsetSeconds * sr));
    const int64_t readStart = hostSamplePos - offsetSamples;

    if (expectedNextSample < 0 || std::abs(readStart - expectedNextSample) > 2)
        fadeInSamplesRemaining = kMicroFadeSamples;

    expectedNextSample = readStart + numSamples;
    gainSmoother.setTargetValue(targetLinearGain);

    const int64_t totalSrcSamples = static_cast<int64_t>(data->buffer.getNumSamples());
    if (readStart + numSamples <= 0 || readStart >= totalSrcSamples)
    {
        gainSmoother.skip(numSamples);
        return;
    }

    const int outStart = (readStart < 0) ? static_cast<int>(-readStart) : 0;
    const int64_t srcStart = std::max<int64_t>(0, readStart);
    const int copyCount = static_cast<int>(std::min<int64_t>(numSamples - outStart, totalSrcSamples - srcStart));

    if (outStart > 0)
        gainSmoother.skip(outStart);

    const float* srcL = data->buffer.getReadPointer(0) + srcStart;
    const float* srcR = data->buffer.getReadPointer(data->buffer.getNumChannels() > 1 ? 1 : 0) + srcStart;
    float* dstL = output.getWritePointer(0) + outStart;
    float* dstR = (numOutCh > 1) ? (output.getWritePointer(1) + outStart) : nullptr;

    for (int i = 0; i < copyCount; ++i)
    {
        float g = gainSmoother.getNextValue();
        if (fadeInSamplesRemaining > 0)
        {
            const float fade = 1.0f - (static_cast<float>(fadeInSamplesRemaining) / static_cast<float>(kMicroFadeSamples));
            g *= fade;
            --fadeInSamplesRemaining;
        }

        dstL[i] = srcL[i] * g;
        if (dstR != nullptr)
            dstR[i] = srcR[i] * g;
    }

    const int trailing = numSamples - (outStart + copyCount);
    if (trailing > 0)
        gainSmoother.skip(trailing);
}

} // namespace stemsplitter

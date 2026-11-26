#pragma once

#include "LogicProjectScanner.h"
#include "SeparationRunner.h"
#include "StemCatalog.h"
#include "StemPlayer.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <functional>
#include <vector>

namespace stemsplitter
{

class StemSplitterAudioProcessor : public juce::AudioProcessor
{
public:
    StemSplitterAudioProcessor();
    ~StemSplitterAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // --- High-level API for the minimal Editor UI ---
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }

    void refreshActiveProject();
    void setProjectRoot(const juce::File& projectRoot);
    void rescanProjectAudioFiles();

    const LogicProjectInfo& getCurrentProject() const { return currentProject; }
    const std::vector<LogicAudioFileInfo>& getProjectAudioFiles() const { return projectAudioFiles; }

    juce::String getSelectedAudioPath() const { return selectedAudioPath; }
    void setSelectedAudioPath(const juce::String& path, bool clearSyncedRegionBadge = true);

    /**
     * Checks Logic Pro's currently selected audio region and automatically selects
     * the corresponding audio file from the project.
     * When `forceOnExternalClick` is false, only updates if Logic's selected region actually changed
     * so manual dropdown choices are never overridden.
     */
    bool syncAudioSelectionFromLogic(void* ignoreNativeView, bool forceOnExternalClick);
    juce::String getLastSyncedRegionName() const { return lastSyncedRegionName; }

    // --- Multi-stem selection (restricted to same separation model group) ---
    const juce::StringArray& getSelectedStemIds() const { return selectedStemIds; }
    juce::String getSelectedStemId() const { return selectedStemIds.isEmpty() ? juce::String("guitar") : selectedStemIds[0]; }
    juce::String getSelectedModelGroup() const;
    void setSelectedStemIds(const juce::StringArray& stemIds);
    void toggleStemSelection(const juce::String& stemId);

    int getQualityOverlap() const { return qualityOverlap; }
    void setQualityOverlap(int overlap) { qualityOverlap = (overlap == 4 || overlap == 8) ? overlap : 2; }

    void triggerSeparation();
    void cancelSeparation();
    bool isSeparating() const { return runner.isRunning(); }

    void snapStartOffsetToPlayhead();
    void resetStartOffset();
    double getLastPlayheadSeconds() const { return lastPlayheadSeconds.load(std::memory_order_relaxed); }

    bool hasStemReady() const { return stemPlayer.hasAudioLoaded(); }
    juce::File getActiveStemWavFile() const { return activeStemWavFile; }
    const juce::Array<juce::File>& getActiveStemWavFiles() const { return activeStemWavFiles; }

    struct UIStatus
    {
        juce::String stage = "idle";
        int progress = 0;
        juce::String message = u8("Selecione o áudio e o instrumento.");
        juce::String engineLabel;
        bool isError = false;
    };

    const UIStatus& getUIStatus() const { return uiStatus; }

    // --- Model Manager (inspect / download / delete) ---
    struct ModelDownloadStatus
    {
        juce::String modelId;
        bool isDownloading = false;
        int progress = 0;
        juce::String message;
        bool isError = false;
    };

    bool isModelDownloaded(const ModelEntry& entry, int64_t* outSizeBytes = nullptr) const;
    void startModelDownload(const juce::String& modelId);
    void cancelModelDownload();
    bool isDownloadingModel() const { return modelDownloadRunner.isRunning(); }
    bool deleteModel(const juce::String& modelId);
    const ModelDownloadStatus& getModelDownloadStatus() const { return modelDownloadStatus; }

    std::function<void()> onStateChanged;
    std::function<void()> onModelsChanged;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void loadSeparatedStemFile(const juce::File& wavFile, const juce::String& engineLabel, bool fromCache);
    void notifyUI();
    void notifyModelsChanged();

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float>* gainDbParam = nullptr;
    std::atomic<float>* startOffsetSecParam = nullptr;
    std::atomic<float>* muteParam = nullptr;

    LogicProjectInfo currentProject;
    std::vector<LogicAudioFileInfo> projectAudioFiles;

    juce::String selectedAudioPath;
    juce::String lastSyncedRegionName;
    juce::String lastLogicRegionSignature;
    int64_t lastAutoRescanMs = 0;

    juce::StringArray selectedStemIds { "guitar" };
    int qualityOverlap = 2;
    juce::File activeStemWavFile;
    juce::Array<juce::File> activeStemWavFiles;

    UIStatus uiStatus;
    ModelDownloadStatus modelDownloadStatus;
    std::atomic<double> lastPlayheadSeconds { 0.0 };
    std::atomic<double> currentSampleRate { 44100.0 };

    SeparationRunner runner;
    SeparationRunner modelDownloadRunner;
    StemPlayer stemPlayer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StemSplitterAudioProcessor)
};

} // namespace stemsplitter

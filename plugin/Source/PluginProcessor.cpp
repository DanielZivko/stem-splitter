#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace stemsplitter
{

StemSplitterAudioProcessor::StemSplitterAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createParameterLayout())
{
    gainDbParam = apvts.getRawParameterValue("gainDb");
    startOffsetSecParam = apvts.getRawParameterValue("startOffsetSec");
    muteParam = apvts.getRawParameterValue("mute");

    refreshActiveProject();
}

StemSplitterAudioProcessor::~StemSplitterAudioProcessor()
{
    runner.cancel();
    modelDownloadRunner.cancel();
}

juce::AudioProcessorValueTreeState::ParameterLayout StemSplitterAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // JUCE 8 / Logic Pro strictly requires ParameterID version hints (>= 1)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("gainDb", 1),
        "Gain",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f),
        0.0f,
        "dB"));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("startOffsetSec", 1),
        "Start Offset",
        juce::NormalisableRange<float>(0.0f, 3600.0f, 0.001f),
        0.0f,
        "s"));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("mute", 1),
        "Mute",
        false));

    return { params.begin(), params.end() };
}

void StemSplitterAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate.store(sampleRate > 0.0 ? sampleRate : 44100.0, std::memory_order_relaxed);
    stemPlayer.prepareToPlay(sampleRate, samplesPerBlock);
}

void StemSplitterAudioProcessor::releaseResources()
{
    stemPlayer.releaseResources();
}

bool StemSplitterAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

void StemSplitterAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    midiMessages.clear();

    juce::Optional<juce::AudioPlayHead::PositionInfo> posInfo;
    if (auto* ph = getPlayHead())
        posInfo = ph->getPosition();

    if (posInfo.hasValue() && posInfo->getTimeInSeconds().hasValue())
        lastPlayheadSeconds.store(*posInfo->getTimeInSeconds(), std::memory_order_relaxed);

    const float gainDb = gainDbParam != nullptr ? gainDbParam->load(std::memory_order_relaxed) : 0.0f;
    const float linearGain = juce::Decibels::decibelsToGain(gainDb);
    const double startOffset = startOffsetSecParam != nullptr
                                   ? static_cast<double>(startOffsetSecParam->load(std::memory_order_relaxed))
                                   : 0.0;
    const bool muted = muteParam != nullptr && muteParam->load(std::memory_order_relaxed) >= 0.5f;

    stemPlayer.processBlock(buffer,
                            posInfo.hasValue() ? &(*posInfo) : nullptr,
                            linearGain,
                            startOffset,
                            muted);
}

juce::AudioProcessorEditor* StemSplitterAudioProcessor::createEditor()
{
    return new StemSplitterAudioProcessorEditor(*this);
}

void StemSplitterAudioProcessor::refreshActiveProject()
{
    currentProject = LogicProjectScanner::detectActiveProject();
    rescanProjectAudioFiles();
}

void StemSplitterAudioProcessor::setProjectRoot(const juce::File& projectRoot)
{
    if (!projectRoot.exists())
        return;

    currentProject.root = projectRoot;
    currentProject.isPackage = projectRoot.getFileExtension().equalsIgnoreCase(".logicx");
    currentProject.name = currentProject.isPackage ? projectRoot.getFileNameWithoutExtension() : projectRoot.getFileName();
    currentProject.lastModifiedMs = projectRoot.getLastModificationTime().toMilliseconds();
    rescanProjectAudioFiles();
}

void StemSplitterAudioProcessor::rescanProjectAudioFiles()
{
    projectAudioFiles = LogicProjectScanner::scanAudioFiles(currentProject.root);

    bool selectedStillPresent = false;
    for (const auto& f : projectAudioFiles)
    {
        if (f.file.getFullPathName() == selectedAudioPath)
        {
            selectedStillPresent = true;
            break;
        }
    }

    if (!selectedStillPresent)
    {
        if (!projectAudioFiles.empty())
            selectedAudioPath = projectAudioFiles.front().file.getFullPathName();
        else
            selectedAudioPath.clear();
    }

    notifyUI();
}

void StemSplitterAudioProcessor::setSelectedAudioPath(const juce::String& path, bool clearSyncedRegionBadge)
{
    selectedAudioPath = path;
    if (clearSyncedRegionBadge)
        lastSyncedRegionName.clear();
}

bool StemSplitterAudioProcessor::syncAudioSelectionFromLogic(void* ignoreNativeView, bool forceOnExternalClick)
{
    if (runner.isRunning())
        return false;

    auto sel = LogicProjectScanner::detectSelectedAudioRegion(projectAudioFiles, ignoreNativeView);
    if (!sel.hasRegion())
        return false;

    // If a region was detected in Logic but doesn't match our cached audio list yet
    // (e.g. newly recorded or bounced file), do a throttled rescan once and re-match.
    if (!sel.hasMatch() && currentProject.isValid())
    {
        const int64_t nowMs = juce::Time::currentTimeMillis();
        if (nowMs - lastAutoRescanMs > 3000)
        {
            lastAutoRescanMs = nowMs;
            projectAudioFiles = LogicProjectScanner::scanAudioFiles(currentProject.root);
            sel = LogicProjectScanner::detectSelectedAudioRegion(projectAudioFiles, ignoreNativeView);
        }
    }

    if (!sel.hasMatch())
        return false;

    const juce::String signature = sel.matchedAudioPath + "|" + sel.rawRegionName;
    if (!forceOnExternalClick && signature == lastLogicRegionSignature)
        return false;

    lastLogicRegionSignature = signature;

    const bool audioChanged = (selectedAudioPath != sel.matchedAudioPath);
    const bool badgeChanged = (lastSyncedRegionName != sel.rawRegionName);

    selectedAudioPath = sel.matchedAudioPath;
    lastSyncedRegionName = sel.rawRegionName;

    if (audioChanged || badgeChanged)
    {
        notifyUI();
        return audioChanged;
    }

    return false;
}

juce::String StemSplitterAudioProcessor::getSelectedModelGroup() const
{
    if (const auto* spec = findStemById(getSelectedStemId()))
        return spec->modelGroup;
    return "bs_roformer_sw";
}

void StemSplitterAudioProcessor::setSelectedStemIds(const juce::StringArray& stemIds)
{
    juce::StringArray cleaned;
    juce::String targetModelGroup;

    for (const auto& id : stemIds)
    {
        const auto* spec = findStemById(id);
        if (spec == nullptr)
            continue;
        if (targetModelGroup.isEmpty())
            targetModelGroup = spec->modelGroup;
        if (spec->modelGroup != targetModelGroup)
            continue;
        if (!cleaned.contains(spec->id))
            cleaned.add(spec->id);
    }

    if (cleaned.isEmpty())
        cleaned.add("guitar");

    // Preserve canonical catalog order for consistent display and caching
    juce::StringArray ordered;
    for (const auto& item : getStemCatalog())
        if (cleaned.contains(item.id))
            ordered.add(item.id);

    selectedStemIds = ordered.isEmpty() ? juce::StringArray { "guitar" } : ordered;
    notifyUI();
}

void StemSplitterAudioProcessor::toggleStemSelection(const juce::String& stemId)
{
    const auto* spec = findStemById(stemId);
    if (spec == nullptr)
        return;

    const auto currentGroup = getSelectedModelGroup();
    if (spec->modelGroup == currentGroup && isMultiSelectableModelGroup(currentGroup))
    {
        juce::StringArray next = selectedStemIds;
        if (next.contains(stemId))
        {
            if (next.size() > 1)
                next.removeString(stemId);
        }
        else
        {
            next.add(stemId);
        }
        setSelectedStemIds(next);
    }
    else
    {
        setSelectedStemIds({ stemId });
    }
}

void StemSplitterAudioProcessor::triggerSeparation()
{
    if (runner.isRunning())
        return;

    juce::File audioFile(selectedAudioPath);
    if (!audioFile.existsAsFile())
    {
        uiStatus = { "error", 0, u8("Nenhum arquivo de áudio válido selecionado."), {}, true };
        notifyUI();
        return;
    }

    if (selectedStemIds.isEmpty())
        selectedStemIds.add("guitar");

    const auto* spec = findStemById(selectedStemIds[0]);
    const auto engineName = spec != nullptr ? spec->engineLabel : juce::String("BS-RoFormer-SW");

    SeparationRequest req;
    req.audioFile = audioFile;
    req.stemIds = selectedStemIds;
    req.overlap = qualityOverlap;
    req.cacheDir = LogicProjectScanner::resolveCacheDirectory(currentProject.root);
    req.modelsDir = SeparationRunner::resolveModelsDirectory();

    const auto startMsg = (selectedStemIds.size() > 1)
                              ? ("Iniciando " + engineName + " (" + juce::String(selectedStemIds.size()) + " stems em 1 passada)...")
                              : ("Iniciando " + engineName + "...");

    uiStatus = { "init", 2, startMsg, engineName, false };
    notifyUI();

    runner.startSeparation(req, [this, engineName](const SeparationProgress& p)
    {
        uiStatus.stage = p.stage;
        uiStatus.progress = p.progress;
        uiStatus.message = p.message;
        if (p.engine.isNotEmpty())
            uiStatus.engineLabel = p.engine;
        else if (uiStatus.engineLabel.isEmpty())
            uiStatus.engineLabel = engineName;
        uiStatus.isError = (p.stage == "error");

        if ((p.stage == "done" || p.stage == "cached") && p.outputWav.isNotEmpty())
        {
            activeStemWavFiles.clear();
            for (const auto& w : p.outputWavs)
            {
                juce::File f(w);
                if (f.existsAsFile())
                    activeStemWavFiles.add(f);
            }
            if (activeStemWavFiles.isEmpty())
                activeStemWavFiles.add(juce::File(p.outputWav));

            loadSeparatedStemFile(juce::File(p.outputWav), uiStatus.engineLabel, p.cached);
        }
        else
        {
            notifyUI();
        }
    });
}

void StemSplitterAudioProcessor::cancelSeparation()
{
    if (runner.isRunning())
        runner.cancel();
}

void StemSplitterAudioProcessor::loadSeparatedStemFile(const juce::File& wavFile,
                                                       const juce::String& engineLabel,
                                                       bool fromCache)
{
    if (!wavFile.existsAsFile())
    {
        uiStatus = { "error", 0, u8("Arquivo WAV separado não encontrado no disco."), engineLabel, true };
        notifyUI();
        return;
    }

    activeStemWavFile = wavFile;
    if (activeStemWavFiles.isEmpty())
        activeStemWavFiles.add(wavFile);

    uiStatus = { "loading_wav", 99, u8("Carregando stem na memória..."), engineLabel, false };
    notifyUI();

    const int stemCount = std::max(1, selectedStemIds.size());
    stemPlayer.loadFileAsync(wavFile, [this, engineLabel, fromCache, stemCount](bool ok, const juce::String& info)
    {
        if (ok)
        {
            const auto dur = LogicProjectScanner::formatDuration(stemPlayer.getLoadedDurationSeconds());
            const auto prefix = fromCache ? u8("Cache • ") : u8("Pronto • ");
            const auto countSuffix = (stemCount > 1)
                                         ? (u8(" • ") + juce::String(stemCount) + " stems")
                                         : juce::String();
            uiStatus = { "ready", 100, prefix + info + countSuffix + " (" + dur + ")", engineLabel, false };
        }
        else
        {
            uiStatus = { "error", 0, info, engineLabel, true };
        }
        notifyUI();
    });
}

void StemSplitterAudioProcessor::snapStartOffsetToPlayhead()
{
    const double playheadSec = std::max(0.0, lastPlayheadSeconds.load(std::memory_order_relaxed));
    if (auto* param = apvts.getParameter("startOffsetSec"))
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(playheadSec)));
    notifyUI();
}

void StemSplitterAudioProcessor::resetStartOffset()
{
    if (auto* param = apvts.getParameter("startOffsetSec"))
        param->setValueNotifyingHost(param->convertTo0to1(0.0f));
    notifyUI();
}

void StemSplitterAudioProcessor::notifyUI()
{
    if (onStateChanged)
        onStateChanged();
}

void StemSplitterAudioProcessor::notifyModelsChanged()
{
    if (onModelsChanged)
        onModelsChanged();
    notifyUI();
}

bool StemSplitterAudioProcessor::isModelDownloaded(const ModelEntry& entry, int64_t* outSizeBytes) const
{
    const auto modelsDir = SeparationRunner::resolveModelsDirectory();
    const auto ckpt = modelsDir.getChildFile(entry.ckptRelPath);
    const bool exists = ckpt.existsAsFile() && ckpt.getSize() > 0;
    if (outSizeBytes != nullptr)
    {
        if (exists)
        {
            int64_t total = ckpt.getSize();
            const auto yaml = modelsDir.getChildFile(entry.yamlRelPath);
            if (yaml.existsAsFile())
                total += yaml.getSize();
            *outSizeBytes = total;
        }
        else
        {
            *outSizeBytes = 0;
        }
    }
    return exists;
}

void StemSplitterAudioProcessor::startModelDownload(const juce::String& modelId)
{
    if (modelDownloadRunner.isRunning())
        return;

    const auto* entry = findModelById(modelId);
    if (entry == nullptr)
        return;

    SeparationRequest req;
    req.downloadModelId = modelId;
    req.modelsDir = SeparationRunner::resolveModelsDirectory();

    modelDownloadStatus = { modelId, true, 1, "Preparando download de " + entry->name + "...", false };
    notifyModelsChanged();

    modelDownloadRunner.startSeparation(req, [this, modelId](const SeparationProgress& p)
    {
        modelDownloadStatus.modelId = modelId;
        modelDownloadStatus.progress = p.progress;
        modelDownloadStatus.message = p.message;
        modelDownloadStatus.isError = (p.stage == "error");

        if (p.stage == "done" || p.stage == "error" || p.stage == "cancelled")
        {
            modelDownloadStatus.isDownloading = false;
            if (p.stage == "done" || p.stage == "cancelled")
                modelDownloadStatus.modelId.clear();
        }
        else
        {
            modelDownloadStatus.isDownloading = true;
        }

        notifyModelsChanged();
    });
}

void StemSplitterAudioProcessor::cancelModelDownload()
{
    if (modelDownloadRunner.isRunning())
        modelDownloadRunner.cancel();
}

bool StemSplitterAudioProcessor::deleteModel(const juce::String& modelId)
{
    if (modelDownloadRunner.isRunning() && modelDownloadStatus.modelId == modelId)
        return false;
    if (runner.isRunning() && getSelectedModelGroup() == modelId)
        return false;

    const auto* entry = findModelById(modelId);
    if (entry == nullptr)
        return false;

    const auto modelsDir = SeparationRunner::resolveModelsDirectory();
    const auto ckpt = modelsDir.getChildFile(entry->ckptRelPath);
    const auto yaml = modelsDir.getChildFile(entry->yamlRelPath);

    bool deleted = false;
    if (ckpt.existsAsFile())
        deleted = ckpt.deleteFile() || deleted;
    if (yaml.existsAsFile())
        deleted = yaml.deleteFile() || deleted;

    // Clean any leftover partial download files for this checkpoint
    juce::Array<juce::File> partials;
    ckpt.getParentDirectory().findChildFiles(partials, juce::File::findFiles, false, ckpt.getFileName() + ".part.*");
    for (const auto& part : partials)
        part.deleteFile();

    if (modelDownloadStatus.modelId == modelId && modelDownloadStatus.isError)
        modelDownloadStatus = {};

    notifyModelsChanged();
    return deleted;
}

void StemSplitterAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("projectRoot", currentProject.root.getFullPathName(), nullptr);
    state.setProperty("selectedAudioPath", selectedAudioPath, nullptr);
    state.setProperty("selectedStemId", getSelectedStemId(), nullptr);
    state.setProperty("selectedStemIds", selectedStemIds.joinIntoString(","), nullptr);
    state.setProperty("qualityOverlap", qualityOverlap, nullptr);
    state.setProperty("activeStemWavPath", activeStemWavFile.getFullPathName(), nullptr);

    juce::StringArray wavPathStrings;
    for (const auto& f : activeStemWavFiles)
        wavPathStrings.add(f.getFullPathName());
    state.setProperty("activeStemWavPaths", wavPathStrings.joinIntoString("\n"), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void StemSplitterAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (xml->hasTagName(apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml(*xml);
            apvts.replaceState(tree);

            const auto savedProj = tree.getProperty("projectRoot").toString();
            if (savedProj.isNotEmpty() && juce::File(savedProj).exists())
                setProjectRoot(juce::File(savedProj));

            const auto savedAudio = tree.getProperty("selectedAudioPath").toString();
            if (savedAudio.isNotEmpty())
                selectedAudioPath = savedAudio;

            const auto savedStemsStr = tree.getProperty("selectedStemIds").toString();
            if (savedStemsStr.isNotEmpty())
            {
                juce::StringArray parsed;
                parsed.addTokens(savedStemsStr, ",", "");
                setSelectedStemIds(parsed);
            }
            else
            {
                const auto savedStem = tree.getProperty("selectedStemId").toString();
                if (savedStem.isNotEmpty() && findStemById(savedStem) != nullptr)
                    setSelectedStemIds({ savedStem });
            }

            const int savedOverlap = static_cast<int>(tree.getProperty("qualityOverlap", 2));
            setQualityOverlap(savedOverlap);

            activeStemWavFiles.clear();
            const auto savedWavsStr = tree.getProperty("activeStemWavPaths").toString();
            if (savedWavsStr.isNotEmpty())
            {
                juce::StringArray paths;
                paths.addLines(savedWavsStr);
                for (const auto& p : paths)
                {
                    juce::File f(p.trim());
                    if (f.existsAsFile())
                        activeStemWavFiles.add(f);
                }
            }

            const auto savedWav = tree.getProperty("activeStemWavPath").toString();
            if (savedWav.isNotEmpty())
            {
                juce::File wavFile(savedWav);
                if (wavFile.existsAsFile())
                {
                    const auto* spec = findStemById(getSelectedStemId());
                    loadSeparatedStemFile(wavFile, spec != nullptr ? spec->engineLabel : juce::String(), true);
                }
            }
            notifyUI();
        }
    }
}

} // namespace stemsplitter

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new stemsplitter::StemSplitterAudioProcessor();
}

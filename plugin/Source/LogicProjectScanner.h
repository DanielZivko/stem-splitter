#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <functional>
#include <vector>

namespace stemsplitter
{

struct LogicProjectInfo
{
    juce::String name;
    juce::File root;       // Either .logicx package or project folder
    bool isPackage = false;
    int64_t lastModifiedMs = 0;

    bool isValid() const { return root.exists(); }
};

struct LogicAudioFileInfo
{
    juce::String displayName;
    juce::String subLocation; // e.g. "Audio Files", "Bounces"
    juce::File file;
    double durationSeconds = 0.0;
    double sampleRate = 0.0;
    int numChannels = 0;
    int64_t lastModifiedMs = 0;
};

struct LogicSelectionInfo
{
    juce::String rawRegionName;     // Raw selected region / item name seen in Logic Pro
    juce::String matchedAudioPath;  // Full path of matched file from projectAudioFiles (empty if unmatched)
    juce::String source;            // e.g. "tracks", "inspector", "browser", "focus"

    bool hasRegion() const { return rawRegionName.isNotEmpty(); }
    bool hasMatch() const { return matchedAudioPath.isNotEmpty(); }
};

class LogicProjectScanner
{
public:
    /** Detects the currently active Logic Pro project (in-process NSWindow inspection + recent projects fallback). */
    static LogicProjectInfo detectActiveProject();

    /** Lists recently modified .logicx projects found on disk via Spotlight / Logic preferences. */
    static std::vector<LogicProjectInfo> findRecentProjects(int maxCount = 15);

    /** Scans Audio Files / Bounces inside a Logic Package (.logicx) or Folder project. */
    static std::vector<LogicAudioFileInfo> scanAudioFiles(const juce::File& projectRoot);

    /**
     * Inspects the currently selected audio region in Logic Pro (via in-process NSAccessibility
     * with safe out-of-process AX fallback when already trusted) and matches it against projectFiles.
     * `ignoreNativeView` should be the editor peer's native NSView* so the plugin ignores its own window.
     */
    static LogicSelectionInfo detectSelectedAudioRegion(const std::vector<LogicAudioFileInfo>& projectFiles,
                                                        void* ignoreNativeView = nullptr);

    /**
     * Installs a lightweight in-process NSEvent monitor (when hosted inside Logic Pro) that invokes
     * `onExternalClick` when the user releases a left-click in another Logic Pro window (e.g. Tracks).
     * Returns an opaque handle to be freed via removeLogicClickMonitor().
     */
    static void* installLogicClickMonitor(void* ignoreNativeView, std::function<void()> onExternalClick);
    static void removeLogicClickMonitor(void* handle);

    /** Resolves the shared stem cache directory for a given Logic project (with safe global fallback). */
    static juce::File resolveCacheDirectory(const juce::File& projectRoot);

    /** Formats duration in mm:ss for concise UI display. */
    static juce::String formatDuration(double seconds);
};

} // namespace stemsplitter

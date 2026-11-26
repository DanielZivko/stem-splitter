#pragma once

#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <atomic>

namespace stemsplitter
{

class MinimalDarkLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MinimalDarkLookAndFeel();

    void drawComboBox(juce::Graphics&, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox&) override;

    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle, juce::Slider&) override;

    void drawPopupMenuBackground(juce::Graphics&, int width, int height) override;

    void drawCallOutBoxBackground(juce::CallOutBox&, juce::Graphics&,
                                  const juce::Path& path, juce::Image& cachedImage) override;
};

class StemSelectorButton : public juce::Component,
                           public juce::SettableTooltipClient
{
public:
    explicit StemSelectorButton(std::function<void()> onClickCb);

    void setDisplayText(const juce::String& text, int selectedCount);
    void paint(juce::Graphics& g) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseEnter(const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override { hovered = false; repaint(); }

private:
    std::function<void()> onClick;
    juce::String displayText;
    int badgeCount = 1;
    bool hovered = false;
};

class DraggableWavPill : public juce::Component,
                         public juce::SettableTooltipClient
{
public:
    DraggableWavPill(std::function<juce::File()> combinedFileProvider,
                     std::function<juce::Array<juce::File>()> individualFilesProvider);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseEnter(const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override { hovered = false; repaint(); }

private:
    void showContextMenu();

    std::function<juce::File()> getCombinedFile;
    std::function<juce::Array<juce::File>()> getIndividualFiles;
    bool dragIndividualMode = false;
    bool hovered = false;
    bool dragStarted = false;
};

class StemSplitterAudioProcessorEditor : public juce::AudioProcessorEditor,
                                         private juce::Timer
{
public:
    explicit StemSplitterAudioProcessorEditor(StemSplitterAudioProcessor&);
    ~StemSplitterAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void parentHierarchyChanged() override;

private:
    void timerCallback() override;
    void syncFromProcessor();
    void rebuildAudioCombo();
    void updateStemSelectorDisplay();
    void updateEngineSubtitle();
    void showStemPickerCallout();
    void showModelManagerCallout();
    void showProjectMenu();
    void openProjectFolderChooser();
    void ensureLogicClickMonitorInstalled();
    void* getNativeViewHandle() const;

    StemSplitterAudioProcessor& processor;
    MinimalDarkLookAndFeel lookAndFeel;

    // Header
    juce::Label titleLabel;
    juce::Label projectLabel;
    juce::TextButton modelsButton { "Modelos" };
    juce::TextButton refreshButton { "Atualizar" };
    juce::TextButton projectButton { "Projeto..." };

    // Audio selector
    juce::Label audioHeaderLabel;
    juce::ComboBox audioCombo;

    // Multi-stem + Quality selectors
    juce::Label stemHeaderLabel;
    StemSelectorButton stemSelectorButton;
    juce::Label qualityHeaderLabel;
    juce::ComboBox qualityCombo;

    // Subtle engine badge
    juce::Label engineLabel;

    // Primary CTA + progress
    juce::TextButton separateButton { "Separar Stem" };
    juce::Label statusLabel;
    double progressValue = 0.0;

    // Compact footer: Sync offset + Gain + Drag WAV
    juce::Label offsetLabel;
    juce::TextButton snapOffsetButton { "Marcar Playhead" };
    juce::TextButton resetOffsetButton { "0:00" };

    juce::Label gainTitleLabel;
    juce::Slider gainSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;

    DraggableWavPill dragWavPill;

    std::unique_ptr<juce::FileChooser> fileChooser;
    juce::Component::SafePointer<juce::CallOutBox> activeStemCallout;
    juce::Component::SafePointer<juce::CallOutBox> activeModelsCallout;
    void* logicClickMonitorHandle = nullptr;
    std::atomic<int> pendingExternalClickTicks { 0 };
    int passivePollCounter = 0;
    bool suppressCallbacks = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StemSplitterAudioProcessorEditor)
};

} // namespace stemsplitter

#include "PluginEditor.h"

namespace stemsplitter
{

namespace Colors
{
    static const juce::Colour bg          { 0xff1b1c20 };
    static const juce::Colour surface     { 0xff25272d };
    static const juce::Colour surfaceHover{ 0xff2e313a };
    static const juce::Colour border      { 0xff363944 };
    static const juce::Colour textPrimary { 0xffeceef2 };
    static const juce::Colour textMuted   { 0xff8d93a3 };
    static const juce::Colour accent      { 0xff3b82f6 };
    static const juce::Colour accentDown  { 0xff2563eb };
    static const juce::Colour danger      { 0xffdc2626 };
    static const juce::Colour readyGreen  { 0xff22c55e };
}

MinimalDarkLookAndFeel::MinimalDarkLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, Colors::bg);
    setColour(juce::Label::textColourId, Colors::textPrimary);
    setColour(juce::ComboBox::backgroundColourId, Colors::surface);
    setColour(juce::ComboBox::textColourId, Colors::textPrimary);
    setColour(juce::ComboBox::outlineColourId, Colors::border);
    setColour(juce::ComboBox::arrowColourId, Colors::textMuted);
    setColour(juce::PopupMenu::backgroundColourId, Colors::surface);
    setColour(juce::PopupMenu::textColourId, Colors::textPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Colors::accent);
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour(juce::PopupMenu::headerTextColourId, Colors::textMuted);
    setColour(juce::TextButton::buttonColourId, Colors::surface);
    setColour(juce::TextButton::textColourOffId, Colors::textPrimary);
    setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    setColour(juce::ScrollBar::thumbColourId, Colors::border.brighter(0.25f));
    setColour(juce::ScrollBar::trackColourId, Colors::bg);
}

void MinimalDarkLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                          int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
    g.setColour(box.isMouseOver() ? Colors::surfaceHover : Colors::surface);
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(Colors::border);
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

    // Subtle chevron
    juce::Path p;
    const float cx = static_cast<float>(width) - 14.0f;
    const float cy = static_cast<float>(height) * 0.5f;
    p.startNewSubPath(cx - 4.0f, cy - 2.0f);
    p.lineTo(cx, cy + 2.5f);
    p.lineTo(cx + 4.0f, cy - 2.0f);
    g.setColour(Colors::textMuted);
    g.strokePath(p, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void MinimalDarkLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                  const juce::Colour& backgroundColour,
                                                  bool shouldDrawButtonAsHighlighted,
                                                  bool shouldDrawButtonAsDown)
{
    auto col = backgroundColour;
    if (!button.isEnabled())
        col = col.withAlpha(0.45f);
    else if (shouldDrawButtonAsDown)
        col = col.darker(0.15f);
    else if (shouldDrawButtonAsHighlighted)
        col = col.brighter(0.08f);

    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(col);
    g.fillRoundedRectangle(bounds, 6.0f);

    if (backgroundColour == Colors::surface)
    {
        g.setColour(Colors::border);
        g.drawRoundedRectangle(bounds, 6.0f, 1.0f);
    }
}

void MinimalDarkLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float, float,
                                              juce::Slider::SliderStyle, juce::Slider&)
{
    const float trackH = 4.0f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const juce::Rectangle<float> track(static_cast<float>(x), cy - trackH * 0.5f, static_cast<float>(width), trackH);

    g.setColour(Colors::border);
    g.fillRoundedRectangle(track, 2.0f);

    const float fillW = juce::jlimit(0.0f, static_cast<float>(width), sliderPos - static_cast<float>(x));
    g.setColour(Colors::accent);
    g.fillRoundedRectangle(track.withWidth(fillW), 2.0f);

    const float thumbR = 6.0f;
    g.setColour(Colors::textPrimary);
    g.fillEllipse(sliderPos - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f);
}

void MinimalDarkLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.fillAll(Colors::surface);
    g.setColour(Colors::border);
    g.drawRect(0, 0, width, height, 1);
}

void MinimalDarkLookAndFeel::drawCallOutBoxBackground(juce::CallOutBox& box, juce::Graphics& g,
                                                      const juce::Path& path, juce::Image& cachedImage)
{
    if (cachedImage.isNull())
    {
        cachedImage = { juce::Image::ARGB, box.getWidth(), box.getHeight(), true };
        juce::Graphics g2(cachedImage);
        juce::DropShadow(juce::Colours::black.withAlpha(0.55f), 10, { 0, 3 }).drawForPath(g2, path);
    }

    g.setColour(juce::Colours::black);
    g.drawImageAt(cachedImage, 0, 0);

    g.setColour(Colors::bg);
    g.fillPath(path);

    g.setColour(Colors::border.brighter(0.15f));
    g.strokePath(path, juce::PathStrokeType(1.2f));
}

// ==============================================================================

StemSelectorButton::StemSelectorButton(std::function<void()> onClickCb)
    : onClick(std::move(onClickCb))
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void StemSelectorButton::setDisplayText(const juce::String& text, int selectedCount)
{
    displayText = text;
    badgeCount = std::max(1, selectedCount);
    repaint();
}

void StemSelectorButton::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    const bool enabled = isEnabled();

    auto bgCol = hovered && enabled ? Colors::surfaceHover : Colors::surface;
    if (!enabled)
        bgCol = bgCol.withAlpha(0.45f);

    g.setColour(bgCol);
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(enabled ? Colors::border : Colors::border.withAlpha(0.45f));
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

    // Chevron on the right
    const float cx = static_cast<float>(getWidth()) - 14.0f;
    const float cy = static_cast<float>(getHeight()) * 0.5f;
    juce::Path chevron;
    chevron.startNewSubPath(cx - 4.0f, cy - 2.0f);
    chevron.lineTo(cx, cy + 2.5f);
    chevron.lineTo(cx + 4.0f, cy - 2.0f);
    g.setColour(enabled ? Colors::textMuted : Colors::textMuted.withAlpha(0.4f));
    g.strokePath(chevron, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    int rightLimit = getWidth() - 26;

    // Multi-select count pill when > 1 stem selected
    if (badgeCount > 1)
    {
        const juce::String badgeStr = juce::String(badgeCount);
        const int pillW = 20;
        const int pillH = 16;
        const juce::Rectangle<float> pill(static_cast<float>(rightLimit - pillW - 2),
                                          (static_cast<float>(getHeight()) - static_cast<float>(pillH)) * 0.5f,
                                          static_cast<float>(pillW),
                                          static_cast<float>(pillH));
        g.setColour(enabled ? Colors::accent : Colors::accent.withAlpha(0.4f));
        g.fillRoundedRectangle(pill, 8.0f);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText(badgeStr, pill.toNearestInt(), juce::Justification::centred, false);
        rightLimit = static_cast<int>(pill.getX()) - 6;
    }

    g.setColour(enabled ? Colors::textPrimary : Colors::textMuted.withAlpha(0.55f));
    g.setFont(juce::FontOptions(13.0f, juce::Font::plain));
    g.drawFittedText(displayText, 10, 0, std::max(10, rightLimit - 10), getHeight(),
                     juce::Justification::centredLeft, 1);
}

void StemSelectorButton::mouseUp(const juce::MouseEvent& e)
{
    if (isEnabled() && e.mouseWasClicked() && getLocalBounds().contains(e.getPosition()))
    {
        if (onClick)
            onClick();
    }
}

// ==============================================================================
// Multi-select Stem Picker Popover (CallOutBox content)
// ==============================================================================

namespace
{

class StemPickerListContent : public juce::Component
{
public:
    struct Row
    {
        bool isHeader = false;
        juce::String groupTitle;
        juce::String modelGroup;
        bool isMultiGroup = false;
        int catalogIndex = -1;
    };

    StemPickerListContent(StemSplitterAudioProcessor& proc,
                          std::function<void()> onSelectionChangedCb,
                          std::function<void()> onRequestCloseCb)
        : processor(proc),
          onSelectionChanged(std::move(onSelectionChangedCb)),
          onRequestClose(std::move(onRequestCloseCb))
    {
        const auto& catalog = getStemCatalog();
        juce::String lastGroup;
        for (size_t i = 0; i < catalog.size(); ++i)
        {
            const auto& item = catalog[i];
            if (item.group != lastGroup)
            {
                Row hdr;
                hdr.isHeader = true;
                hdr.groupTitle = item.group;
                hdr.modelGroup = item.modelGroup;
                hdr.isMultiGroup = isMultiSelectableModelGroup(item.modelGroup);
                rows.push_back(std::move(hdr));
                lastGroup = item.group;
            }
            Row r;
            r.isHeader = false;
            r.modelGroup = item.modelGroup;
            r.isMultiGroup = isMultiSelectableModelGroup(item.modelGroup);
            r.catalogIndex = static_cast<int>(i);
            rows.push_back(std::move(r));
        }

        int totalH = 6;
        for (const auto& r : rows)
            totalH += r.isHeader ? kHeaderH : kItemH;
        totalH += 6;
        setSize(336, totalH);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(Colors::bg);

        const auto& catalog = getStemCatalog();
        const auto& selectedIds = processor.getSelectedStemIds();
        const auto activeModelGroup = processor.getSelectedModelGroup();

        int y = 6;
        for (size_t rowIdx = 0; rowIdx < rows.size(); ++rowIdx)
        {
            const auto& r = rows[rowIdx];
            const int h = r.isHeader ? kHeaderH : kItemH;
            const juce::Rectangle<int> rowBounds(0, y, getWidth(), h);

            if (r.isHeader)
            {
                if (rowIdx > 0)
                {
                    g.setColour(Colors::border.withAlpha(0.55f));
                    g.drawHorizontalLine(y + 1, 10.0f, static_cast<float>(getWidth() - 10));
                }

                const bool isActiveGroup = (r.modelGroup == activeModelGroup);
                g.setColour(isActiveGroup ? Colors::textPrimary.withAlpha(0.92f) : Colors::textMuted);
                g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
                g.drawText(r.groupTitle.toUpperCase(),
                           12, y + 6, getWidth() - 104, h - 6,
                           juce::Justification::centredLeft, true);

                // Subtle hint badge on right ("multi-seleção" vs "1 por vez")
                const auto tagText = r.isMultiGroup ? u8("multi-seleção") : u8("1 por vez");
                const juce::Rectangle<float> tagRect(static_cast<float>(getWidth() - 88),
                                                     static_cast<float>(y + 7),
                                                     78.0f, 15.0f);
                if (r.isMultiGroup)
                {
                    g.setColour(Colors::accent.withAlpha(isActiveGroup ? 0.28f : 0.14f));
                    g.fillRoundedRectangle(tagRect, 4.0f);
                    g.setColour(isActiveGroup ? Colors::accent.brighter(0.35f) : Colors::accent.withAlpha(0.8f));
                }
                else
                {
                    g.setColour(Colors::surface);
                    g.fillRoundedRectangle(tagRect, 4.0f);
                    g.setColour(Colors::textMuted.withAlpha(0.8f));
                }
                g.setFont(juce::FontOptions(9.5f, juce::Font::plain));
                g.drawText(tagText, tagRect.toNearestInt(), juce::Justification::centred, false);
            }
            else
            {
                const auto& item = catalog[static_cast<size_t>(r.catalogIndex)];
                const bool isSelected = selectedIds.contains(item.id);
                const bool inActiveGroup = (item.modelGroup == activeModelGroup);
                const bool isHovered = (static_cast<int>(rowIdx) == hoveredRow);

                const auto inner = rowBounds.reduced(6, 1).toFloat();
                if (isHovered)
                {
                    g.setColour(Colors::surfaceHover);
                    g.fillRoundedRectangle(inner, 5.0f);
                }
                else if (isSelected)
                {
                    g.setColour(Colors::accent.withAlpha(0.14f));
                    g.fillRoundedRectangle(inner, 5.0f);
                }

                // Draw checkbox (for multi-select groups) or radio circle (for single-stem models)
                const float boxSize = 14.0f;
                const float bx = 14.0f;
                const float by = static_cast<float>(y) + (static_cast<float>(h) - boxSize) * 0.5f;
                const juce::Rectangle<float> indRect(bx, by, boxSize, boxSize);

                if (r.isMultiGroup)
                {
                    if (isSelected)
                    {
                        g.setColour(Colors::accent);
                        g.fillRoundedRectangle(indRect, 3.5f);

                        juce::Path check;
                        check.startNewSubPath(bx + 3.2f, by + 7.2f);
                        check.lineTo(bx + 6.0f, by + 10.2f);
                        check.lineTo(bx + 11.0f, by + 4.0f);
                        g.setColour(juce::Colours::white);
                        g.strokePath(check, juce::PathStrokeType(1.8f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
                    }
                    else
                    {
                        g.setColour(inActiveGroup ? Colors::border.brighter(0.35f) : Colors::border);
                        g.drawRoundedRectangle(indRect, 3.5f, 1.2f);
                    }
                }
                else
                {
                    g.setColour(isSelected ? Colors::accent : Colors::border.brighter(0.15f));
                    g.drawEllipse(indRect, 1.3f);
                    if (isSelected)
                    {
                        g.setColour(Colors::accent);
                        g.fillEllipse(indRect.reduced(3.5f));
                    }
                }

                const auto textCol = isSelected
                                         ? juce::Colours::white
                                         : (inActiveGroup ? Colors::textPrimary : Colors::textPrimary.withAlpha(0.68f));
                g.setColour(textCol);
                g.setFont(juce::FontOptions(12.5f, isSelected ? juce::Font::bold : juce::Font::plain));
                g.drawText(item.label, 36, y, getWidth() - 48, h, juce::Justification::centredLeft, true);
            }

            y += h;
        }
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        const int nextHover = hitTestRow(e.y);
        if (nextHover != hoveredRow)
        {
            hoveredRow = nextHover;
            repaint();
        }
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        if (hoveredRow != -1)
        {
            hoveredRow = -1;
            repaint();
        }
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (!e.mouseWasClicked())
            return;

        const int rowIdx = hitTestRow(e.y);
        if (rowIdx < 0 || rowIdx >= static_cast<int>(rows.size()))
            return;

        const auto& r = rows[static_cast<size_t>(rowIdx)];
        if (r.isHeader || r.catalogIndex < 0)
            return;

        const auto& item = getStemCatalog()[static_cast<size_t>(r.catalogIndex)];
        processor.toggleStemSelection(item.id);
        repaint();

        if (onSelectionChanged)
            onSelectionChanged();

        // Single-stem models close immediately; multi-stem groups stay open so user can check multiple items!
        if (!r.isMultiGroup && onRequestClose)
            onRequestClose();
    }

private:
    int hitTestRow(int py) const
    {
        int y = 6;
        for (size_t i = 0; i < rows.size(); ++i)
        {
            const int h = rows[i].isHeader ? kHeaderH : kItemH;
            if (py >= y && py < y + h)
                return rows[i].isHeader ? -1 : static_cast<int>(i);
            y += h;
        }
        return -1;
    }

    static constexpr int kHeaderH = 26;
    static constexpr int kItemH = 27;

    StemSplitterAudioProcessor& processor;
    std::function<void()> onSelectionChanged;
    std::function<void()> onRequestClose;
    std::vector<Row> rows;
    int hoveredRow = -1;
};

class StemPickerPanel : public juce::Component
{
public:
    StemPickerPanel(StemSplitterAudioProcessor& proc,
                    std::function<void()> onSelectionChangedCb)
        : processor(proc),
          onSelectionChanged(std::move(onSelectionChangedCb))
    {
        headerLabel.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        headerLabel.setColour(juce::Label::textColourId, Colors::textPrimary);
        addAndMakeVisible(headerLabel);

        doneButton.setButtonText("OK");
        doneButton.setColour(juce::TextButton::buttonColourId, Colors::accent);
        doneButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        doneButton.onClick = [this]() { dismissCallout(); };
        addAndMakeVisible(doneButton);

        listContent = std::make_unique<StemPickerListContent>(
            processor,
            [this]()
            {
                updateHeaderText();
                if (onSelectionChanged)
                    onSelectionChanged();
            },
            [this]()
            {
                dismissCallout();
            });

        viewport.setViewedComponent(listContent.get(), false);
        viewport.setScrollBarsShown(true, false);
        addAndMakeVisible(viewport);

        updateHeaderText();
        setSize(356, 396);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(Colors::bg);
        g.setColour(Colors::surface);
        g.fillRect(0, 0, getWidth(), 36);
        g.setColour(Colors::border);
        g.drawHorizontalLine(36, 0.0f, static_cast<float>(getWidth()));
    }

    void resized() override
    {
        doneButton.setBounds(getWidth() - 48, 7, 40, 22);
        headerLabel.setBounds(10, 6, doneButton.getX() - 16, 24);
        viewport.setBounds(0, 37, getWidth(), getHeight() - 37);
        if (listContent != nullptr)
            listContent->setSize(viewport.getMaximumVisibleWidth(), listContent->getHeight());
    }

private:
    void updateHeaderText()
    {
        const auto& ids = processor.getSelectedStemIds();
        const auto* spec = findStemById(processor.getSelectedStemId());
        const auto engine = spec != nullptr ? spec->engineLabel : juce::String();
        const auto countStr = (ids.size() == 1)
                                  ? juce::String("1 stem")
                                  : (juce::String(ids.size()) + " stems");
        headerLabel.setText(countStr + u8(" • ") + engine, juce::dontSendNotification);
    }

    void dismissCallout()
    {
        if (auto* box = findParentComponentOfClass<juce::CallOutBox>())
            box->dismiss();
    }

    StemSplitterAudioProcessor& processor;
    std::function<void()> onSelectionChanged;
    juce::Label headerLabel;
    juce::TextButton doneButton;
    juce::Viewport viewport;
    std::unique_ptr<StemPickerListContent> listContent;
};

// ==============================================================================
// Models Manager Popover (CallOutBox content)
// ==============================================================================

enum class ModelFilterMode
{
    all = 0,
    downloaded = 1,
    notDownloaded = 2
};

class ModelManagerListContent : public juce::Component
{
public:
    struct Row
    {
        bool isHeader = false;
        juce::String categoryTitle;
        int modelIndex = -1;
        bool downloaded = false;
        int64_t sizeBytes = 0;
    };

    ModelManagerListContent(StemSplitterAudioProcessor& proc,
                            std::function<void()> onListMutatedCb)
        : processor(proc),
          onListMutated(std::move(onListMutatedCb))
    {
        rebuildRows(ModelFilterMode::all);
    }

    void rebuildRows(ModelFilterMode filter)
    {
        currentFilter = filter;
        rows.clear();

        const auto& catalog = getModelCatalog();
        struct ItemSnapshot
        {
            int index = -1;
            bool downloaded = false;
            int64_t sizeBytes = 0;
        };

        std::vector<ItemSnapshot> matching;
        matching.reserve(catalog.size());

        const auto dlStatus = processor.getModelDownloadStatus();
        for (size_t i = 0; i < catalog.size(); ++i)
        {
            int64_t sz = 0;
            const bool isDl = processor.isModelDownloaded(catalog[i], &sz);
            const bool isActiveDownload = dlStatus.isDownloading && dlStatus.modelId == catalog[i].id;

            if (filter == ModelFilterMode::downloaded && !isDl)
                continue;
            if (filter == ModelFilterMode::notDownloaded && isDl && !isActiveDownload)
                continue;

            matching.push_back({ static_cast<int>(i), isDl, sz });
        }

        juce::String lastCategory;
        for (const auto& item : matching)
        {
            const auto& m = catalog[static_cast<size_t>(item.index)];
            if (m.category != lastCategory)
            {
                Row hdr;
                hdr.isHeader = true;
                hdr.categoryTitle = m.category;
                rows.push_back(std::move(hdr));
                lastCategory = m.category;
            }
            Row r;
            r.isHeader = false;
            r.modelIndex = item.index;
            r.downloaded = item.downloaded;
            r.sizeBytes = item.sizeBytes;
            rows.push_back(std::move(r));
        }

        int totalH = 6;
        if (rows.empty())
        {
            totalH = 80;
        }
        else
        {
            for (const auto& r : rows)
                totalH += r.isHeader ? kHeaderH : kItemH;
            totalH += 8;
        }

        setSize(std::max(380, getWidth()), totalH);
        repaint();
    }

    void checkConfirmTimeout()
    {
        if (confirmDeleteModelId.isNotEmpty()
            && juce::Time::currentTimeMillis() > confirmDeleteExpireMs)
        {
            confirmDeleteModelId.clear();
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(Colors::bg);

        if (rows.empty())
        {
            g.setColour(Colors::textMuted);
            g.setFont(juce::FontOptions(12.5f, juce::Font::plain));
            const auto emptyMsg = (currentFilter == ModelFilterMode::downloaded)
                                      ? u8("Nenhum modelo baixado ainda.")
                                      : u8("Todos os modelos já foram baixados!");
            g.drawText(emptyMsg, getLocalBounds(), juce::Justification::centred);
            return;
        }

        const auto& catalog = getModelCatalog();
        const auto dlStatus = processor.getModelDownloadStatus();
        const bool anyDownloading = dlStatus.isDownloading;

        int y = 6;
        for (size_t i = 0; i < rows.size(); ++i)
        {
            const auto& r = rows[i];
            const int h = r.isHeader ? kHeaderH : kItemH;
            const juce::Rectangle<int> rowBounds(0, y, getWidth(), h);

            if (r.isHeader)
            {
                if (i > 0)
                {
                    g.setColour(Colors::border.withAlpha(0.55f));
                    g.drawHorizontalLine(y + 1, 10.0f, static_cast<float>(getWidth() - 10));
                }
                g.setColour(Colors::textMuted);
                g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
                g.drawText(r.categoryTitle.toUpperCase(),
                           12, y + 6, getWidth() - 24, h - 6,
                           juce::Justification::centredLeft, true);
            }
            else
            {
                const auto& m = catalog[static_cast<size_t>(r.modelIndex)];
                const bool isThisDownloading = anyDownloading && (dlStatus.modelId == m.id);
                const bool isThisError = !anyDownloading && dlStatus.isError && (dlStatus.modelId == m.id);
                const bool isHovered = (static_cast<int>(i) == hoveredRow);

                const auto inner = rowBounds.reduced(6, 2).toFloat();
                if (isThisDownloading)
                {
                    g.setColour(Colors::accent.withAlpha(0.10f));
                    g.fillRoundedRectangle(inner, 6.0f);
                }
                else if (isHovered)
                {
                    g.setColour(Colors::surfaceHover.withAlpha(0.65f));
                    g.fillRoundedRectangle(inner, 6.0f);
                }

                // Status indicator dot on the left
                const float dotR = 4.0f;
                const float dotX = 16.0f;
                const float dotY = static_cast<float>(y) + static_cast<float>(h) * 0.5f;
                if (isThisDownloading)
                {
                    g.setColour(Colors::accent);
                    g.fillEllipse(dotX - dotR, dotY - dotR, dotR * 2.0f, dotR * 2.0f);
                }
                else if (r.downloaded)
                {
                    g.setColour(Colors::readyGreen);
                    g.fillEllipse(dotX - dotR, dotY - dotR, dotR * 2.0f, dotR * 2.0f);
                }
                else
                {
                    g.setColour(Colors::border.brighter(0.25f));
                    g.drawEllipse(dotX - dotR, dotY - dotR, dotR * 2.0f, dotR * 2.0f, 1.3f);
                }

                // Action button rect + dedicated storage size badge on the right
                const auto btnRect = getActionButtonRect(rowBounds);
                const bool btnHover = isHovered && btnRect.contains(lastMousePos);

                const int sizeBadgeW = 54;
                const juce::Rectangle<int> sizeRect(btnRect.getX() - sizeBadgeW - 8,
                                                    y + (h - 18) / 2,
                                                    sizeBadgeW, 18);

                const int64_t displayBytes = r.downloaded ? r.sizeBytes : m.estimatedSizeBytes;
                const juce::String sizeLabel = formatByteSize(displayBytes);
                g.setColour(r.downloaded ? Colors::readyGreen.withAlpha(0.14f) : Colors::surface);
                g.fillRoundedRectangle(sizeRect.toFloat(), 4.0f);
                g.setColour(r.downloaded ? Colors::readyGreen.brighter(0.25f) : Colors::textMuted);
                g.setFont(juce::FontOptions(10.5f, r.downloaded ? juce::Font::bold : juce::Font::plain));
                g.drawText(sizeLabel, sizeRect, juce::Justification::centred, false);

                // Text area between status dot and size badge
                const int textX = 28;
                const int textW = std::max(60, sizeRect.getX() - textX - 8);

                g.setColour(r.downloaded || isThisDownloading ? Colors::textPrimary : Colors::textPrimary.withAlpha(0.84f));
                g.setFont(juce::FontOptions(12.2f, juce::Font::bold));
                g.drawText(m.name, textX, y + 5, textW, 17, juce::Justification::centredLeft, true);

                juce::String subText;
                juce::Colour subCol = Colors::textMuted;
                if (isThisDownloading)
                {
                    subText = dlStatus.message.isNotEmpty() ? dlStatus.message : "Baixando...";
                    subCol = Colors::accent.brighter(0.30f);
                }
                else if (isThisError)
                {
                    subText = dlStatus.message;
                    subCol = Colors::danger.brighter(0.15f);
                }
                else if (r.downloaded)
                {
                    subText = u8("Baixado • ") + m.stemsSummary;
                    subCol = Colors::readyGreen.interpolatedWith(Colors::textMuted, 0.45f);
                }
                else
                {
                    subText = u8("Não baixado • ") + m.stemsSummary;
                    subCol = Colors::textMuted;
                }

                g.setColour(subCol);
                g.setFont(juce::FontOptions(10.5f, juce::Font::plain));
                g.drawText(subText, textX, y + 23, textW, 15, juce::Justification::centredLeft, true);

                // Live download progress bar along bottom of active row
                if (isThisDownloading)
                {
                    const juce::Rectangle<float> progTrack(static_cast<float>(textX),
                                                           static_cast<float>(y + h - 5),
                                                           static_cast<float>(textW), 3.0f);
                    g.setColour(Colors::surface);
                    g.fillRoundedRectangle(progTrack, 1.5f);
                    const float frac = juce::jlimit(0.02f, 1.0f, static_cast<float>(dlStatus.progress) / 100.0f);
                    g.setColour(Colors::accent);
                    g.fillRoundedRectangle(progTrack.withWidth(progTrack.getWidth() * frac), 1.5f);
                }

                // Draw Action Button (Cancelar / Excluir / Confirmar? / Baixar)
                const auto btnF = btnRect.toFloat();
                if (isThisDownloading)
                {
                    g.setColour(btnHover ? Colors::danger.brighter(0.1f) : Colors::danger);
                    g.fillRoundedRectangle(btnF, 5.0f);
                    g.setColour(juce::Colours::white);
                    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
                    g.drawText("Cancelar", btnRect, juce::Justification::centred, false);
                }
                else if (r.downloaded)
                {
                    const bool armed = (confirmDeleteModelId == m.id);
                    const bool lockedBySep = processor.isSeparating() && processor.getSelectedModelGroup() == m.id;
                    if (armed)
                    {
                        g.setColour(btnHover ? Colors::danger.brighter(0.12f) : Colors::danger);
                        g.fillRoundedRectangle(btnF, 5.0f);
                        g.setColour(juce::Colours::white);
                        g.setFont(juce::FontOptions(10.8f, juce::Font::bold));
                        g.drawText("Confirmar?", btnRect, juce::Justification::centred, false);
                    }
                    else
                    {
                        auto bg = btnHover && !lockedBySep ? Colors::danger.withAlpha(0.22f) : Colors::surface;
                        if (lockedBySep)
                            bg = bg.withAlpha(0.4f);
                        g.setColour(bg);
                        g.fillRoundedRectangle(btnF, 5.0f);
                        g.setColour(btnHover && !lockedBySep ? Colors::danger.withAlpha(0.75f) : Colors::border);
                        g.drawRoundedRectangle(btnF, 5.0f, 1.0f);
                        g.setColour(lockedBySep ? Colors::textMuted.withAlpha(0.45f)
                                                : (btnHover ? Colors::danger.brighter(0.25f) : Colors::textPrimary));
                        g.setFont(juce::FontOptions(11.0f, juce::Font::plain));
                        g.drawText("Excluir", btnRect, juce::Justification::centred, false);
                    }
                }
                else
                {
                    const bool disabled = anyDownloading;
                    auto bg = disabled ? Colors::accent.withAlpha(0.28f)
                                       : (btnHover ? Colors::accent.brighter(0.10f) : Colors::accent);
                    g.setColour(bg);
                    g.fillRoundedRectangle(btnF, 5.0f);
                    g.setColour(disabled ? juce::Colours::white.withAlpha(0.5f) : juce::Colours::white);
                    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
                    g.drawText("Baixar", btnRect, juce::Justification::centred, false);
                }
            }

            y += h;
        }
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        lastMousePos = e.getPosition();
        const int nextRow = hitTestRow(e.y);
        if (nextRow != hoveredRow)
            hoveredRow = nextRow;
        repaint();
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        hoveredRow = -1;
        lastMousePos = { -1, -1 };
        repaint();
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (!e.mouseWasClicked())
            return;

        const int rowIdx = hitTestRow(e.y);
        if (rowIdx < 0 || rowIdx >= static_cast<int>(rows.size()))
            return;

        const auto& r = rows[static_cast<size_t>(rowIdx)];
        if (r.isHeader || r.modelIndex < 0)
            return;

        const auto rowBounds = getRowBounds(rowIdx);
        const auto btnRect = getActionButtonRect(rowBounds);
        if (!btnRect.contains(e.getPosition()))
        {
            if (confirmDeleteModelId.isNotEmpty())
            {
                confirmDeleteModelId.clear();
                repaint();
            }
            return;
        }

        const auto& m = getModelCatalog()[static_cast<size_t>(r.modelIndex)];
        const auto dlStatus = processor.getModelDownloadStatus();
        const bool isThisDownloading = dlStatus.isDownloading && dlStatus.modelId == m.id;

        if (isThisDownloading)
        {
            processor.cancelModelDownload();
            confirmDeleteModelId.clear();
            if (onListMutated)
                onListMutated();
            return;
        }

        if (r.downloaded)
        {
            if (processor.isSeparating() && processor.getSelectedModelGroup() == m.id)
                return;

            if (confirmDeleteModelId == m.id)
            {
                confirmDeleteModelId.clear();
                processor.deleteModel(m.id);
                if (onListMutated)
                    onListMutated();
            }
            else
            {
                confirmDeleteModelId = m.id;
                confirmDeleteExpireMs = juce::Time::currentTimeMillis() + 3500;
                repaint();
            }
        }
        else if (!dlStatus.isDownloading)
        {
            confirmDeleteModelId.clear();
            processor.startModelDownload(m.id);
            if (onListMutated)
                onListMutated();
        }
    }

private:
    juce::Rectangle<int> getActionButtonRect(const juce::Rectangle<int>& rowBounds) const
    {
        const int btnW = 78;
        const int btnH = 24;
        return { rowBounds.getRight() - btnW - 12,
                 rowBounds.getY() + (rowBounds.getHeight() - btnH) / 2,
                 btnW, btnH };
    }

    juce::Rectangle<int> getRowBounds(int targetIdx) const
    {
        int y = 6;
        for (int i = 0; i < static_cast<int>(rows.size()); ++i)
        {
            const int h = rows[static_cast<size_t>(i)].isHeader ? kHeaderH : kItemH;
            if (i == targetIdx)
                return { 0, y, getWidth(), h };
            y += h;
        }
        return {};
    }

    int hitTestRow(int py) const
    {
        int y = 6;
        for (size_t i = 0; i < rows.size(); ++i)
        {
            const int h = rows[i].isHeader ? kHeaderH : kItemH;
            if (py >= y && py < y + h)
                return rows[i].isHeader ? -1 : static_cast<int>(i);
            y += h;
        }
        return -1;
    }

    static constexpr int kHeaderH = 26;
    static constexpr int kItemH = 46;

    StemSplitterAudioProcessor& processor;
    std::function<void()> onListMutated;
    ModelFilterMode currentFilter = ModelFilterMode::all;
    std::vector<Row> rows;
    int hoveredRow = -1;
    juce::Point<int> lastMousePos { -1, -1 };
    juce::String confirmDeleteModelId;
    int64_t confirmDeleteExpireMs = 0;
};

class ModelManagerPanel : public juce::Component,
                          private juce::Timer
{
public:
    explicit ModelManagerPanel(StemSplitterAudioProcessor& proc)
        : processor(proc)
    {
        titleLabel.setText(u8("Modelos de Separação"), juce::dontSendNotification);
        titleLabel.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        titleLabel.setColour(juce::Label::textColourId, Colors::textPrimary);
        addAndMakeVisible(titleLabel);

        diskUsageLabel.setFont(juce::FontOptions(11.0f, juce::Font::plain));
        diskUsageLabel.setColour(juce::Label::textColourId, Colors::textMuted);
        diskUsageLabel.setJustificationType(juce::Justification::centredRight);
        addAndMakeVisible(diskUsageLabel);

        closeButton.setButtonText("OK");
        closeButton.setColour(juce::TextButton::buttonColourId, Colors::accent);
        closeButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        closeButton.onClick = [this]()
        {
            if (auto* box = findParentComponentOfClass<juce::CallOutBox>())
                box->dismiss();
        };
        addAndMakeVisible(closeButton);

        auto setupFilterBtn = [this](juce::TextButton& btn, ModelFilterMode mode)
        {
            btn.onClick = [this, mode]()
            {
                filterMode = mode;
                refreshAll();
            };
            addAndMakeVisible(btn);
        };
        setupFilterBtn(filterAllBtn, ModelFilterMode::all);
        setupFilterBtn(filterDownloadedBtn, ModelFilterMode::downloaded);
        setupFilterBtn(filterAvailableBtn, ModelFilterMode::notDownloaded);

        listContent = std::make_unique<ModelManagerListContent>(processor, [this]() { refreshAll(); });
        viewport.setViewedComponent(listContent.get(), false);
        viewport.setScrollBarsShown(true, false);
        addAndMakeVisible(viewport);

        refreshAll();
        setSize(488, 438);
        startTimerHz(8);
    }

    ~ModelManagerPanel() override
    {
        stopTimer();
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(Colors::bg);
        g.setColour(Colors::surface);
        g.fillRect(0, 0, getWidth(), 70);
        g.setColour(Colors::border);
        g.drawHorizontalLine(70, 0.0f, static_cast<float>(getWidth()));
    }

    void resized() override
    {
        closeButton.setBounds(getWidth() - 50, 8, 40, 22);
        titleLabel.setBounds(12, 7, 175, 24);
        diskUsageLabel.setBounds(titleLabel.getRight() + 4, 8, closeButton.getX() - titleLabel.getRight() - 12, 22);

        const int fy = 38;
        filterAllBtn.setBounds(12, fy, 92, 23);
        filterDownloadedBtn.setBounds(filterAllBtn.getRight() + 6, fy, 102, 23);
        filterAvailableBtn.setBounds(filterDownloadedBtn.getRight() + 6, fy, 122, 23);

        viewport.setBounds(0, 71, getWidth(), getHeight() - 71);
        if (listContent != nullptr)
            listContent->setSize(viewport.getMaximumVisibleWidth(), listContent->getHeight());
    }

private:
    void timerCallback() override
    {
        if (listContent != nullptr)
            listContent->checkConfirmTimeout();

        const auto st = processor.getModelDownloadStatus();
        const juce::String sig = st.modelId + "|" + (st.isDownloading ? "1" : "0") + "|"
                               + juce::String(st.progress) + "|" + st.message + "|"
                               + (st.isError ? "E" : "O");
        if (sig != lastStatusSignature)
        {
            lastStatusSignature = sig;
            refreshAll();
        }
    }

    void refreshAll()
    {
        int totalCount = 0;
        int dlCount = 0;
        int64_t totalBytes = 0;

        for (const auto& m : getModelCatalog())
        {
            ++totalCount;
            int64_t sz = 0;
            if (processor.isModelDownloaded(m, &sz))
            {
                ++dlCount;
                totalBytes += sz;
            }
        }
        const int availCount = totalCount - dlCount;

        diskUsageLabel.setText(juce::String(dlCount) + "/" + juce::String(totalCount)
                                   + u8(" baixados • ") + formatByteSize(totalBytes),
                               juce::dontSendNotification);

        filterAllBtn.setButtonText("Todos (" + juce::String(totalCount) + ")");
        filterDownloadedBtn.setButtonText("Baixados (" + juce::String(dlCount) + ")");
        filterAvailableBtn.setButtonText(u8("Não baixados (") + juce::String(availCount) + ")");

        auto styleFilter = [this](juce::TextButton& b, ModelFilterMode m)
        {
            const bool active = (filterMode == m);
            b.setColour(juce::TextButton::buttonColourId, active ? Colors::accent : Colors::bg);
            b.setColour(juce::TextButton::textColourOffId, active ? juce::Colours::white : Colors::textMuted);
        };
        styleFilter(filterAllBtn, ModelFilterMode::all);
        styleFilter(filterDownloadedBtn, ModelFilterMode::downloaded);
        styleFilter(filterAvailableBtn, ModelFilterMode::notDownloaded);

        if (listContent != nullptr)
        {
            listContent->rebuildRows(filterMode);
            listContent->setSize(std::max(380, viewport.getMaximumVisibleWidth()), listContent->getHeight());
        }
    }

    StemSplitterAudioProcessor& processor;
    ModelFilterMode filterMode = ModelFilterMode::all;
    juce::String lastStatusSignature;

    juce::Label titleLabel;
    juce::Label diskUsageLabel;
    juce::TextButton closeButton;
    juce::TextButton filterAllBtn;
    juce::TextButton filterDownloadedBtn;
    juce::TextButton filterAvailableBtn;
    juce::Viewport viewport;
    std::unique_ptr<ModelManagerListContent> listContent;
};

} // namespace

// ==============================================================================

DraggableWavPill::DraggableWavPill(std::function<juce::File()> combinedFileProvider,
                                   std::function<juce::Array<juce::File>()> individualFilesProvider)
    : getCombinedFile(std::move(combinedFileProvider)),
      getIndividualFiles(std::move(individualFilesProvider))
{
    setMouseCursor(juce::MouseCursor::DraggingHandCursor);
    setTooltip(u8("Arraste para uma Audio Track do Logic (Shift+arrastar ou clique direito para stems individuais)."));
}

void DraggableWavPill::paint(juce::Graphics& g)
{
    const bool ready = getCombinedFile && getCombinedFile().existsAsFile();
    const int indivCount = getIndividualFiles ? getIndividualFiles().size() : 0;
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);

    g.setColour(ready ? (hovered ? Colors::surfaceHover : Colors::surface) : Colors::surface.withAlpha(0.4f));
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(ready ? Colors::border.brighter(0.15f) : Colors::border.withAlpha(0.4f));
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

    g.setColour(ready ? Colors::textPrimary : Colors::textMuted.withAlpha(0.5f));
    g.setFont(juce::FontOptions(11.5f, juce::Font::plain));

    juce::String label = "Arrastar WAV";
    if (ready && indivCount > 1 && dragIndividualMode)
        label = "Arrastar (" + juce::String(indivCount) + ")";

    g.drawText(label, getLocalBounds(), juce::Justification::centred);
}

void DraggableWavPill::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        showContextMenu();
}

void DraggableWavPill::showContextMenu()
{
    const auto combined = getCombinedFile ? getCombinedFile() : juce::File();
    const auto indivs = getIndividualFiles ? getIndividualFiles() : juce::Array<juce::File>();
    if (!combined.existsAsFile() && indivs.isEmpty())
        return;

    juce::PopupMenu menu;
    if (indivs.size() > 1)
    {
        menu.addItem(1, u8("Arrastar Mix Combinado (1 faixa)"), true, !dragIndividualMode);
        menu.addItem(2, u8("Arrastar Stems Individuais (") + juce::String(indivs.size()) + " faixas)", true, dragIndividualMode);
        menu.addSeparator();
    }
    menu.addItem(3, "Mostrar WAV no Finder");

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [this, combined](int result)
                       {
                           if (result == 1)
                           {
                               dragIndividualMode = false;
                               repaint();
                           }
                           else if (result == 2)
                           {
                               dragIndividualMode = true;
                               repaint();
                           }
                           else if (result == 3 && combined.existsAsFile())
                           {
                               combined.revealToUser();
                           }
                       });
}

void DraggableWavPill::mouseDrag(const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || e.getDistanceFromDragStart() < 4 || dragStarted)
        return;

    juce::StringArray filesToDrag;
    const auto indivs = getIndividualFiles ? getIndividualFiles() : juce::Array<juce::File>();
    const bool useIndividual = (indivs.size() > 1) && (dragIndividualMode || e.mods.isShiftDown());

    if (useIndividual)
    {
        for (const auto& f : indivs)
            if (f.existsAsFile())
                filesToDrag.add(f.getFullPathName());
    }
    else if (getCombinedFile)
    {
        const auto wav = getCombinedFile();
        if (wav.existsAsFile())
            filesToDrag.add(wav.getFullPathName());
    }

    if (filesToDrag.isEmpty())
        return;

    dragStarted = true;
    juce::DragAndDropContainer::performExternalDragDropOfFiles(filesToDrag, false, this, [this]()
    {
        dragStarted = false;
    });
}

// ==============================================================================

StemSplitterAudioProcessorEditor::StemSplitterAudioProcessorEditor(StemSplitterAudioProcessor& p)
    : AudioProcessorEditor(&p),
      processor(p),
      stemSelectorButton([this]() { showStemPickerCallout(); }),
      dragWavPill([&p]() { return p.getActiveStemWavFile(); },
                  [&p]() { return p.getActiveStemWavFiles(); })
{
    setLookAndFeel(&lookAndFeel);
    setSize(490, 316);

    // Header
    titleLabel.setText("STEM SPLITTER", juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, Colors::textPrimary);
    addAndMakeVisible(titleLabel);

    projectLabel.setFont(juce::FontOptions(11.5f, juce::Font::plain));
    projectLabel.setColour(juce::Label::textColourId, Colors::textMuted);
    projectLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(projectLabel);

    modelsButton.setTooltip(u8("Ver modelos de separação disponíveis, baixar ou excluir"));
    modelsButton.onClick = [this]() { showModelManagerCallout(); };
    addAndMakeVisible(modelsButton);

    refreshButton.setTooltip(u8("Re-escanear arquivos de áudio da pasta do projeto"));
    refreshButton.onClick = [this]() { processor.refreshActiveProject(); };
    addAndMakeVisible(refreshButton);

    projectButton.setTooltip(u8("Trocar projeto do Logic ou escolher outra pasta"));
    projectButton.onClick = [this]() { showProjectMenu(); };
    addAndMakeVisible(projectButton);

    // Audio selector
    audioHeaderLabel.setText(u8("Áudio do Projeto"), juce::dontSendNotification);
    audioHeaderLabel.setFont(juce::FontOptions(11.5f, juce::Font::plain));
    audioHeaderLabel.setColour(juce::Label::textColourId, Colors::textMuted);
    addAndMakeVisible(audioHeaderLabel);

    audioCombo.setTextWhenNoChoicesAvailable(u8("Nenhum áudio encontrado na pasta do projeto"));
    audioCombo.onChange = [this]()
    {
        if (suppressCallbacks)
            return;
        const int idx = audioCombo.getSelectedItemIndex();
        const auto& files = processor.getProjectAudioFiles();
        if (idx >= 0 && idx < static_cast<int>(files.size()))
        {
            processor.setSelectedAudioPath(files[static_cast<size_t>(idx)].file.getFullPathName(), true);
            audioHeaderLabel.setText(u8("Áudio do Projeto"), juce::dontSendNotification);
        }
    };
    addAndMakeVisible(audioCombo);

    // Stem multi-selector
    stemHeaderLabel.setText(u8("Instrumentos / Stems (mesmo modelo)"), juce::dontSendNotification);
    stemHeaderLabel.setFont(juce::FontOptions(11.5f, juce::Font::plain));
    stemHeaderLabel.setColour(juce::Label::textColourId, Colors::textMuted);
    addAndMakeVisible(stemHeaderLabel);

    addAndMakeVisible(stemSelectorButton);

    // Quality selector
    qualityHeaderLabel.setText("Qualidade", juce::dontSendNotification);
    qualityHeaderLabel.setFont(juce::FontOptions(11.5f, juce::Font::plain));
    qualityHeaderLabel.setColour(juce::Label::textColourId, Colors::textMuted);
    addAndMakeVisible(qualityHeaderLabel);

    qualityCombo.addItem(u8("Padrão (2x)"), 2);
    qualityCombo.addItem(u8("Alta (4x)"), 4);
    qualityCombo.addItem(u8("Máxima (8x)"), 8);
    qualityCombo.onChange = [this]()
    {
        if (suppressCallbacks)
            return;
        processor.setQualityOverlap(qualityCombo.getSelectedId());
    };
    addAndMakeVisible(qualityCombo);

    // Subtle engine badge
    engineLabel.setFont(juce::FontOptions(11.0f, juce::Font::plain));
    engineLabel.setColour(juce::Label::textColourId, Colors::textMuted);
    addAndMakeVisible(engineLabel);

    // Separate / Cancel CTA
    separateButton.setColour(juce::TextButton::buttonColourId, Colors::accent);
    separateButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    separateButton.onClick = [this]()
    {
        if (processor.isSeparating())
            processor.cancelSeparation();
        else
            processor.triggerSeparation();
    };
    addAndMakeVisible(separateButton);

    statusLabel.setFont(juce::FontOptions(11.5f, juce::Font::plain));
    statusLabel.setColour(juce::Label::textColourId, Colors::textMuted);
    addAndMakeVisible(statusLabel);

    // Footer: Sync offset
    offsetLabel.setFont(juce::FontOptions(11.0f, juce::Font::plain));
    offsetLabel.setColour(juce::Label::textColourId, Colors::textMuted);
    addAndMakeVisible(offsetLabel);

    snapOffsetButton.setTooltip(u8("Alinha o início do stem à posição atual do playhead no Logic"));
    snapOffsetButton.onClick = [this]() { processor.snapStartOffsetToPlayhead(); };
    addAndMakeVisible(snapOffsetButton);

    resetOffsetButton.setTooltip(u8("Volta o início do stem para 0:00 (Compasso 1)"));
    resetOffsetButton.onClick = [this]() { processor.resetStartOffset(); };
    addAndMakeVisible(resetOffsetButton);

    // Footer: Gain
    gainTitleLabel.setText("Ganho", juce::dontSendNotification);
    gainTitleLabel.setFont(juce::FontOptions(11.0f, juce::Font::plain));
    gainTitleLabel.setColour(juce::Label::textColourId, Colors::textMuted);
    addAndMakeVisible(gainTitleLabel);

    gainSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    gainSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    gainSlider.setDoubleClickReturnValue(true, 0.0);
    addAndMakeVisible(gainSlider);
    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getAPVTS(), "gainDb", gainSlider);

    // Footer: Drag WAV
    addAndMakeVisible(dragWavPill);

    processor.onStateChanged = [safeThis = juce::Component::SafePointer<StemSplitterAudioProcessorEditor>(this)]()
    {
        if (safeThis != nullptr)
            safeThis->syncFromProcessor();
    };

    syncFromProcessor();
    startTimerHz(10);
}

StemSplitterAudioProcessorEditor::~StemSplitterAudioProcessorEditor()
{
    stopTimer();
    if (logicClickMonitorHandle != nullptr)
    {
        LogicProjectScanner::removeLogicClickMonitor(logicClickMonitorHandle);
        logicClickMonitorHandle = nullptr;
    }
    if (activeStemCallout != nullptr)
    {
        activeStemCallout->setLookAndFeel(nullptr);
        activeStemCallout->dismiss();
    }
    if (activeModelsCallout != nullptr)
    {
        activeModelsCallout->setLookAndFeel(nullptr);
        activeModelsCallout->dismiss();
    }
    processor.onStateChanged = nullptr;
    processor.onModelsChanged = nullptr;
    setLookAndFeel(nullptr);
}

void StemSplitterAudioProcessorEditor::parentHierarchyChanged()
{
    ensureLogicClickMonitorInstalled();
}

void* StemSplitterAudioProcessorEditor::getNativeViewHandle() const
{
    if (auto* peer = getPeer())
        return peer->getNativeHandle();
    return nullptr;
}

void StemSplitterAudioProcessorEditor::ensureLogicClickMonitorInstalled()
{
    if (logicClickMonitorHandle != nullptr)
        return;

    void* nativeView = getNativeViewHandle();
    if (nativeView == nullptr)
        return;

    logicClickMonitorHandle = LogicProjectScanner::installLogicClickMonitor(
        nativeView,
        [this]()
        {
            // Wait ~150-200ms (2 timer ticks at 10Hz) so Logic Pro finishes updating region selection
            pendingExternalClickTicks.store(2, std::memory_order_release);
        });
}

void StemSplitterAudioProcessorEditor::rebuildAudioCombo()
{
    suppressCallbacks = true;
    audioCombo.clear(juce::dontSendNotification);

    const auto& files = processor.getProjectAudioFiles();
    const auto selectedPath = processor.getSelectedAudioPath();
    int selectedIdx = 0;

    for (size_t i = 0; i < files.size(); ++i)
    {
        const auto& f = files[i];
        juce::String label = f.displayName;
        if (f.durationSeconds > 0.0)
        {
            const auto srKhz = (f.sampleRate > 0.0)
                                   ? u8(" • ") + juce::String::formatted("%.1f kHz", f.sampleRate / 1000.0)
                                   : juce::String();
            label << "  (" << LogicProjectScanner::formatDuration(f.durationSeconds) << srKhz << ")";
        }
        audioCombo.addItem(label, static_cast<int>(i + 1));
        if (f.file.getFullPathName() == selectedPath)
            selectedIdx = static_cast<int>(i);
    }

    if (!files.empty())
        audioCombo.setSelectedItemIndex(selectedIdx, juce::dontSendNotification);

    const auto syncedRegion = processor.getLastSyncedRegionName();
    if (syncedRegion.isNotEmpty())
        audioHeaderLabel.setText(u8("Áudio do Projeto  •  Auto: ") + syncedRegion, juce::dontSendNotification);
    else
        audioHeaderLabel.setText(u8("Áudio do Projeto"), juce::dontSendNotification);

    suppressCallbacks = false;
}

void StemSplitterAudioProcessorEditor::updateStemSelectorDisplay()
{
    const auto& selectedIds = processor.getSelectedStemIds();
    stemSelectorButton.setDisplayText(formatSelectedStemsSummary(selectedIds), selectedIds.size());
    stemSelectorButton.setTooltip(formatSelectedStemsFullList(selectedIds)
                                  + u8("\nClique para escolher 1 ou mais stems do mesmo modelo."));
}

void StemSplitterAudioProcessorEditor::updateEngineSubtitle()
{
    const auto& selectedIds = processor.getSelectedStemIds();
    const auto* spec = findStemById(processor.getSelectedStemId());
    if (spec != nullptr)
    {
        juce::String text = "Motor: " + spec->engineLabel;
        if (selectedIds.size() > 1)
            text << u8("  •  ") << selectedIds.size() << " stems em 1 passada";
        engineLabel.setText(text, juce::dontSendNotification);
    }
    else
    {
        engineLabel.setText({}, juce::dontSendNotification);
    }
}

void StemSplitterAudioProcessorEditor::showStemPickerCallout()
{
    if (processor.isSeparating())
        return;

    if (activeStemCallout != nullptr)
    {
        activeStemCallout->dismiss();
        activeStemCallout = nullptr;
        return;
    }

    auto panel = std::make_unique<StemPickerPanel>(
        processor,
        [safeThis = juce::Component::SafePointer<StemSplitterAudioProcessorEditor>(this)]()
        {
            if (safeThis != nullptr)
                safeThis->syncFromProcessor();
        });

    auto& box = juce::CallOutBox::launchAsynchronously(std::move(panel),
                                                       stemSelectorButton.getScreenBounds(),
                                                       nullptr);
    box.setLookAndFeel(&lookAndFeel);
    activeStemCallout = &box;
}

void StemSplitterAudioProcessorEditor::showModelManagerCallout()
{
    if (activeModelsCallout != nullptr)
    {
        activeModelsCallout->setLookAndFeel(nullptr);
        activeModelsCallout->dismiss();
        activeModelsCallout = nullptr;
        return;
    }

    auto panel = std::make_unique<ModelManagerPanel>(processor);
    auto& box = juce::CallOutBox::launchAsynchronously(std::move(panel),
                                                       modelsButton.getScreenBounds(),
                                                       nullptr);
    box.setLookAndFeel(&lookAndFeel);
    activeModelsCallout = &box;
}

void StemSplitterAudioProcessorEditor::syncFromProcessor()
{
    suppressCallbacks = true;

    const auto& proj = processor.getCurrentProject();
    projectLabel.setText(proj.isValid() ? proj.name : "Nenhum projeto detectado", juce::dontSendNotification);

    const auto& dlSt = processor.getModelDownloadStatus();
    if (dlSt.isDownloading)
    {
        modelsButton.setButtonText(juce::String(dlSt.progress) + "%");
        modelsButton.setColour(juce::TextButton::buttonColourId, Colors::accent);
        modelsButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    }
    else
    {
        modelsButton.setButtonText("Modelos");
        modelsButton.setColour(juce::TextButton::buttonColourId, Colors::surface);
        modelsButton.setColour(juce::TextButton::textColourOffId, Colors::textPrimary);
    }

    rebuildAudioCombo();
    updateStemSelectorDisplay();

    qualityCombo.setSelectedId(processor.getQualityOverlap(), juce::dontSendNotification);
    updateEngineSubtitle();

    const bool running = processor.isSeparating();
    const int count = std::max(1, processor.getSelectedStemIds().size());
    const juce::String idleCta = (count > 1)
                                     ? ("Separar " + juce::String(count) + " Stems")
                                     : "Separar Stem";

    separateButton.setButtonText(running ? "Cancelar" : idleCta);
    separateButton.setColour(juce::TextButton::buttonColourId, running ? Colors::danger : Colors::accent);
    audioCombo.setEnabled(!running);
    stemSelectorButton.setEnabled(!running);
    qualityCombo.setEnabled(!running);

    const auto& st = processor.getUIStatus();
    progressValue = static_cast<double>(st.progress) / 100.0;
    statusLabel.setText(st.message, juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId,
                          st.isError ? Colors::danger
                                     : (st.stage == "ready" ? Colors::readyGreen : Colors::textMuted));

    const float offsetSec = processor.getAPVTS().getRawParameterValue("startOffsetSec")->load();
    offsetLabel.setText(u8("Início: ") + juce::String::formatted("%.2fs", offsetSec), juce::dontSendNotification);
    resetOffsetButton.setVisible(offsetSec > 0.005f);

    dragWavPill.repaint();
    repaint();

    suppressCallbacks = false;
}

void StemSplitterAudioProcessorEditor::timerCallback()
{
    ensureLogicClickMonitorInstalled();

    // Update start offset label if automated or changed
    const float offsetSec = processor.getAPVTS().getRawParameterValue("startOffsetSec")->load();
    const auto expected = u8("Início: ") + juce::String::formatted("%.2fs", offsetSec);
    if (offsetLabel.getText() != expected)
    {
        offsetLabel.setText(expected, juce::dontSendNotification);
        resetOffsetButton.setVisible(offsetSec > 0.005f);
        resized();
    }

    // Smart Logic Pro region selection sync
    if (!processor.isSeparating() && isShowing())
    {
        int pending = pendingExternalClickTicks.load(std::memory_order_acquire);
        if (pending > 0)
        {
            if (pending == 1)
            {
                pendingExternalClickTicks.store(0, std::memory_order_release);
                processor.syncAudioSelectionFromLogic(getNativeViewHandle(), true);
            }
            else
            {
                pendingExternalClickTicks.store(pending - 1, std::memory_order_release);
            }
        }
        else if (++passivePollCounter >= 6) // Gentle ~600ms passive sync for keyboard region navigation
        {
            passivePollCounter = 0;
            processor.syncAudioSelectionFromLogic(getNativeViewHandle(), false);
        }
    }
}

void StemSplitterAudioProcessorEditor::showProjectMenu()
{
    juce::PopupMenu menu;
    const auto recents = LogicProjectScanner::findRecentProjects(10);

    if (!recents.empty())
    {
        menu.addSectionHeader("Projetos Recentes do Logic");
        for (size_t i = 0; i < recents.size(); ++i)
        {
            const bool isCurrent = (recents[i].root == processor.getCurrentProject().root);
            menu.addItem(static_cast<int>(i + 1), recents[i].name, true, isCurrent);
        }
        menu.addSeparator();
    }

    constexpr int kChooseManualId = 1000;
    menu.addItem(kChooseManualId, "Escolher pasta ou arquivo .logicx...");

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&projectButton),
                       [this, recents](int result)
                       {
                           if (result == kChooseManualId)
                               openProjectFolderChooser();
                           else if (result >= 1 && result <= static_cast<int>(recents.size()))
                               processor.setProjectRoot(recents[static_cast<size_t>(result - 1)].root);
                       });
}

void StemSplitterAudioProcessorEditor::openProjectFolderChooser()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        u8("Selecione o projeto (.logicx) ou pasta com arquivos de áudio"),
        processor.getCurrentProject().root.exists()
            ? processor.getCurrentProject().root.getParentDirectory()
            : juce::File::getSpecialLocation(juce::File::userDesktopDirectory),
        "*.logicx");

    fileChooser->launchAsync(
        juce::FileBrowserComponent::openMode
            | juce::FileBrowserComponent::canSelectDirectories
            | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc)
        {
            const auto chosen = fc.getResult();
            if (chosen.exists())
                processor.setProjectRoot(chosen);
        });
}

void StemSplitterAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(Colors::bg);

    // Subtle header divider
    g.setColour(Colors::border.withAlpha(0.65f));
    g.drawHorizontalLine(44, 16.0f, static_cast<float>(getWidth() - 16));

    // Progress bar track
    const juce::Rectangle<float> barBounds(18.0f, 224.0f, static_cast<float>(getWidth() - 36), 5.0f);
    g.setColour(Colors::surface);
    g.fillRoundedRectangle(barBounds, 2.5f);

    if (progressValue > 0.0)
    {
        const auto& st = processor.getUIStatus();
        const auto fillCol = st.isError ? Colors::danger
                                        : (st.stage == "ready" ? Colors::readyGreen : Colors::accent);
        g.setColour(fillCol);
        g.fillRoundedRectangle(barBounds.withWidth(barBounds.getWidth() * static_cast<float>(juce::jlimit(0.0, 1.0, progressValue))), 2.5f);
    }

    // Subtle footer divider
    g.setColour(Colors::border.withAlpha(0.65f));
    g.drawHorizontalLine(getHeight() - 48, 16.0f, static_cast<float>(getWidth() - 16));
}

void StemSplitterAudioProcessorEditor::resized()
{
    const int pad = 18;
    const int w = getWidth() - pad * 2;

    // Header (y = 10..38)
    titleLabel.setBounds(pad, 10, 112, 26);
    projectButton.setBounds(getWidth() - pad - 68, 11, 68, 24);
    refreshButton.setBounds(projectButton.getX() - 66, 11, 60, 24);
    modelsButton.setBounds(refreshButton.getX() - 68, 11, 62, 24);
    projectLabel.setBounds(titleLabel.getRight() + 4, 11, modelsButton.getX() - titleLabel.getRight() - 10, 24);

    // Row 1: Audio file selector
    audioHeaderLabel.setBounds(pad, 54, w, 16);
    audioCombo.setBounds(pad, 72, w, 30);

    // Row 2: Multi-stem selector + Quality
    const int qualW = 122;
    const int gap = 10;
    const int stemW = w - qualW - gap;
    stemHeaderLabel.setBounds(pad, 112, stemW, 16);
    stemSelectorButton.setBounds(pad, 130, stemW, 30);
    qualityHeaderLabel.setBounds(pad + stemW + gap, 112, qualW, 16);
    qualityCombo.setBounds(pad + stemW + gap, 130, qualW, 30);

    // Engine subtitle
    engineLabel.setBounds(pad, 164, w, 16);

    // Primary button + status
    separateButton.setBounds(pad, 186, w, 32);
    statusLabel.setBounds(pad, 234, w, 20);

    // Compact footer (y = getHeight() - 38)
    const int fy = getHeight() - 38;
    offsetLabel.setBounds(pad, fy, 74, 24);
    snapOffsetButton.setBounds(offsetLabel.getRight() + 4, fy, 98, 24);

    int nextX = snapOffsetButton.getRight() + 4;
    if (resetOffsetButton.isVisible())
    {
        resetOffsetButton.setBounds(nextX, fy, 38, 24);
        nextX = resetOffsetButton.getRight() + 8;
    }
    else
    {
        nextX += 6;
    }

    const int dragW = 86;
    dragWavPill.setBounds(getWidth() - pad - dragW, fy, dragW, 24);

    gainTitleLabel.setBounds(nextX, fy, 40, 24);
    const int sliderX = gainTitleLabel.getRight() + 2;
    const int sliderW = std::max(40, dragWavPill.getX() - sliderX - 10);
    gainSlider.setBounds(sliderX, fy, sliderW, 24);
}

} // namespace stemsplitter

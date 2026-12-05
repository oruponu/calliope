#include "ui/tracklist/TrackListComponent.h"
#include "edit/track/ExclusiveSolo.h"
#include "model/TrackOrder.h"
#include "ui/theme/TrackColours.h"
#include <algorithm>
#include <ranges>
#include <utility>

namespace
{
constexpr int kStripeX = 10;
constexpr int kContentLeft = 18;
constexpr int kButtonSize = 20;
constexpr int kButtonGap = 2;
constexpr int kRightPad = 10;
constexpr int kRow1Y = 6;
constexpr int kRow2Y = 28;
constexpr int kRow2H = 16;
constexpr int kOutputWidth = 116;
constexpr int kChannelWidth = 52;
constexpr int kComboGap = 4;
} // namespace

TrackListComponent::~TrackListComponent()
{
    if (sequence != nullptr)
        sequence->removeListener(this);
}

void TrackListComponent::setSequence(MidiSequence* seq)
{
    cancelNameEdit();
    if (sequence != nullptr)
        sequence->removeListener(this);
    sequence = seq;
    if (sequence != nullptr)
        sequence->addListener(this);
    if (seq && seq->getNumTracks() > 0)
    {
        activeTrackIndex = 0;
        anchorTrackIndex = 0;
        selectedTrackIndices = std::views::iota(0, seq->getNumTracks()) | std::ranges::to<std::set>();
    }
    else
    {
        activeTrackIndex = -1;
        anchorTrackIndex = -1;
        selectedTrackIndices.clear();
    }
    updateSize();
    repaint();
}

void TrackListComponent::refresh()
{
    cancelNameEdit();
    bool selectionChanged = reconcileSelectionWithTracks();
    updateSize();
    repaint();
    if (selectionChanged)
        notifySelectionChanged();
}

int TrackListComponent::getActiveTrackIndex() const
{
    return activeTrackIndex;
}

void TrackListComponent::setActiveTrackIndex(int index)
{
    selectTracks(index, {index});
}

void TrackListComponent::selectTracks(int activeIndex, const std::set<int>& indices)
{
    if (!sequence || activeIndex < 0 || activeIndex >= sequence->getNumTracks())
        return;
    activeTrackIndex = activeIndex;
    anchorTrackIndex = activeIndex;
    selectedTrackIndices = indices;
    repaint();
    notifySelectionChanged();
    scrollRowIntoView(activeIndex);
}

const std::set<int>& TrackListComponent::getSelectedTrackIndices() const
{
    return selectedTrackIndices;
}

bool TrackListComponent::isTrackSelected(int index) const
{
    return selectedTrackIndices.contains(index);
}

void TrackListComponent::setSelectedTrackIndices(const std::set<int>& indices)
{
    selectedTrackIndices = indices;
    repaint();
}

void TrackListComponent::paint(juce::Graphics& g)
{
    using namespace calliope::theme;
    g.fillAll(surface::bg2);

    if (!sequence)
        return;

    for (int i = 0; i < sequence->getNumTracks(); ++i)
    {
        const auto& track = sequence->getTrack(i);
        int y = i * trackRowHeight;

        auto highlightBounds = juce::Rectangle<int>(4, y + 2, getWidth() - 8, trackRowHeight - 4).toFloat();
        if (i == activeTrackIndex)
        {
            g.setColour(surface::selection);
            g.fillRoundedRectangle(highlightBounds, radius::r2);
            g.setColour(accent::dim);
            g.drawRoundedRectangle(highlightBounds.reduced(0.5f), radius::r2, 1.0f);
        }
        else if (selectedTrackIndices.contains(i))
        {
            g.setColour(surface::hover);
            g.fillRoundedRectangle(highlightBounds, radius::r2);
        }

        g.setColour(TrackColours::getColour(i));
        g.fillRoundedRectangle(juce::Rectangle<float>(kStripeX, y + 10.0f, 3.0f, trackRowHeight - 20.0f), 1.5f);

        if (i != editingRow)
        {
            g.setColour(text::t1);
            g.setFont(font::sans(font::sizeLG));
            juce::String trackLabel =
                track.getName().empty() ? "Track " + juce::String(i + 1) : juce::String(track.getName());
            g.drawText(trackLabel, getNameLabelBounds(i), juce::Justification::centredLeft);
        }

        auto pluginBounds = getPluginLabelBounds(i);
        auto channelBounds = getChannelLabelBounds(i);

        juce::String pluginName = pluginNameForTrack ? pluginNameForTrack(i) : juce::String{};
        auto destination = track.getOutputDestination();
        juce::String labelText;
        bool labelActive = false;
        switch (destination)
        {
        case MidiTrack::OutputDestination::Plugin:
        {
            const TrackId target = sequence->resolveRouteTarget(i);
            if (target == track.getId())
            {
                labelText = juce::String::fromUTF8("\xe2\x96\xb6 ") +
                            (pluginName.isEmpty() ? juce::String("(no plugin)") : pluginName);
                labelActive = !pluginName.isEmpty();
            }
            else
            {
                const int targetIdx = sequence->indexOf(target);
                const auto& targetTrack = sequence->getTrack(targetIdx);
                juce::String targetPluginName = pluginNameForTrack ? pluginNameForTrack(targetIdx) : juce::String{};
                if (!targetPluginName.isEmpty())
                {
                    juce::String targetLabel = targetTrack.getName().empty() ? "Track " + juce::String(targetIdx + 1)
                                                                             : juce::String(targetTrack.getName());
                    labelText = juce::String::fromUTF8("\xe2\x86\x92 ") + targetLabel;
                    labelActive = true;
                }
                else
                {
                    labelText = juce::String::fromUTF8("\xe2\x86\x92 (invalid)");
                    labelActive = false;
                }
            }
            break;
        }
        case MidiTrack::OutputDestination::MidiDevice:
            labelText = juce::String::fromUTF8("\xe3\x80\xb0 MIDI");
            labelActive = true;
            break;
        case MidiTrack::OutputDestination::None:
            labelText = juce::String::fromUTF8("\xe2\x8a\x98 Off");
            labelActive = false;
            break;
        }
        auto drawCombo =
            [&](juce::Rectangle<int> b, const juce::String& txt, const juce::Font& fnt, juce::Colour txtColour)
        {
            auto rect = b.toFloat();
            g.setColour(surface::surface2);
            g.fillRoundedRectangle(rect, radius::r1);
            g.setColour(border::normal);
            g.drawRoundedRectangle(rect.reduced(0.5f), radius::r1, 1.0f);

            float cx = rect.getRight() - 9.0f;
            float cy = rect.getCentreY();
            juce::Path chevron;
            chevron.startNewSubPath(cx - 3.0f, cy - 1.5f);
            chevron.lineTo(cx, cy + 2.0f);
            chevron.lineTo(cx + 3.0f, cy - 1.5f);
            g.setColour(text::t3);
            g.strokePath(chevron, juce::PathStrokeType(1.0f));

            g.setColour(txtColour);
            g.setFont(fnt);
            g.drawText(txt, b.withTrimmedLeft(6).withTrimmedRight(14), juce::Justification::centredLeft);
        };

        drawCombo(pluginBounds, labelText, font::sans(font::sizeXS), labelActive ? text::t2 : text::t3);
        drawCombo(channelBounds, "Ch " + juce::String(track.getChannel()).paddedLeft('0', 2), font::sans(font::sizeXS),
                  text::t2);

        auto drawToggle =
            [&](juce::Rectangle<int> b, const juce::String& label, bool on, juce::Colour onFill, juce::Colour onText)
        {
            auto rect = b.toFloat();
            if (on)
            {
                g.setColour(onFill);
                g.fillRoundedRectangle(rect, radius::r1);
            }
            else
            {
                g.setColour(border::normal);
                g.drawRoundedRectangle(rect.reduced(0.5f), radius::r1, 1.0f);
            }
            g.setColour(on ? onText : text::t3);
            g.setFont(font::sans(font::sizeXS).boldened());
            g.drawText(label, b, juce::Justification::centred);
        };

        bool hasPlugin = !pluginName.isEmpty();
        drawToggle(getEditorButtonBounds(i), "e", hasPlugin, accent::soft, accent::strong);
        drawToggle(getMuteButtonBounds(i), "M", track.isMuted(), status::danger, text::t1);
        drawToggle(getSoloButtonBounds(i), "S", track.isSolo(), status::warn, surface::bg);
    }

    if (dropGap)
    {
        g.setColour(accent::base);
        g.fillRect(4, std::max(0, *dropGap * trackRowHeight - 1), getWidth() - 8, 2);
    }

    auto addBounds = getAddButtonBounds().reduced(8, 8).toFloat();
    juce::Path dashed;
    dashed.addRoundedRectangle(addBounds, radius::r2);
    juce::Path stroked;
    const float dashes[] = {4.0f, 3.0f};
    juce::PathStrokeType(1.0f).createDashedStroke(stroked, dashed, dashes, 2);
    g.setColour(border::strong);
    g.fillPath(stroked);
    g.setColour(text::t3);
    g.setFont(font::sans(font::sizeSM));
    g.drawText("+ Add Track", getAddButtonBounds(), juce::Justification::centred);
}

void TrackListComponent::mouseDown(const juce::MouseEvent& e)
{
    if (!sequence)
        return;

    if (nameEditor != nullptr)
        commitNameEdit();

    pressedRow = -1;
    selectAloneOnRelease = false;
    dropGap.reset();

    if (onRowPressed)
    {
        const int pressed = getRowIndexAt(e.y);
        if (pressed >= 0 && pressed < sequence->getNumTracks())
            onRowPressed();
    }

    if (e.mods.isPopupMenu())
    {
        int row = getRowIndexAt(e.y);
        bool onTrack = row >= 0 && row < sequence->getNumTracks();
        auto screenPos = e.getScreenPosition();
        juce::PopupMenu menu;
        if (onTrack)
        {
            const std::set<int> targets = selectedTrackIndices.contains(row) ? selectedTrackIndices : std::set{row};
            menu.addItem(targets.size() > 1 ? "Duplicate Tracks" : "Duplicate Track",
                         [this, targets]() { requestDuplicateTracks(targets); });
            menu.addItem(targets.size() > 1 ? "Delete Tracks" : "Delete Track", canRemoveTracks(targets), false,
                         [this, targets]() { requestRemoveTracks(targets); });
        }
        else
        {
            const int insertIndex =
                selectedTrackIndices.empty() ? sequence->getNumTracks() : *selectedTrackIndices.rbegin() + 1;
            menu.addItem("Add Track", true, false,
                         [this, insertIndex]()
                         {
                             if (onInsertTrackRequested)
                                 onInsertTrackRequested(insertIndex);
                         });
        }
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({screenPos.x, screenPos.y, 1, 1}));
        return;
    }

    if (getAddButtonBounds().contains(e.x, e.y))
    {
        if (onAddTrackRequested)
            onAddTrackRequested();
        return;
    }

    int row = getRowIndexAt(e.y);
    if (row < 0 || row >= sequence->getNumTracks())
        return;

    if (getMuteButtonBounds(row).contains(e.x, e.y))
    {
        toggleMuted(row);
        return;
    }

    if (getSoloButtonBounds(row).contains(e.x, e.y))
    {
        toggleSolo(row, e.mods.isAltDown());
        return;
    }

    if (getEditorButtonBounds(row).contains(e.x, e.y))
    {
        if (onEditorButtonClicked)
            onEditorButtonClicked(row);
        return;
    }

    if (getPluginLabelBounds(row).contains(e.x, e.y))
    {
        if (onPluginLabelClicked)
            onPluginLabelClicked(row);
        return;
    }

    if (getChannelLabelBounds(row).contains(e.x, e.y))
    {
        if (onChannelLabelClicked)
            onChannelLabelClicked(row);
        return;
    }

    pressRow(row, e.mods);
}

void TrackListComponent::pressRow(int row, const juce::ModifierKeys& mods)
{
    const auto press = pressTrackRow({selectedTrackIndices, activeTrackIndex, anchorTrackIndex}, row,
                                     mods.isCommandDown(), mods.isShiftDown());
    selectedTrackIndices = press.selection.selected;
    activeTrackIndex = press.selection.active;
    anchorTrackIndex = press.selection.anchor;
    selectAloneOnRelease = press.selectAloneOnRelease;
    dropGap.reset();
    pressedRow = row;
    repaint();
    notifySelectionChanged();
}

void TrackListComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (!sequence || pressedRow < 0 || !selectedTrackIndices.contains(pressedRow) || !e.mouseWasDraggedSinceMouseDown())
        return;

    selectAloneOnRelease = false;
    beginDragAutoRepeat(40);
    if (auto* viewport = findParentComponentOfClass<juce::Viewport>())
    {
        const auto inViewport = viewport->getLocalPoint(this, e.getPosition());
        viewport->autoScroll(inViewport.x, inViewport.y, 20, 10);
    }

    const int gap = getGapAt(e.y);
    const auto shownGap = movesSelectedTracks(gap) ? std::optional{gap} : std::nullopt;
    if (shownGap != dropGap)
    {
        dropGap = shownGap;
        repaint();
    }
}

void TrackListComponent::mouseUp(const juce::MouseEvent&)
{
    const auto gap = std::exchange(dropGap, std::nullopt);
    if (selectAloneOnRelease)
    {
        releaseRowPress();
        return;
    }

    pressedRow = -1;
    if (gap)
    {
        repaint();
        if (onMoveTracksRequested)
            onMoveTracksRequested(selectedTrackIndices, *gap);
    }
}

void TrackListComponent::releaseRowPress()
{
    const int row = std::exchange(pressedRow, -1);
    if (!std::exchange(selectAloneOnRelease, false))
        return;

    activeTrackIndex = row;
    anchorTrackIndex = row;
    selectedTrackIndices = {row};
    repaint();
    notifySelectionChanged();
}

TrackRowSelection TrackListComponent::getRowSelection() const
{
    return {selectedTrackIndices, activeTrackIndex, anchorTrackIndex};
}

void TrackListComponent::applyRowSelection(const TrackRowSelection& selection)
{
    const bool changed = selection.selected != selectedTrackIndices || selection.active != activeTrackIndex;
    selectedTrackIndices = selection.selected;
    activeTrackIndex = selection.active;
    anchorTrackIndex = selection.anchor;
    if (changed)
    {
        repaint();
        notifySelectionChanged();
    }
    scrollRowIntoView(selection.active);
}

void TrackListComponent::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (!sequence || e.mods.isPopupMenu())
        return;

    int row = getRowIndexAt(e.y);
    if (row < 0 || row >= sequence->getNumTracks())
        return;

    if (getNameLabelBounds(row).contains(e.x, e.y))
        beginEditingName(row);
}

bool TrackListComponent::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress('M') || key == juce::KeyPress('S'))
    {
        if (sequence && activeTrackIndex >= 0)
        {
            if (key == juce::KeyPress('M'))
                toggleMuted(activeTrackIndex);
            else
                toggleSolo(activeTrackIndex);
        }
        return true;
    }

    if (key == juce::KeyPress::F2Key)
    {
        if (sequence && activeTrackIndex >= 0)
        {
            scrollRowIntoView(activeTrackIndex);
            beginEditingName(activeTrackIndex);
        }
        return true;
    }

    if (key == juce::KeyPress('D', juce::ModifierKeys::commandModifier, 0))
    {
        if (sequence)
            requestDuplicateTracks(selectedTrackIndices);
        return true;
    }

    if (key == juce::KeyPress(juce::KeyPress::deleteKey, juce::ModifierKeys::shiftModifier, 0) ||
        key == juce::KeyPress(juce::KeyPress::backspaceKey, juce::ModifierKeys::shiftModifier, 0))
    {
        if (removeKeyUsedElsewhere)
            return true;
        if (onRemoveKeyPressed && onRemoveKeyPressed())
        {
            removeKeyUsedElsewhere = true;
            return true;
        }
        if (sequence)
            requestRemoveTracks(selectedTrackIndices);
        return true;
    }

    const bool extends = key == juce::KeyPress(juce::KeyPress::upKey, juce::ModifierKeys::shiftModifier, 0) ||
                         key == juce::KeyPress(juce::KeyPress::downKey, juce::ModifierKeys::shiftModifier, 0);
    if (!extends && key != juce::KeyPress::upKey && key != juce::KeyPress::downKey)
        return false;
    if (!sequence || activeTrackIndex < 0)
        return true;

    const bool isUp = key.getKeyCode() == juce::KeyPress::upKey;
    const int next = juce::jlimit(0, sequence->getNumTracks() - 1, activeTrackIndex + (isUp ? -1 : 1));
    const auto previousSelection = selectedTrackIndices;
    const int previousActive = activeTrackIndex;
    if (extends)
    {
        selectRangeTo(next);
    }
    else
    {
        activeTrackIndex = next;
        anchorTrackIndex = next;
        selectedTrackIndices = {next};
    }
    if (selectedTrackIndices == previousSelection && activeTrackIndex == previousActive)
        return true;

    repaint();
    notifySelectionChanged();
    scrollRowIntoView(next);
    return true;
}

void TrackListComponent::forgetRemoveKeyOnceReleased()
{
    if (!juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::deleteKey) &&
        !juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::backspaceKey))
        removeKeyUsedElsewhere = false;
}

bool TrackListComponent::keyStateChanged(bool isKeyDown)
{
    if (!isKeyDown)
        forgetRemoveKeyOnceReleased();
    return false;
}

// The key may have been released while another component had the focus.
void TrackListComponent::focusGained(FocusChangeType)
{
    forgetRemoveKeyOnceReleased();
}

void TrackListComponent::notesChanged(int)
{
    updateSize();
    repaint();
}
void TrackListComponent::tracksChanged()
{
    updateSize();
    repaint();
}

int TrackListComponent::getRowIndexAt(int y) const
{
    return y / trackRowHeight;
}

int TrackListComponent::getGapAt(int y) const
{
    return juce::jlimit(0, sequence->getNumTracks(), (y + trackRowHeight / 2) / trackRowHeight);
}

bool TrackListComponent::movesSelectedTracks(int gap) const
{
    return !TrackOrder::isIdentity(TrackOrder::moveTogether(sequence->getNumTracks(), selectedTrackIndices, gap));
}

juce::Rectangle<int> TrackListComponent::getEditorButtonBounds(int rowIndex) const
{
    int y = rowIndex * trackRowHeight;
    return {kContentLeft, y + kRow1Y, kButtonSize, kButtonSize};
}

juce::Rectangle<int> TrackListComponent::getMuteButtonBounds(int rowIndex) const
{
    int y = rowIndex * trackRowHeight;
    return {kContentLeft + (kButtonSize + kButtonGap), y + kRow1Y, kButtonSize, kButtonSize};
}

juce::Rectangle<int> TrackListComponent::getSoloButtonBounds(int rowIndex) const
{
    int y = rowIndex * trackRowHeight;
    return {kContentLeft + 2 * (kButtonSize + kButtonGap), y + kRow1Y, kButtonSize, kButtonSize};
}

juce::Rectangle<int> TrackListComponent::getNameLabelBounds(int rowIndex) const
{
    int y = rowIndex * trackRowHeight;
    int x = getSoloButtonBounds(rowIndex).getRight() + 8;
    int width = juce::jmax(0, getWidth() - kRightPad - x);
    return {x, y + kRow1Y, width, kButtonSize};
}

juce::Rectangle<int> TrackListComponent::getPluginLabelBounds(int rowIndex) const
{
    int y = rowIndex * trackRowHeight;
    int maxRight = getWidth() - kRightPad;
    int width = kOutputWidth;
    if (kContentLeft + width + kComboGap + kChannelWidth > maxRight)
        width = juce::jmax(30, maxRight - kContentLeft - kComboGap - kChannelWidth);
    return {kContentLeft, y + kRow2Y, width, kRow2H};
}

juce::Rectangle<int> TrackListComponent::getChannelLabelBounds(int rowIndex) const
{
    int y = rowIndex * trackRowHeight;
    int x = getPluginLabelBounds(rowIndex).getRight() + kComboGap;
    return {x, y + kRow2Y, kChannelWidth, kRow2H};
}

juce::Rectangle<int> TrackListComponent::getAddButtonBounds() const
{
    int numTracks = sequence ? sequence->getNumTracks() : 0;
    int y = numTracks * trackRowHeight;
    return {0, y, getWidth(), addButtonRowHeight};
}

void TrackListComponent::updateSize()
{
    int numTracks = sequence ? sequence->getNumTracks() : 0;
    int requiredHeight = TrackRowMetrics::rowsHeight(numTracks);
    setSize(getWidth(), juce::jmax(requiredHeight, getParentHeight()));
}

void TrackListComponent::scrollRowIntoView(int rowIndex)
{
    auto* viewport = findParentComponentOfClass<juce::Viewport>();
    if (viewport == nullptr)
        return;

    const int rowTop = rowIndex * trackRowHeight;
    const int rowBottom = rowTop + trackRowHeight;
    const int viewY = viewport->getViewPositionY();
    if (rowTop < viewY)
        viewport->setViewPosition(viewport->getViewPositionX(), rowTop);
    else if (rowBottom > viewY + viewport->getViewHeight())
        viewport->setViewPosition(viewport->getViewPositionX(), rowBottom - viewport->getViewHeight());
}

void TrackListComponent::toggleMuted(int row)
{
    const bool newMuted = !sequence->getTrack(row).isMuted();
    MidiSequence::ChangeBatch batch(*sequence);
    if (selectedTrackIndices.contains(row))
    {
        for (int idx : selectedTrackIndices)
            if (idx >= 0 && idx < sequence->getNumTracks())
                sequence->setTrackMuted(idx, newMuted);
    }
    else
    {
        sequence->setTrackMuted(row, newMuted);
    }
    repaint();
}

void TrackListComponent::toggleSolo(int row, bool exclusive)
{
    if (exclusive)
    {
        ExclusiveSolo::toggle(*sequence, selectedTrackIndices.contains(row) ? selectedTrackIndices : std::set{row});
        repaint();
        return;
    }

    const bool newSolo = !sequence->getTrack(row).isSolo();
    MidiSequence::ChangeBatch batch(*sequence);
    if (selectedTrackIndices.contains(row))
    {
        for (int idx : selectedTrackIndices)
            if (idx >= 0 && idx < sequence->getNumTracks())
                sequence->setTrackSolo(idx, newSolo);
    }
    else
    {
        sequence->setTrackSolo(row, newSolo);
    }
    repaint();
}

bool TrackListComponent::canRemoveTracks(const std::set<int>& indices) const
{
    return !indices.empty() && std::cmp_less(indices.size(), sequence->getNumTracks());
}

void TrackListComponent::requestDuplicateTracks(const std::set<int>& indices)
{
    if (!indices.empty() && onDuplicateTracksRequested)
        onDuplicateTracksRequested(indices);
}

void TrackListComponent::requestRemoveTracks(const std::set<int>& indices)
{
    if (canRemoveTracks(indices) && onRemoveTracksRequested)
        onRemoveTracksRequested(indices);
}

void TrackListComponent::selectRangeTo(int row)
{
    const auto press = pressTrackRow({selectedTrackIndices, activeTrackIndex, anchorTrackIndex}, row, false, true);
    selectedTrackIndices = press.selection.selected;
    activeTrackIndex = press.selection.active;
}

void TrackListComponent::notifySelectionChanged()
{
    if (onTrackSelected)
        onTrackSelected(activeTrackIndex, selectedTrackIndices);
}

bool TrackListComponent::reconcileSelectionWithTracks()
{
    int numTracks = sequence ? sequence->getNumTracks() : 0;
    auto previousSelection = selectedTrackIndices;
    int previousActive = activeTrackIndex;

    if (numTracks <= 0)
    {
        selectedTrackIndices.clear();
        activeTrackIndex = -1;
        anchorTrackIndex = -1;
    }
    else
    {
        for (auto it = selectedTrackIndices.begin(); it != selectedTrackIndices.end();)
        {
            if (*it < 0 || *it >= numTracks)
                it = selectedTrackIndices.erase(it);
            else
                ++it;
        }

        anchorTrackIndex = juce::jlimit(0, numTracks - 1, anchorTrackIndex);

        if (selectedTrackIndices.empty())
        {
            activeTrackIndex = juce::jlimit(0, numTracks - 1, activeTrackIndex);
            selectedTrackIndices.insert(activeTrackIndex);
        }
        else if (!selectedTrackIndices.contains(activeTrackIndex))
        {
            activeTrackIndex = *selectedTrackIndices.rbegin();
        }
    }

    return selectedTrackIndices != previousSelection || activeTrackIndex != previousActive;
}

void TrackListComponent::beginEditingName(int rowIndex)
{
    if (!sequence || rowIndex < 0 || rowIndex >= sequence->getNumTracks())
        return;

    cancelNameEdit();

    const auto& track = sequence->getTrack(rowIndex);
    juce::String initialText =
        track.getName().empty() ? "Track " + juce::String(rowIndex + 1) : juce::String(track.getName());

    editingRow = rowIndex;
    nameEditor = std::make_unique<TrackNameEditor>();
    nameEditor->setBounds(getNameLabelBounds(rowIndex));
    nameEditor->setFont(calliope::theme::font::sans(calliope::theme::font::sizeLG));
    nameEditor->setText(initialText, juce::dontSendNotification);
    nameEditor->setSelectAllWhenFocused(true);
    // Ending the edit destroys the editor along with these lambdas, so they copy this before ending it.
    nameEditor->onReturnKey = [this]()
    {
        auto* list = this;
        list->commitNameEdit();
        list->grabKeyboardFocus();
    };
    nameEditor->onFocusLost = [this]() { commitNameEdit(); };
    nameEditor->onEscapeKey = [this]()
    {
        auto* list = this;
        list->cancelNameEdit();
        list->grabKeyboardFocus();
    };
    nameEditor->onTabKey = [this](bool backwards)
    {
        auto* list = this;
        const int nextRow = list->editingRow + (backwards ? -1 : 1);
        list->commitNameEdit();
        if (nextRow >= 0 && nextRow < list->sequence->getNumTracks())
        {
            list->setActiveTrackIndex(nextRow);
            list->beginEditingName(nextRow);
        }
        else
        {
            list->grabKeyboardFocus();
        }
    };
    addAndMakeVisible(*nameEditor);
    nameEditor->grabKeyboardFocus();
    nameEditor->selectAll();
    repaint();
}

void TrackListComponent::commitNameEdit()
{
    if (!nameEditor || editingRow < 0)
        return;

    int row = editingRow;
    juce::String newName = nameEditor->getText().trim();

    editingRow = -1;
    auto editor = std::move(nameEditor);
    editor.reset();

    if (sequence && row < sequence->getNumTracks())
    {
        const auto& track = sequence->getTrack(row);
        const juce::String shownName =
            track.getName().empty() ? "Track " + juce::String(row + 1) : juce::String(track.getName());
        if (newName != shownName && onTrackRenamed)
            onTrackRenamed(row, newName);
    }
    repaint();
}

void TrackListComponent::cancelNameEdit()
{
    if (!nameEditor)
        return;
    editingRow = -1;
    auto editor = std::move(nameEditor);
    editor.reset();
    repaint();
}

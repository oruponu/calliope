#pragma once

#include "edit/event/NoteEdit.h"
#include "edit/event/NoteRef.h"
#include "engine/recording/RecordingLayer.h"
#include "engine/recording/RecordingLayerEditor.h"
#include "model/MidiSequence.h"
#include "model/grid/GridDivision.h"
#include "model/grid/TimelineGrid.h"
#include "session/EditableNotes.h"
#include "session/LayeredNoteEdits.h"
#include "ui/drag/NoteDragPreview.h"
#include "ui/pianoroll/DisplayedTimeline.h"
#include "ui/pianoroll/EditClipboard.h"
#include "ui/pianoroll/TimelineGeometry.h"
#include "ui/pianoroll/strips/ChordStrip.h"
#include "ui/pianoroll/strips/KeySignatureStrip.h"
#include "ui/pianoroll/strips/LoopStrip.h"
#include "ui/pianoroll/strips/RulerStrip.h"
#include "ui/pianoroll/strips/TempoTrackStrip.h"
#include "ui/pianoroll/strips/TimeSignatureStrip.h"
#include "undo/UndoHistory.h"
#include <functional>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include <set>
#include <utility>
#include <variant>
#include <vector>

class PianoRollComponent : public juce::Component, public MidiSequence::Listener, private juce::Timer
{
public:
    PianoRollComponent(UndoHistory& undoHistoryRef, EditClipboard& clipboardRef);
    ~PianoRollComponent() override;

    enum class EditMode
    {
        Edit,
        Select
    };

    void setSequence(MidiSequence* seq);
    void setPlayheadTick(double tick);
    void setRecordingLayer(const RecordingLayer* layer, RecordingLayerEditor* editor);
    void recordingLayerChanged();
    // Replaces the selected recorded notes with where the "Record" step added them.
    void recordedNotesCommitted(const std::map<int, NoteRef>& committed);
    void setEditMode(EditMode mode);
    EditMode getEditMode() const;
    void setLoopRegion(bool enabled, int startTick, int endTick);

    std::function<void(int startTick, int endTick)> onLoopRegionChanged;
    std::function<void(int tick)> onPlayheadMoved;
    std::function<void(const std::set<NoteRef>& selected)> onNoteSelectionChanged;
    std::function<void(const MidiNote&)> onNotePreview;
    std::function<void(const MidiNote&)> onNotePreviewEnd;
    std::function<void(const NoteDragPreview&)> onNoteDragPreviewChanged;
    // Called when a timeline strip item or, through setSelectedNotes, a note becomes selected.
    std::function<void()> onSelectionTaken;
    std::function<void(juce::Point<int> screenPosition)> onNoteMenuRequested;
    std::function<void(juce::Point<int> screenPosition)> onEmptyAreaMenuRequested;
    std::function<void(int startTick, int noteNumber)> onScrollToNote;
    std::function<void(int deltaY)> onScrollVertical;
    std::function<void(int deltaX)> onScrollHorizontal;
    std::function<void()> onZoomChanged;
    std::function<void(const juce::MouseEvent&, const juce::MouseWheelDetails&)> onRulerWheel;
    std::function<void(const juce::MouseEvent&, int deltaY)> onRulerDrag;

    void setSelectedTracks(int activeIndex, const std::set<int>& selectedIndices);
    void setSelectedNotes(const std::set<NoteRef>& notes);
    void clearSelection();
    int getActiveTrackIndex() const;

    // Deletes the first selection found among the tempo, time signature, key and chord strips, otherwise the notes.
    // Returns whether anything was selected.
    bool deleteSelection();
    void deleteSelectedNotes();
    void copySelectedNotes();
    void cutSelectedNotes();
    void pasteNotes(int atTick);
    void selectAllNotes();
    void nudgeSelectedNotesPitch(int deltaNote);
    void nudgeSelectedNotesTime(int deltaTick);
    void deleteSelectedTempoPoints();
    void deleteSelectedTimeSignatures();
    void deleteSelectedKeySignatures();
    void deleteSelectedChords();
    bool duplicateSelectedNotesWithPitchOffset(int deltaNote);
    void moveSelectionToAdjacentNote(int direction);
    void copySelection();
    void cutSelection();
    void paste(int atTick);
    bool hasSelection() const
    {
        return !selectedNotes.empty() || tempoStrip.hasSelection() || timeSigStrip.hasSelection() ||
               keyStrip.hasSelection() || chordStrip.hasSelection();
    }
    bool hasClipboardContent() const
    {
        return clipboard.hasNotes() || clipboard.hasTempoPoints() || clipboard.hasTimeSignatures() ||
               clipboard.hasKeySignatures() || clipboard.hasChords();
    }
    bool hasSelectedNotes() const { return !selectedNotes.empty(); }
    const std::set<NoteRef>& getSelectedNotes() const { return selectedNotes; }
    std::vector<std::pair<NoteRef, MidiNote>> selectedEditableNotes() const;
    std::vector<std::pair<NoteRef, MidiNote>> editableNotesOnTracksOfSelection() const;
    void applyNoteEdits(const std::vector<NoteEdit>& edits, const juce::String& transactionName);
    void quantizeSelectedNotes();
    bool hasNotesInActiveTrack() const;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void moved() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void modifierKeysChanged(const juce::ModifierKeys& modifiers) override;
    bool keyPressed(const juce::KeyPress& key) override;

    static constexpr int keyboardWidth = 72;
    static constexpr int defaultNoteHeight = 14;
    static constexpr int defaultBeatWidth = 80;
    static constexpr int totalNotes = 128;
    static constexpr int snapTicks = 480;
    static constexpr int loopStripHeight = LoopStrip::height;
    static constexpr int rulerHeight = RulerStrip::height;
    static constexpr int tempoTrackHeight = TempoTrackStrip::height;
    static constexpr int timeSignatureTrackHeight = TimeSignatureStrip::height;
    static constexpr int keySignatureTrackHeight = KeySignatureStrip::height;
    static constexpr int chordTrackHeight = ChordStrip::height;
    static constexpr int gridTopOffset = loopStripHeight + rulerHeight + tempoTrackHeight + timeSignatureTrackHeight +
                                         keySignatureTrackHeight + chordTrackHeight;
    static constexpr int resizeEdgeWidth = 6;

    static constexpr int minBeatWidth = 4;
    static constexpr int maxBeatWidth = 400;
    static constexpr int minNoteHeight = 4;
    static constexpr int maxNoteHeight = 40;

    int noteHeight = defaultNoteHeight;
    int beatWidth = defaultBeatWidth;

    void setBeatWidth(int w);
    void setNoteHeight(int h);
    int getBeatWidth() const { return beatWidth; }
    int getNoteHeight() const { return noteHeight; }

    void setGridDivision(GridDivision division);
    void setSnapEnabled(bool enabled);

    int tickToX(int tick) const;
    int noteToY(int noteNumber) const;
    int xToTick(int x) const;
    int yToNote(int y) const;
    int getContentBeats() const { return contentBeats; }
    void updateSize();
    void extendContent();

private:
    void notesChanged(int trackIndex) override;
    void tracksChanged() override;
    void tempoChanged() override;
    void timelineMetadataChanged() override;
    void sequenceReset() override;
    void updateStripPositions();
    void repaintStrips();

    void drawKeyboard(juce::Graphics& g);
    void drawGrid(juce::Graphics& g);
    void drawNotes(juce::Graphics& g);
    void drawRecordingLayer(juce::Graphics& g);
    void drawRecordedNote(juce::Graphics& g, const juce::Rectangle<int>& clip, const MidiNote& note,
                          juce::Colour trackColour, bool isSelected);
    void drawActiveTrackNote(juce::Graphics& g, const juce::Rectangle<int>& clip, const MidiNote& note,
                             juce::Colour baseColour, bool isSelected, bool isDrum);
    EditableNotes editableNotes() const;
    MidiNote noteAt(const NoteRef& ref) const;
    LayeredNoteEdits noteEdits();
    MidiNote displayedNote(const NoteRef& ref) const;
    MidiNote displayedNote(const NoteRef& ref, MidiNote note) const;
    void drawMoveGhosts(juce::Graphics& g);
    void drawPlayhead(juce::Graphics& g);
    void drawLoopRegion(juce::Graphics& g);

    // Notes are drawn at least 2 px wide so that short notes, zoomed out or just pressed, stay visible and can be
    // grabbed.
    int noteWidth(int durationTicks) const;
    TimelineGrid timelineGrid() const;
    // The grid that mouse edits land on: timelineGrid() while snapping, otherwise every tick.
    TimelineGrid snapGrid(const juce::ModifierKeys& mods) const;

    enum class ResizeEdge
    {
        None,
        Left,
        Right
    };

    NoteRef hitTestNote(int x, int y) const;
    int keyboardNoteAtPosition(int x, int y) const;
    ResizeEdge edgeAt(int x, const MidiNote& note) const;

    int getKeyboardLeft() const;
    int getRulerTop() const;

    static bool isBlackKey(int noteNumber);

    TimelineGeometry geometry{keyboardWidth};
    DisplayedTimeline displayedTimeline;
    MidiSequence* sequence = nullptr;
    const RecordingLayer* recordingLayer = nullptr;
    RecordingLayerEditor* recordingEditor = nullptr;
    UndoHistory& undoHistory;
    double playheadTick = 0.0;
    std::set<int> selectedTrackIndices = {0};
    int activeTrackIndex = 0;

    bool isNoteSelected(const NoteRef& ref) const;
    std::vector<MidiNote> collectSelectedNotes() const;
    // Needs a non-empty selection.
    NoteRef selectionAnchor() const;
    void clearNoteSelection();
    void clearTempoSelection();
    void clearTimeSignatureSelection();
    void clearKeySignatureSelection();
    void clearChordSelection();
    void drawRubberBand(juce::Graphics& g);
    std::vector<NoteRef> findNotesInRect(const juce::Rectangle<int>& rect) const;

    static EditMode swapTool(EditMode mode);
    void updateEffectiveEditMode();

    EditMode editMode = EditMode::Select;
    EditMode baseEditMode = EditMode::Select;
    bool toolSwapActive = false;
    bool altKeyDown = false;
    bool altDuplicateDone = false;
    NoteRef selectedNote;
    std::set<NoteRef> selectedNotes;

    struct ResizeTarget
    {
        NoteRef ref;
        int startTick = 0;
        int duration = 0;
        int previewStartTick = 0;
        int previewDuration = 0;
    };

    struct MoveTarget
    {
        NoteRef ref;
        int startTick = 0;
        int noteNumber = 0;
        // At the grab; a held note dropped at the playhead or later ends with this length.
        int duration = 0;
    };

    struct Idle
    {
    };
    struct KeyboardPreviewing
    {
    };
    struct RubberBand
    {
        juce::Point<int> start;
        juce::Rectangle<int> rect;
    };
    // A Shift-press on a note's edge: a drag resizes, a click toggles the note's selection.
    struct PendingResize
    {
        NoteRef hit;
        ResizeEdge edge = ResizeEdge::None;
    };
    struct Resizing
    {
        std::vector<ResizeTarget> targets;
        ResizeEdge edge = ResizeEdge::None;
        int anchorStartTick = 0;
        int anchorEndTick = 0;
    };
    struct Creating
    {
        int trackIndex = -1;
        MidiNote note;
        int previewDuration = 0;
    };
    struct Moving
    {
        std::vector<MoveTarget> targets;
        int anchorStartTick = 0;
        int dragStartTick = 0;
        int dragStartNote = 0;
        int deltaTick = 0;
        int deltaNote = 0;
    };

    std::variant<Idle, KeyboardPreviewing, RubberBand, PendingResize, Resizing, Creating, Moving> drag;
    void resetNoteDrag();
    void toggleNoteSelection(const NoteRef& ref);
    void cancelEditDrag();
    void pruneRecordedRefs();
    void beginResize(const NoteRef& hit, ResizeEdge edge);
    void beginMove(const NoteRef& anchor, const juce::MouseEvent& e);
    NoteDragPreview dragPreview() const;
    // Only a changed preview is sent, so an idle piano roll never clears the controller lane's.
    void publishDragPreview();
    NoteDragPreview publishedPreview;
    int contentBeats = 0;

    EditClipboard& clipboard;
    LoopStrip loopStrip{geometry, displayedTimeline};
    RulerStrip ruler{geometry, displayedTimeline};
    TempoTrackStrip tempoStrip{geometry, displayedTimeline, clipboard, undoHistory};
    TimeSignatureStrip timeSigStrip{geometry, displayedTimeline, clipboard, undoHistory};
    KeySignatureStrip keyStrip{geometry, displayedTimeline, clipboard, undoHistory};
    ChordStrip chordStrip{geometry, displayedTimeline, clipboard, undoHistory};

    MidiNote previewNote;
    bool isPreviewing = false;
    void startNotePreview(const MidiNote& note);
    void stopNotePreview();
    void timerCallback() override;
    static constexpr int previewHoldMs = 300;

    bool loopEnabled = false;
    int loopStartTick = 0;
    int loopEndTick = 0;
};

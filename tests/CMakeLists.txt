juce_add_console_app(CalliopeTests)

target_sources(CalliopeTests PRIVATE
    ${PROJECT_SOURCE_DIR}/src/audio/ClickVoice.cpp
    ${PROJECT_SOURCE_DIR}/src/document/AutoSavePolicy.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/chase/Chase.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/chase/ChaseTracker.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/metronome/CountIn.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/metronome/MetronomeClicks.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/playback/MidiMessages.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/playback/PlaybackProcessor.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/playback/PlaybackSnapshot.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/playhead/PlayheadFeed.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/playhead/PlayheadPosition.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/playhead/ToPositionInfo.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/playhead/TransportPlayHead.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/recording/InputQuantize.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/recording/RecordingInbox.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/recording/TakeBuilder.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/render/ExportScope.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/render/MixdownRenderer.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/render/RenderEventScheduler.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/render/RenderTimeline.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/render/TailTracker.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/thru/ThruRouter.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/thru/ThruTarget.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/transport/PlaybackClock.cpp
    ${PROJECT_SOURCE_DIR}/src/io/audio/WavFileWriter.cpp
    ${PROJECT_SOURCE_DIR}/src/io/project/ProjectFileIO.cpp
    ${PROJECT_SOURCE_DIR}/src/io/project/ProjectXmlReader.cpp
    ${PROJECT_SOURCE_DIR}/src/io/project/ProjectXmlWriter.cpp
    ${PROJECT_SOURCE_DIR}/src/io/project/RecoveryFileIO.cpp
    ${PROJECT_SOURCE_DIR}/src/io/project/XmlFieldReader.cpp
    ${PROJECT_SOURCE_DIR}/src/io/project/XmlNumberText.cpp
    ${PROJECT_SOURCE_DIR}/src/io/smf/MetaText.cpp
    ${PROJECT_SOURCE_DIR}/src/io/smf/MidiFileIO.cpp
    ${PROJECT_SOURCE_DIR}/src/plugin/PluginSyncPlan.cpp
    ${PROJECT_SOURCE_DIR}/src/session/ActiveClips.cpp
    ${PROJECT_SOURCE_DIR}/src/session/EditableNotes.cpp
    ${PROJECT_SOURCE_DIR}/src/session/LayeredNoteEdits.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/arrangement/ClipSelection.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/arrangement/LaneClipHits.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/arrangement/LaneOverview.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/eventlist/EditableRows.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/eventlist/EventListItems.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/eventlist/EventListPosition.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/eventlist/LengthText.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/eventlist/MetaEventDescription.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/eventlist/ValueText.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/export/AudioExportTexts.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/noteedit/NoteEditValueText.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/noteedit/NoteLengthPresets.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/pianoroll/ClipScrollTarget.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/pianoroll/ContentBeats.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/time/TimeRangeInput.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/tracklist/TrackRowSelection.cpp
    ${PROJECT_SOURCE_DIR}/src/undo/UndoHistory.cpp
)

target_sources(CalliopeTests PRIVATE
    audio/ClickVoiceTests.cpp
    audio/MetronomeVolumeTests.cpp
    document/AutoSavePolicyTests.cpp
    edit/clip/ClipCreationTests.cpp
    edit/clip/ClipPlacementTests.cpp
    edit/controller/ChannelEventEditsTests.cpp
    edit/controller/ControllerPointAddTests.cpp
    edit/controller/ControllerPointClipboardTests.cpp
    edit/controller/ControllerPointDeleteTests.cpp
    edit/controller/ControllerPointMoveTests.cpp
    edit/controller/ControllerPointSelectAllTests.cpp
    edit/controller/ControllerPointValueTests.cpp
    edit/controller/ProgramChangeEditsTests.cpp
    edit/controller/ProgramChangeGroupTests.cpp
    edit/controller/ProgramChangePointTests.cpp
    edit/event/NoteAdjacentLineTests.cpp
    edit/event/NoteClampShiftTests.cpp
    edit/event/NoteEndResizeTests.cpp
    edit/event/NoteFieldEditTests.cpp
    edit/event/NoteLegatoTests.cpp
    edit/event/NoteLengthEditTests.cpp
    edit/event/NoteQuantizeTests.cpp
    edit/event/NoteRelocationsTests.cpp
    edit/event/NoteShiftTests.cpp
    edit/event/NoteStartResizeTests.cpp
    edit/event/NoteTransposeTests.cpp
    edit/event/NoteVelocityEditTests.cpp
    edit/harmony/ChordAddSpanTests.cpp
    edit/harmony/ChordAddTests.cpp
    edit/harmony/ChordDeleteTests.cpp
    edit/harmony/ChordMoveTests.cpp
    edit/harmony/ChordPasteTests.cpp
    edit/harmony/ChordResizeTests.cpp
    edit/harmony/ChordStartResizeTests.cpp
    edit/harmony/KeySignatureDeleteTests.cpp
    edit/harmony/KeySignatureMoveTests.cpp
    edit/harmony/KeySignaturePasteTests.cpp
    edit/time/DeleteTimeTests.cpp
    edit/time/InsertSilenceTests.cpp
    edit/time/LineCrossingsTests.cpp
    edit/timeline/TempoDeleteTests.cpp
    edit/timeline/TempoMoveTests.cpp
    edit/timeline/TempoPasteTests.cpp
    edit/timeline/TimeSignatureDeleteTests.cpp
    edit/timeline/TimeSignatureMoveTests.cpp
    edit/timeline/TimeSignaturePasteTests.cpp
    edit/track/ExclusiveSoloTests.cpp
    edit/track/NewTrackTests.cpp
    edit/track/TrackDuplicationTests.cpp
    engine/chase/ChaseTests.cpp
    engine/metronome/CountInBarsTests.cpp
    engine/metronome/CountInTests.cpp
    engine/metronome/MetronomeClicksTests.cpp
    engine/playback/MidiMessagesTests.cpp
    engine/playback/PlaybackProcessorTests.cpp
    engine/playback/PlaybackSnapshotTests.cpp
    engine/playhead/PlayheadPositionTests.cpp
    engine/playhead/SeqLockTests.cpp
    engine/playhead/SingleReaderHandoffTests.cpp
    engine/playhead/ToPositionInfoTests.cpp
    engine/playhead/TransportPlayHeadTests.cpp
    engine/recording/InputQuantizeTests.cpp
    engine/recording/RecordingInboxTests.cpp
    engine/recording/TakeBuilderTests.cpp
    engine/render/ExportScopeTests.cpp
    engine/render/MixdownRendererTests.cpp
    engine/render/RenderEventSchedulerTests.cpp
    engine/render/RenderTimelineTests.cpp
    engine/render/TailTrackerTests.cpp
    engine/thru/ThruRouterTests.cpp
    engine/thru/ThruTargetTests.cpp
    engine/transport/PlaybackClockTests.cpp
    io/audio/WavFileWriterTests.cpp
    io/project/ProjectFileIOTests.cpp
    io/project/ProjectXmlReadTests.cpp
    io/project/ProjectXmlRoundTripTests.cpp
    io/project/RecoveryFileIOTests.cpp
    io/project/XmlNumberTextTests.cpp
    io/smf/MidiFileLoadTests.cpp
    io/smf/MidiFileRoundTripTests.cpp
    model/DefaultTimelineTests.cpp
    model/MidiSequenceClipTests.cpp
    model/MidiSequenceNotificationTests.cpp
    model/RouteTargetTests.cpp
    model/SequenceContentsRulesTests.cpp
    model/TimedContentsTests.cpp
    model/TimelineLookupTests.cpp
    model/TrackIdTests.cpp
    model/TrackOrderTests.cpp
    model/clip/ClipCoverageTests.cpp
    model/clip/ClipFlatteningTests.cpp
    model/clip/MidiClipTests.cpp
    model/controller/ControllerKindTests.cpp
    model/controller/ControllerLineValueTests.cpp
    model/controller/ControllerPointConversionTests.cpp
    model/controller/ControllerRampsTests.cpp
    model/event/ChannelVoiceStatusTests.cpp
    model/grid/GridDivisionTests.cpp
    model/grid/TimelineGridTests.cpp
    model/harmony/ChordChangeListTests.cpp
    model/harmony/ChordChangeTests.cpp
    model/harmony/ChordValueTests.cpp
    model/harmony/KeySignatureChangeListTests.cpp
    model/harmony/KeySignatureValueTests.cpp
    model/notation/ChordSymbolTests.cpp
    model/notation/GmProgramsTests.cpp
    model/notation/KeySignatureNameTests.cpp
    model/notation/NoteNameTests.cpp
    model/notation/SysExHexTests.cpp
    model/timeline/BarBeatTickTests.cpp
    model/timeline/TempoChangeListTests.cpp
    model/timeline/TickSecondsTests.cpp
    model/timeline/TimeSignatureChangeListTests.cpp
    plugin/PluginSyncPlanTests.cpp
    plugin/RetiredStateStoreTests.cpp
    session/ActiveClipsTests.cpp
    session/EditableNotesTests.cpp
    session/LayeredNoteEditsTests.cpp
    ui/arrangement/ClipSelectionTests.cpp
    ui/arrangement/LaneClipHitsTests.cpp
    ui/arrangement/LaneOverviewTests.cpp
    ui/eventlist/EditableRowsTests.cpp
    ui/eventlist/EventListItemsTests.cpp
    ui/eventlist/EventListPositionTests.cpp
    ui/eventlist/LengthTextTests.cpp
    ui/eventlist/MetaEventDescriptionTests.cpp
    ui/eventlist/RowSelectionTests.cpp
    ui/eventlist/ValueTextTests.cpp
    ui/export/AudioExportTextsTests.cpp
    ui/noteedit/NoteEditDialogSetupTests.cpp
    ui/noteedit/NoteEditValueTextTests.cpp
    ui/noteedit/NoteLengthPresetsTests.cpp
    ui/pianoroll/ClipScrollTargetTests.cpp
    ui/pianoroll/ContentBeatsTests.cpp
    ui/pianoroll/ControllerLaneScaleTests.cpp
    ui/pianoroll/DragValueTipTests.cpp
    ui/pianoroll/EditClipboardTests.cpp
    ui/pianoroll/GridItemIdsTests.cpp
    ui/pianoroll/NoteMenuSelectionTests.cpp
    ui/pianoroll/ProgramBrowserStateTests.cpp
    ui/pianoroll/TimelineGeometryTests.cpp
    ui/pianoroll/VelocityBarGrabTests.cpp
    ui/pianoroll/VelocityBarSelectionTests.cpp
    ui/pianoroll/strips/IndexSelectionTests.cpp
    ui/pianoroll/strips/RangeSelectGestureTests.cpp
    ui/time/TimeRangeInputTests.cpp
    ui/tracklist/TrackListRowsHeightTests.cpp
    ui/tracklist/TrackRowSelectionTests.cpp
    undo/ReplaceTimedContentsActionTests.cpp
    undo/SavePointTrackerTests.cpp
    undo/UndoHistoryTests.cpp
    undo/event/ClipEditsTests.cpp
    undo/event/MoveEventActionTests.cpp
    undo/event/NoteActionClipTests.cpp
    undo/event/PlaceNotesActionTests.cpp
    undo/event/PointActionClipTests.cpp
    undo/event/RecordTakeActionTests.cpp
    undo/event/ReplaceEventsActionTests.cpp
    undo/track/TrackActionTests.cpp
)

target_include_directories(CalliopeTests PRIVATE
    ${PROJECT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(CalliopeTests PRIVATE cxx_std_23)

target_compile_definitions(CalliopeTests PRIVATE
    JUCE_USE_CURL=0
)

target_link_libraries(CalliopeTests PRIVATE
    CalliopeEdit
    Catch2::Catch2WithMain
    juce::juce_audio_basics
    juce::juce_audio_formats
    juce::juce_data_structures
)

if(NOT WIN32)
    target_link_libraries(CalliopeTests PRIVATE Iconv::Iconv)
endif()

include(Catch)
catch_discover_tests(CalliopeTests)

add_dependencies(CalliopeTests CalliopeIncludeDirections CalliopeHeaderCheck)

set(INCLUDE_DIRECTIONS_SCRIPT ${PROJECT_SOURCE_DIR}/cmake/CheckIncludeDirections.cmake)
set(INCLUDE_DIRECTIONS_FIXTURES ${CMAKE_CURRENT_SOURCE_DIR}/include-directions)

# A fixture passes when the check reports expectedOutput, or succeeds when expectedOutput is empty.
function(add_include_directions_fixture name expectedOutput)
    add_test(NAME include-directions-${name}
        COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${INCLUDE_DIRECTIONS_FIXTURES}/${name}/src
            -DRULES=${INCLUDE_DIRECTIONS_FIXTURES}/rules.cmake -P ${INCLUDE_DIRECTIONS_SCRIPT})
    if(expectedOutput)
        set_tests_properties(include-directions-${name} PROPERTIES PASS_REGULAR_EXPRESSION "${expectedOutput}")
    endif()
endfunction()

add_include_directions_fixture(allowed "")
add_include_directions_fixture(layer-violation "low/a/A\\.h includes \"high/H\\.h\" \\(low/a -> high\\)")
add_include_directions_fixture(folder-violation "low/a/A\\.mm includes \"low/b/B\\.h\" \\(low/a -> low/b\\)")
add_include_directions_fixture(angle-violation "low/a/A\\.h includes \"high/H\\.h\" \\(low/a -> high\\)")
add_include_directions_fixture(relative-violation "low/L\\.cpp includes \"a/A\\.h\" \\(relative to the including file\\)")
add_include_directions_fixture(dot-relative-violation
    "low/b/B\\.h includes \"\\.\\./a/A\\.h\" \\(relative to the including file\\)")
add_include_directions_fixture(strict-root-file "file outside every layer: Root\\.h")
add_include_directions_fixture(strict-unruled-layer "layer without a rule: other")
add_include_directions_fixture(strict-unruled-folder "folder without a rule: low/c")

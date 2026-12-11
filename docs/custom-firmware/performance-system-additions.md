# Performance System Additions

**Status:** The changes recorded here are merged into the custom firmware through PRs #13, #14, #16, and #18.
**Integration model:** Unconditional changes to the existing Performance, sequencer, editor, and audio-engine paths. No dedicated `CUSTOM_DEFINES` flag is documented for these additions.

## Scope and lineage

This document records the Performance-related additions and follow-up corrections as a connected implementation history. It does not claim that every PR is a separate user-facing feature.

| PR | Role in the lineage | Main addition |
|---|---|---|
| [#13](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/13) | Initial Performance workflow addition | Persistent per-track Performance FX opt-in and global Shift + Perform snapshot/recall |
| [#14](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/14) | Extension of #13 plus sequencer timeline change | Full snapshot/restore of 12 FX slots and track opt-ins; independent actual-pattern position counter; Performance Pattern Length becomes a local repeat cycle |
| [#16](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/16) | Consumer of #14's timeline | Pattern Editor playhead follows actual pattern position rather than Track 1's local Performance loop |
| [#18](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/18) | Compatibility correction | Restores stock-compatible gating for Performance Filter cutoff envelope/LFO refresh and stored instrument resonance |

## PR #13 — Persistent Performance FX opt-in and Shift + Perform recall

- Per-track Performance FX opt-in persists across Performance screen navigation and pattern changes.
- Pattern Play Mode remains track-owned and active outside the Performance screen, without keeping global Performance Mode or its track-length behavior active.
- Pattern Length is the only independently active global Performance FX.
- Shift + Perform works in either chord order and consumes the Perform action so the chord does not also switch track banks or open the Performance screen.
- When any track is opted in or Pattern Length is active, Shift + Perform snapshots the configuration and disables Performance FX.
- When no Performance FX are active, Shift + Perform restores a valid snapshot. If no snapshot exists, it opts all tracks in with Pattern Length disabled.
- Starting a new configuration while all FX are off invalidates the suspended snapshot.
- Active FX and MIDI CC 51–62 remain available outside the Performance screen; track-pattern CC 41–48 remain screen-dependent.
- Pattern Length is preserved when leaving Performance Mode and cleared on explicit FX shutdown or project replacement.
- Filter cutoff ownership/refresh handling was adjusted so clearing Performance cutoff ownership refreshes the underlying cutoff with the live envelope.

## PR #14 — Snapshot/restore completion and actual-pattern timeline

PR #14 extends the Shift + Perform state model:

- Preserves configured Performance FX rows while recall is pending.
- Snapshots each track's Performance FX opt-in state.
- Snapshots all 12 FX slots' selected rows and live values, including Pattern Length.
- Bypasses Pattern Length during opt-out, including its displayed row state.
- Restores FX rows and live values, the sequencer's saved Pattern Length, and saved track opt-ins on recall.
- Refreshes Performance screen values and pad indicators after recall.

It also adds a dedicated sequencer `player.patternPosition` counter independent of track-local Performance loops.

Performance Pattern Length is therefore a local repeat cycle, not the actual pattern/Song boundary. Song/sequence-switch preloading and natural pattern-end detection use the actual pattern timeline. Selection playback retains its existing boundary handling, and Pattern Break remains an independent forced boundary.

Example from the PR description: a 64-step actual pattern with Performance Pattern Length set to 16 repeats the 16-step local cycle four times before the natural pattern/Song boundary.

## PR #16 — Pattern Editor playhead

The Pattern Editor previously read Track 1's local playback position. During Performance playback, a short Performance Pattern Length could therefore make the displayed playhead loop even while the actual pattern timeline continued.

PR #16 adds `Sequencer::getPatternEditorPlayheadPosition()` and uses it in `cPatternEditor::readPatternState()`:
- During normal, Song, and Performance playback, the editor follows the actual `player.patternPosition`.
- Selection playback retains its selection-specific position behavior.
- While stopped, the existing editing-cursor behavior remains.

This is a display-position correction; it does not change sequencer playback or Performance FX timing.

## PR #18 — Performance Filter compatibility correction

PR #18 restores three stock-compatible gates:
- Cutoff-envelope updates require the instrument's own filter to be enabled.
- Cutoff-LFO refresh/reinitialization requires the instrument's own filter to be enabled.
- Stored instrument resonance is applied only when the instrument's own filter is enabled.

This preserves Performance Filter's ability to enable audio filter processing and apply its direct cutoff while retaining the stock gating of the instrument's envelope, LFO, and resonance paths.

**Changed-file note:** the GitHub PR changed-file listing and fetched PR patch contain four paths: `core/AudioEngine/mtAudioEngine.cpp`, `core/AudioEngine/mtAudioUpdateHandle.cpp`, `core/interface/patternEditor/fPatternEdit.cpp`, and `core/source/mtSequencer.h`. The two audio-engine files contain the Performance Filter gating correction. The other two contain the Pattern Editor playhead accessor/call introduced by the PR #16 lineage (the accessor returns `player.patternPosition` outside stopped/selection playback). The PR description says the synchronized-head diff contained exactly the two intended audio-engine files. For porting, treat the editor/sequencer hunks as PR #16 carry-over or synchronization content, not as new filter behavior; compare the merge commit and avoid applying those hunks twice.

## Source files by PR

### PR #13

- `core/AudioEngine/mtAudioEngine.cpp`
- `core/AudioEngine/mtAudioEngine.h`
- `core/AudioEngine/mtAudioPerformanceMode.cpp`
- `core/AudioEngine/mtAudioUpdateHandle.cpp`
- `core/FileManager/ProjectOpen.cpp`
- `core/FileManager/WorkspaceProjectLoad.cpp`
- `core/FileManager/fileManagerWorkspace.cpp`
- `core/interface/core/interface.cpp`
- `core/interface/core/interfaceInputs.cpp`
- `core/interface/performanceMode/fPerformance.cpp`
- `core/interface/performanceMode/performanceEngine.cpp`
- `core/interface/performanceMode/performanceEngine.h`
- `core/interface/performanceMode/performanceMode.h`
- `core/interface/songEditor/fSongEdit.cpp`
- `core/source/mtMidi.cpp`
- `core/source/mtSequencer.cpp`
- `core/source/mtSequencer.h`

### PR #14

- `core/interface/performanceMode/fPerformance.cpp`
- `core/interface/performanceMode/performanceEngine.cpp`
- `core/interface/performanceMode/performanceEngine.h`
- `core/interface/performanceMode/performanceMode.h`
- `core/source/mtSequencer.cpp`
- `core/source/mtSequencer.h`

### PR #16

- `core/interface/patternEditor/fPatternEdit.cpp`
- `core/source/mtSequencer.cpp`
- `core/source/mtSequencer.h`
- `core/source/mtSequencer_patternEdit.cpp`
- `core/source/quantizeSettings.h`

### PR #18

- GitHub's changed-file listing reports `core/AudioEngine/mtAudioEngine.cpp`,
  `core/AudioEngine/mtAudioUpdateHandle.cpp`,
  `core/interface/patternEditor/fPatternEdit.cpp`, and `core/source/mtSequencer.h`.
- The PR description says the synchronized-head diff contained exactly the two audio-engine files. Reconcile this discrepancy against the merge commit before porting.

The lists above are the PR changed-file records. For a precise port, compare the actual merge commits and inspect the hunks, especially where a PR was synchronized with a moving `main`.

## Dependencies and source overlap

- PR #14 extends PR #13's Shift + Perform snapshot/restore model. Port #13 before #14.
- PR #16 depends on the actual-pattern timeline introduced by #14. Port #14 before #16.
- PR #18 is a Performance Filter compatibility correction. It is related to the Performance subsystem but is not a prerequisite for the Shift + Perform snapshot or timeline mechanics.
- These changes share `mtSequencer.cpp/.h`, Performance engine files, and audio-engine files. Shared filenames are integration surfaces, not evidence that all Performance changes require all other custom features.
- Sample Instrument Modulation PR #9 also touches `mtAudioPerformanceMode.cpp` and related audio-engine files. That is source overlap; its functional prerequisite is the Sample FX instrument format from PR #8, not the Performance UI additions in #13/#14.

## Persistence and compatibility

The PR descriptions identify runtime Performance state, snapshot/restore state, and a runtime sequencer position counter. They do not describe a project-file version increment or a new serialized project field for PRs #13, #14, #16, or #18. Confirm the current source's save/load behavior during a port rather than assuming runtime state is serialized because it survives screen navigation or pattern changes.

## Validation evidence

- PR #13: firmware build was reported running; Pattern Play Mode persistence and Filter LFO cutoff response were still outstanding runtime checks in the PR description.
- PR #14: source-level integration review was reported; CI build had been queued and hardware validation was pending in the PR description.
- PR #16: no build or hardware validation was reported in its PR description.
- PR #18: PR description reports a successful synchronized-head build for Original Tracker, Tracker+, and Tracker Mini (Actions run [#45428029581](https://github.com/Fischticks/tracker_ce_CleanEdits/actions/runs/45428029581)); no automated tests were reported and hardware validation was pending.

These are historical PR records, not claims about any later user testing. Record any subsequent hardware validation separately with the tested firmware commit and device.

## Reproduction notes

1. Port PR #13's Performance ownership and Shift + Perform interaction changes first.
2. Port PR #14's snapshot completeness and independent sequencer timeline next; recheck natural boundaries, Song preloading, Pattern Break, and selection playback.
3. Port PR #16's Pattern Editor playhead consumer after the timeline accessor/state exists.
4. Port PR #18's filter gating correction against the new audio-engine cutoff/envelope/LFO paths.
5. Test Shift + Perform in both chord orders, snapshot invalidation, track opt-in persistence, Pattern Length repeat cycles, Song boundaries, Pattern Break, selection playback, playhead display, and Performance Filter behavior.
6. Reconcile the PR #18 changed-file discrepancy against its merge diff before applying it to a new upstream baseline.

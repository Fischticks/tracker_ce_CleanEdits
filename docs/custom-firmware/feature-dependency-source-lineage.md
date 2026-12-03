# Feature Dependency and Source Lineage Matrix

**Repository:** `Fischticks/tracker_ce_CleanEdits`  
**Audited source snapshot:** `main` at `9ef28755a5ca267ff9117ee1ed355d15abef43ea` (the Step Quantize integration commit)  
**Purpose:** make the custom firmware additions reproducible when a new Tracker CE version becomes the base. This is a source-porting record, not a guarantee that historical patches will apply cleanly to a changed upstream tree.

## 1. How to read this matrix

Three kinds of relationship are kept separate:

- **Hard dependency:** one implementation requires another feature's code, data structure, or integration point to compile or behave correctly.
- **Optional integration:** a feature can run without another, but exposes extra functionality when that other feature is enabled.
- **Source overlap:** two changes touch the same source file or subsystem. This alone does not mean either feature depends on the other.

"Unconditional" means the addition is integrated into the base source and is not controlled by a `CUSTOM_DEFINES` flag. "Optional" means a dedicated compile-time definition controls the feature.

## 2. Feature-level dependency matrix

| Feature / addition | Control | Hard prerequisites | Optional integration / relationship | Persistence and migration | Introduced / extended by |
|---|---|---|---|---|---|
| Pattern BPM engine | Optional: `MOD_PATTERN_BPM` (default On) | None | Pattern Settings can expose its BPM control when both flags are enabled | Pattern file v8; `rezerwa2/3`; older files initialize BPM Off | [#1](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/1) |
| Shift + Pattern: Pattern Settings | Optional: `MOD_PATTERN_SETTINGS` (default On) | None | Optional Pattern BPM integration; screen has Length/Divider without BPM engine | No new format itself; accesses pattern length/divider and optionally Pattern BPM | [#2](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/2), UI repair [#6](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/6), interaction follow-up [#10](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/10) |
| Shift + Pattern: Quantize | Optional: `MOD_SHIFT_PATTERN_QUANTIZE` (default On) | `MOD_PATTERN_SETTINGS` | Works with or without Pattern BPM; later Step Quantize and instrument-placement integration are part of this same feature | Runtime settings only; no pattern or instrument format change; reset on project load/reload and power-up | [#7](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/7), [#17](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/17), [#22](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/22), [#23](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/23) |
| Sample Playback Boundary Capture | Optional: `MOD_SAMPLE_BOUNDARY_CAPTURE` (default On) | None | Shares preview-session support with Lazy Chop; independent pending state/commit logic | No project/instrument file-format change documented | [#4](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/4) |
| Lazy Chop | Optional: `MOD_LAZY_CHOP` (default On) | None | Shares preview-session support with Boundary Capture; independent pending state/commit logic | Writes slice markers into the existing instrument slice data; no format-version change documented | [#4](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/4) |
| MIDI Slot Select | Optional: `MOD_MIDI_SLOT_SELECT` (default On) | None | Independent of the Pattern Editor/Quantize compile flags | Six-byte extension to global MIDI configuration is unconditional; `CONFIG_STRUCT_VER` unchanged; no project-file change | [#11](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/11) |
| Sample-Rate Reduction | Unconditional base addition | Existing sample-instrument audio/format path | Separate processor from Tone Filter; both introduced in the same PR | Instrument v10 / 376 bytes; v9→v10 migration | [#8](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/8) |
| Tone Filter | Unconditional base addition | Existing sample-instrument audio/format path | Separate processor from SRR; both introduced in the same PR | Shares the v10 Sample FX fields and migration | [#8](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/8) |
| Sample Instrument Modulation | Unconditional base addition | Sample Instrument Effects v10 structure from PR #8 | Extends pitch and non-amplitude LFO modulation; not a prerequisite for SRR/Tone Filter | Instrument v11 / 380 bytes; v10→v11 migration preserves Sample FX offsets/values | [#9](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/9) |
| Performance FX opt-in and Shift + Perform recall | Unconditional base addition | Existing Performance FX/Performance Mode subsystem | PR #14 extends the snapshot model; separate from sample-instrument modulation despite some shared audio files | Runtime state; no project-file version increment documented in PR #13/#14 | [#13](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/13), extended [#14](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/14) |
| Performance Pattern Length actual-pattern timeline | Unconditional base addition | PR #13 Performance state model for the combined snapshot/recall behavior | PR #16 consumes the new timeline for editor display | Runtime sequencer counter; no project-file version increment documented | [#14](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/14) |
| Pattern Editor playhead correction | Unconditional base addition | Actual-pattern timeline from PR #14 | Selection playback and stopped cursor retain their prior behavior | Runtime display state; no serialized format change documented | [#16](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/16) |
| Performance Filter stock-compatibility correction | Unconditional base correction | Existing Performance Filter/audio cutoff implementation | Related to Performance subsystem; not a prerequisite for snapshot/recall or timeline | No data-format change described | [#18](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/18) |

## 3. Dependency graph

```text
MOD_PATTERN_BPM
   └── optional UI integration ── MOD_PATTERN_SETTINGS
                                      └── hard prerequisite ── MOD_SHIFT_PATTERN_QUANTIZE

MOD_SAMPLE_BOUNDARY_CAPTURE       MOD_LAZY_CHOP
          └──── shared preview-session support ────┘
          (independent feature state; neither requires the other)

PR #8: Sample Instrument Effects
   ├── Sample-Rate Reduction
   ├── Tone Filter
   └── instrument structure v10 / 376 bytes
           └── hard format/implementation prerequisite
               PR #9: Sample Instrument Modulation
                   └── instrument structure v11 / 380 bytes

PR #13: Performance FX opt-in + Shift/Perform snapshot
   └── PR #14: snapshot completion + actual-pattern timeline
          └── PR #16: Pattern Editor playhead consumes that timeline

PR #18: Performance Filter compatibility correction
   (related Performance audio path; separate follow-up)
```

MIDI Slot Select is independent of the above custom feature chains. Its global configuration
extension is deliberately unconditional so that enabling/disabling the runtime feature does not
change the EEPROM structure.

## 4. PR lineage and touched-source map

These lists record the filenames reported as changed by the corresponding GitHub PR. They are
useful rebase anchors, not proof that the entire file belongs to a feature. Where several features
touch one file, inspect the actual hunks and current surrounding functions.

### Pattern BPM — PR #1

- `core/source/mtStructs.h`
- `core/FileManager/fileManagerPattern.cpp`
- `core/source/mtSequencer.h`
- `core/source/mtSequencer.cpp`

### Pattern Settings — PR #2; UI repair #6; interaction follow-up #10

Primary feature paths:
- `core/interface/shiftPattern/shiftPattern.h`
- `core/interface/shiftPattern/fShiftPattern.cpp`
- `core/interface/shiftPattern/gShiftPattern.cpp`
- `core/interface/core/interfaceDefs.h`
- `core/interface/core/interface.cpp`
- `core/interface/patternEditor/fPatternEdit.cpp`
- `core/interface/patternEditor/patternEditor.h`

PR #6 repairs labels/category display. PR #10 adds further Shift + Pattern control, transport,
reset, and shortcut handling. See the PRs for their complete changed-file records.

### Quantize — PR #7, #17, #22, #23

Core paths:
- `core/source/quantizeGrid.h`
- `core/source/quantizeSettings.h`
- `core/source/mtSequencer.cpp`
- `core/source/mtSequencer.h`
- `core/source/mtSequencer_patternEdit.cpp`
- `core/interface/shiftPattern/shiftPattern.h`
- `core/interface/shiftPattern/fShiftPattern.cpp`
- `core/interface/shiftPattern/gShiftPattern.cpp`
- `core/interface/shiftPattern/gShiftPatternQuantize.cpp`
- `core/interface/patternEditor/fPatternEdit.cpp`
- `core/FileManager/WorkspaceProjectLoad.cpp`
- `tests/host/test_quantizeGrid.cpp`
- `tests/host/test_stepQuantize.cpp`

PR #17 adjusts manual overwrite behavior and the Live Record Quantize default. PR #22 integrates
cursor advancement and Instrument-column placement. PR #23 restores realtime instrument-pad
behavior on the newer main integration. These are one evolving feature lineage, not four
independent features.

### Sample Playback Boundary Capture and Lazy Chop — PR #4

Shared and feature-specific paths:
- `core/interface/samplePlayback/fSamplePlay.cpp`
- `core/interface/samplePlayback/previewSession.h` and related `previewSession.*` support
- `core/source/mtSequencer.cpp`, `mtSequencer.h`
- `core/AudioEngine/mtAudioEngine.cpp`, `mtAudioEngine.h`
- `core/libs/Audio/play_memory.h`
- `core/source/mtSliceManager.*`
- `core/AudioEngine/VoiceStreamManager.*`

The shared preview session is infrastructure. Boundary Capture and Lazy Chop maintain separate
pending state and finalization/commit behavior. See [sample-boundary-capture.md](sample-boundary-capture.md)
and [lazy-chop.md](lazy-chop.md).

### MIDI Slot Select — PR #11

- `core/source/mtMidiSlotSelectMapping.h`
- `core/source/mtMidiSlotSelect.h`, `mtMidiSlotSelect.cpp`
- `core/source/mtStructs.h`
- `core/source/mtConfig.cpp`
- `core/source/mtMidi.cpp`
- `core/interface/configEditor/configMenu.cpp`, `configMenuDefs.h`, `gConfigEdit.cpp`
- `tests/host/test_midiSlotSelectMapping.cpp`

The six-byte global MIDI settings extension is unconditional even though the runtime mapping
feature is compile-time optional. The PR documents that its structure-size assertion is specific
to this custom-firmware baseline; re-audit before porting to another upstream baseline.

### Sample Instrument Effects — PR #8

- `core/AudioEngine/AudioVoice.cpp`, `AudioVoice.h`
- `core/AudioEngine/mtAudioEngine.cpp`, `mtAudioEngine.h`
- `core/AudioEngine/mtAudioNoteOnHandle.cpp`, `mtAudioUpdateHandle.cpp`
- `core/FileManager/instrumentFileValidation.cpp`, `mtFileManagerOldVersionRecovery.cpp`
- `core/interface/instrumentEditor/fIinstrEdit.cpp`, `gInstrEdit.cpp`, `instrumentEditor.h`
- `core/libs/Audio/Audio.h`
- `core/libs/Audio/effect_sampleRateReduction.cpp`, `effect_sampleRateReduction.h`
- `core/libs/Audio/filter_tone.cpp`, `filter_tone.h`
- `core/source/mtStructs.h`

See [sample-instrument-effects.md](sample-instrument-effects.md).

### Sample Instrument Modulation — PR #9

- `core/AudioEngine/mtAudioEngine.cpp`, `mtAudioEngine.h`
- `core/AudioEngine/mtAudioNoteOnHandle.cpp`
- `core/AudioEngine/mtAudioPerformanceMode.cpp`
- `core/AudioEngine/mtAudioSequencer.cpp`
- `core/AudioEngine/mtAudioUpdateHandle.cpp`
- `core/FileManager/fileManagerInstrument.cpp`, `instrumentFileValidation.cpp`, `mtFileManagerOldVersionRecovery.cpp`
- `core/interface/instrumentEditor/fIinstrEdit.cpp`, `gInstrEdit.cpp`, `instrumentEditor.h`
- `core/libs/Audio/play_memory.cpp`, `play_memory.h`
- `core/libs/Audio/play_memory_granular.cpp`
- `core/libs/Audio/play_memory_loop_backward.cpp`, `play_memory_loop_forward.cpp`, `play_memory_loop_pingpong.cpp`
- `core/libs/Audio/play_memory_single_shot.cpp`, `play_memory_wavetable.cpp`
- `core/source/mtEnvelopeGenerator.cpp`, `mtEnvelopeGenerator.h`, `mtStructs.h`

See [sample-instrument-modulation.md](sample-instrument-modulation.md).

### Performance additions — PR #13, #14, #16, #18

**PR #13**
- `core/AudioEngine/mtAudioEngine.cpp`, `mtAudioEngine.h`, `mtAudioPerformanceMode.cpp`, `mtAudioUpdateHandle.cpp`
- `core/FileManager/ProjectOpen.cpp`, `WorkspaceProjectLoad.cpp`, `fileManagerWorkspace.cpp`
- `core/interface/core/interface.cpp`, `core/interface/core/interfaceInputs.cpp`
- `core/interface/performanceMode/fPerformance.cpp`, `performanceEngine.cpp`, `performanceEngine.h`, `performanceMode.h`
- `core/interface/songEditor/fSongEdit.cpp`
- `core/source/mtMidi.cpp`, `mtSequencer.cpp`, `mtSequencer.h`

**PR #14**
- `core/interface/performanceMode/fPerformance.cpp`
- `core/interface/performanceMode/performanceEngine.cpp`, `performanceEngine.h`, `performanceMode.h`
- `core/source/mtSequencer.cpp`, `mtSequencer.h`

**PR #16**
- `core/interface/patternEditor/fPatternEdit.cpp`
- `core/source/mtSequencer.cpp`, `mtSequencer.h`, `mtSequencer_patternEdit.cpp`, `quantizeSettings.h`

**PR #18**
- The GitHub changed-file listing and fetched patch contain `core/AudioEngine/mtAudioEngine.cpp`,
  `core/AudioEngine/mtAudioUpdateHandle.cpp`,
  `core/interface/patternEditor/fPatternEdit.cpp`, and `core/source/mtSequencer.h`.
- The two audio-engine files implement the filter gating correction. The editor/sequencer hunks
  carry the Pattern Editor playhead accessor/call from the PR #16 lineage. The PR description
  says the synchronized-head diff contained exactly the two intended audio-engine files. When
  porting, treat those editor/sequencer hunks as #16 carry-over/synchronization content and avoid
  applying the playhead change twice.

See [performance-system-additions.md](performance-system-additions.md).

## 5. Cross-feature source overlap matrix

| Source file / area | Features that touch it | Dependency interpretation |
|---|---|---|
| `core/source/mtSequencer.cpp/.h` | Pattern BPM, Quantize, Boundary Capture/Lazy Chop, Performance timeline | Multiple independent integrations; Quantize has its own hard screen dependency; Performance #16 depends on #14 timeline |
| `core/source/mtStructs.h` | Pattern BPM, MIDI Slot Select, Sample Instrument Effects, Sample Instrument Modulation | Different structure regions; Modulation extends Sample FX's instrument structure |
| `core/interface/shiftPattern/*` | Pattern Settings, Quantize | Hard dependency: Quantize uses Pattern Settings screen/category infrastructure |
| `core/interface/patternEditor/fPatternEdit.cpp` | Pattern Settings, Quantize, Performance playhead | Shared editor event/cursor/display integration; inspect hunks individually |
| `core/AudioEngine/mtAudioEngine.cpp/.h` | Sample Instrument Effects, Modulation, Performance additions | Shared voice/engine state and refresh surfaces; not a single dependency chain |
| `core/AudioEngine/mtAudioUpdateHandle.cpp` | Sample Instrument Effects, Modulation, Performance Filter | Separate refresh paths; inspect filter gates and sample-effect refresh independently |
| `core/interface/instrumentEditor/*` | Sample Instrument Effects, Sample Instrument Modulation | Shared instrument editor; modulation adds controls while preserving Sample FX fields |
| `core/libs/Audio/play_memory*.*` | Sample Instrument Modulation | Multiple playback-mode implementations must be ported together |
| `core/interface/samplePlayback/fSamplePlay.cpp` | Boundary Capture, Lazy Chop | Shared preview hooks, independent pending-state behavior |
| `core/interface/performanceMode/*` | Performance #13 and #14 | Snapshot/restore evolution within the Performance subsystem |

## 6. Serialization and compatibility ledger

Keep the following formats separate during a port:

| Domain | Current custom addition | Current version/size detail | Porting check |
|---|---|---|---|
| Pattern | Pattern BPM | Pattern v8; reserved bytes `rezerwa2/3` | Version chain, old-file defaults, stock-reader compatibility |
| Instrument | Sample Instrument Effects | v10 / 376 bytes | v9→v10 migration and neutral defaults |
| Instrument | Sample Instrument Modulation | v11 / 380 bytes | v10→v11 migration; preserve Sample FX offsets and values |
| Global MIDI config | MIDI Slot Select | Six-byte extension; `CONFIG_STRUCT_VER` unchanged | Structure size, extension offsets, marker initialization and legacy recovery |
| Runtime only | Quantize | No serialization | Reset behavior on project load/reload and startup |
| Runtime Performance/sequencer | Performance additions | No project format increment described by these PRs | Confirm state ownership, reset/replacement lifecycle and save/load behavior in current source |

Never infer format compatibility solely from a successful compile. Exercise old-version load, save, reload,
and flag-on/flag-off behavior where applicable.

## 7. Recommended port order for a new Tracker CE release

This order minimizes avoidable rework and follows the known hard dependencies:

1. **Establish the baseline.** Record upstream URL, tag/branch, exact commit SHA, toolchain, and target build status.
2. **Port independent low-coupling additions.** Boundary Capture, Lazy Chop, MIDI Slot Select, Pattern BPM, and Pattern Settings can be evaluated independently (respect the optional Pattern BPM UI integration).
3. **Port the Shift + Pattern dependency chain.** Pattern Settings infrastructure first, then Quantize and its later cursor/placement/realtime integrations.
4. **Port Sample Instrument Effects.** Re-establish audio graph, per-voice state, editor, note/preview lifecycle, and v10 serialization.
5. **Port Sample Instrument Modulation.** Only after v10 Sample FX fields and migration are stable; extend to v11 and audit every playback path.
6. **Port Performance changes.** PR #13 before #14, then #16; reconcile PR #18's changed-file discrepancy and port its intended filter gating correction.
7. **Resolve shared-file conflicts deliberately.** Review the actual functions and data fields, not just filenames. Preserve upstream behavior outside the intended hunks.
8. **Validate formats.** Test legacy instrument/pattern/config data, save/load round trips, and both feature-flag configurations.
9. **Build and test.** Build Original Tracker, Tracker+, and Tracker Mini; run host tests; inspect linker/RAM/flash budgets; then hardware-test relevant behavior.
10. **Refresh this record.** Add the new upstream base SHA, custom port commit/PR, resolved overlaps, source-file changes, serialization outcomes, and validation evidence.

## 8. Evidence and limitations

This matrix was assembled from merged PR records, their changed-file lists and descriptions, the current
custom-firmware documentation, and targeted source diffs. It is a practical lineage map, not a complete
function-by-function re-audit of every historical merge commit. In particular:

- PR #8's original description reports no build, automated, hardware, save/load round-trip, CPU, or audio-block high-water validation.
- PR #9 reports successful multi-target GitHub Actions build/link evidence, but not hardware validation or CPU profiling.
- Performance PR validation statements are recorded in [performance-system-additions.md](performance-system-additions.md).
- A PR's merge status does not itself establish hardware validation.
- PR #18's changed-file metadata and description do not fully agree; inspect its merge diff before using it as a patch template.

When a new baseline is adopted, update the audited SHA above. Do not silently reuse this matrix as though it described a later source tree.

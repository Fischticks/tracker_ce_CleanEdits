# Custom firmware and integrated firmware additions

This directory documents the custom features and the additional implementation work carried in
`Fischticks/tracker_ce_CleanEdits`. It distinguishes **compile-time optional features** from
**unconditionally integrated changes to the base firmware**. The latter do not appear in
`CUSTOM_DEFINES`, but they are still part of the custom firmware's source lineage and must be
considered when reproducing the work on a newer Tracker CE baseline.

For the complete dependency, shared-source, persistence, and porting record, see the
[Feature Dependency and Source Lineage Matrix](feature-dependency-source-lineage.md).

## Configuration: `custom-firmware.mk`

`custom-firmware.mk` in the repository root is the **single source of truth** for which
compile-time optional features are in the default firmware. The root `Makefile` loads it and
exports `CUSTOM_DEFINES`, so the same definitions reach every recursive build (core, platform
and synth) for **Original Tracker, Tracker+ and Tracker Mini**. GitHub Actions runs plain
`make all`, so CI uses the same configuration automatically; no workflow lists feature flags.

- **Enable** an optional feature: add its `-D` line to `CUSTOM_DEFINES` in `custom-firmware.mk`.
- **Disable** it: remove (or comment out) the line.
- **Always run `make clean` after changing definitions** (in the file or on the command line).
  The makefiles do not track compiler flags, so stale object files could produce an inconsistent
  mix of features.

```sh
make clean
make all            # all targets with the configuration in custom-firmware.mk
make clean
make plus           # one target (also: original, mini)
```

### Temporary overrides

A command-line `CUSTOM_DEFINES` replaces the whole default list for that build only; it is not
additive and does not edit `custom-firmware.mk`. A value in the shell environment also overrides
the file.

```sh
# Explicitly select the current six optional defaults
make clean && make plus CUSTOM_DEFINES="-DMOD_PATTERN_BPM -DMOD_PATTERN_SETTINGS -DMOD_SAMPLE_BOUNDARY_CAPTURE -DMOD_LAZY_CHOP -DMOD_SHIFT_PATTERN_QUANTIZE -DMOD_MIDI_SLOT_SELECT"

# Build with no compile-time optional features (unconditional base additions remain)
make clean && make plus CUSTOM_DEFINES=""
```

### Policy for optional features

1. Implement each independently switchable feature behind its own dedicated definition.
2. Add completed and accepted optional features to the default `CUSTOM_DEFINES` list. Keep a
   feature disabled by default only for a documented reason.
3. Keep feature definitions centralized in `custom-firmware.mk`; do not duplicate defaults in
   GitHub Actions or other makefiles.
4. Feature documents identify the definition, dependencies, persistence, and default-build status.
5. PRs should describe how to test the feature enabled and disabled.
6. Do not assume that every custom-firmware addition has a feature flag. The Sample Instrument
   Effects, Sample Instrument Modulation, and Performance additions below are integrated into the
   base source path and are not controlled by `CUSTOM_DEFINES`.

## Compile-time optional features

The following seven definitions are present in the current `custom-firmware.mk` default list.

| Feature | Definition | Default build | Requires | Documentation |
|---|---|---|---|---|
| Pattern BPM engine (pattern file v8) | `MOD_PATTERN_BPM` | Enabled | — | [pattern-bpm.md](pattern-bpm.md) |
| Shift + Pattern: Pattern Settings | `MOD_PATTERN_SETTINGS` | Enabled | Optional: `MOD_PATTERN_BPM` for the BPM control | [pattern-settings.md](pattern-settings.md) |
| Sample Playback Boundary Capture | `MOD_SAMPLE_BOUNDARY_CAPTURE` | Enabled | — | [sample-boundary-capture.md](sample-boundary-capture.md) |
| Lazy Chop | `MOD_LAZY_CHOP` | Enabled | — | [lazy-chop.md](lazy-chop.md) |
| Shift + Pattern: Quantize | `MOD_SHIFT_PATTERN_QUANTIZE` | Enabled | `MOD_PATTERN_SETTINGS`; works with or without Pattern BPM | [shift-pattern-quantize.md](shift-pattern-quantize.md) |
| MIDI Slot Select | `MOD_MIDI_SLOT_SELECT` | Enabled | — | [midi-slot-select.md](midi-slot-select.md) |
| Retrigger FX | `MOD_RETRIGGER_FX` | Enabled | — | [retrigger-fx.md](retrigger-fx.md) |

## Unconditionally integrated firmware additions

These changes are part of the current source regardless of `CUSTOM_DEFINES`. They are not
independently removable by editing `custom-firmware.mk`; reproducing or reverting them requires
source-level porting/review.

| Addition | Introduced / extended by | Persistence / format | Dependencies and notes |
|---|---|---|---|
| Sample Instrument Effects: Sample-Rate Reduction and Tone Filter | [PR #8](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/8) | Instrument format v10; v9→v10 migration | Two distinct processors integrated into the sample voice chain; neither requires the other |
| Sample Instrument Modulation | [PR #9](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/9) | Instrument format v11 / 380 bytes; v10→v11 migration | Built on the v10 instrument structure introduced by PR #8; preserves Sample FX offsets and values |
| Performance FX opt-in and Shift + Perform snapshot/recall | [PR #13](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/13), extended by [PR #14](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/14) | Runtime Performance state; no project-file version change identified in these PRs | Extends the existing Performance subsystem; PR #14 adds the independent actual-pattern timeline |
| Performance Pattern Length timeline and Pattern Editor playhead correction | [PR #14](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/14), [PR #16](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/16) | Runtime sequencer position; no project-file version change identified | PR #16 consumes the `player.patternPosition` timeline introduced in PR #14 |
| Performance Filter stock-compatibility correction | [PR #18](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/18) | No data-format change described | Follow-up correction to the Performance Filter audio gates; see the lineage matrix note about the PR's changed-file list |

Detailed records:
- [Sample Instrument Effects](sample-instrument-effects.md)
- [Sample Instrument Modulation](sample-instrument-modulation.md)
- [Performance System Additions](performance-system-additions.md)

## Dependencies

- Pattern BPM has no prerequisites. Pattern Settings can run without it; the Pattern BPM engine
  does not depend on the screen.
- Boundary Capture and Lazy Chop have no prerequisites and are independent of each other. When
  either is enabled, `samplePlayback/previewSession.*` is compiled as shared support.
- Quantize adds a category to the Shift + Pattern screen and therefore requires
  `MOD_PATTERN_SETTINGS`. It does not require Pattern BPM or either sample-playback feature.
- Retrigger FX (`MOD_RETRIGGER_FX`) adds independent per-track timing and true note replacement. It shares sequencer infrastructure with Roll and Arp but does not require the other custom features.
- MIDI Slot Select is independent. Its six-byte global MIDI configuration extension is
  unconditional, so the EEPROM layout is the same with the flag on or off; the runtime setting
  defaults Off.
- Sample Instrument Modulation builds on the Sample Instrument Effects instrument-format baseline
  (v10 → v11). Sample-Rate Reduction and Tone Filter themselves are separate processors.
- Performance PR #14 extends the Shift + Perform snapshot/recall work from PR #13. PR #16 uses
  the actual-pattern position counter added by PR #14. PR #18 is a related Performance Filter
  compatibility correction, not a prerequisite for the other additions.

For the complete dependency graph and source overlap map, use the
[Feature Dependency and Source Lineage Matrix](feature-dependency-source-lineage.md).

## File-format and persistence summary

Do not conflate the separate storage systems:

| Storage domain | Addition | Format / persistence impact |
|---|---|---|
| Pattern files | Pattern BPM | Pattern file v8; uses reserved pattern bytes `rezerwa2/3` |
| Instrument files | Sample Instrument Effects | Instrument format v10 / 376 bytes; v9→v10 migration |
| Instrument files | Sample Instrument Modulation | Instrument format v11 / 380 bytes; v10→v11 migration |
| Global MIDI configuration | MIDI Slot Select | Six-byte extension appended unconditionally; `CONFIG_STRUCT_VER` unchanged |
| Runtime only | Quantize | No persistence; reset on project load/reload and power-up |
| Runtime Performance / sequencer state | Performance additions | No project-file version change identified in PR #13/#14/#16/#18 |

**Compatibility warning:** pattern files saved with Pattern BPM enabled use version 8; older stock
firmware may reject them. Instrument files written with the v10/v11 structure require firmware
that understands those versions. Keep backups before testing custom builds on working projects
and instruments.

## Reproduction and porting

The intended use of this documentation is to make the additions reproducible when Tracker CE
moves to a new upstream baseline. Treat this folder as a **porting map**, not as a promise that
old patches will apply cleanly to a changed source tree.

For a new baseline:

1. Record the exact upstream repository, branch/tag, and commit SHA. Keep the current custom
   firmware baseline SHA alongside it; never identify a baseline only as "latest".
2. Diff the new baseline against the recorded source paths in the lineage matrix. Confirm that
   functions, data structures, call sites, audio graph order, and UI ownership still match.
3. Port independent additions first. Then port dependent layers in dependency order: Pattern
   Settings before Quantize; Sample Instrument Effects before Sample Instrument Modulation;
   Performance snapshot/recall before the timeline and playhead consumers.
4. Reconcile overlapping edits at function/data-structure level. Do not blindly cherry-pick or
   apply patches just because the filenames match.
5. Re-audit every serialization boundary and migration chain (pattern v8, instrument v10/v11,
   global MIDI configuration extension). Check both old-to-new loading and save/load round trips.
6. Recheck compile-time guards and both enabled/disabled configurations for optional features.
   Unconditional additions need explicit source-level exclusion/reversion if a stock-only build
   is required.
7. Build Original Tracker, Tracker+, and Tracker Mini; run relevant host tests; record CI and
   hardware results separately.
8. Update the matrix with the new base SHA, ported commit/PR, changed paths, conflicts resolved,
   and validation evidence.

The matrix's source lists are PR-level touched-file records. For a future port, inspect the
actual merged diff and current source around each listed path; a touched filename alone does not
prove that the feature owns the whole file.

## Pattern file versions

| Version | Meaning |
|---|---|
| 6 | Stock Tracker CE |
| 7 | Reserved (Master Multiplier; not part of this firmware) |
| 8 | `MOD_PATTERN_BPM`: `strPattern::rezerwa2/3` hold Pattern BPM |

## Historical shared-source notes

The following overlaps are intentional and do not necessarily represent functional dependencies:

| File / area | Features sharing the file | Interpretation |
|---|---|---|
| `core/source/mtSequencer.cpp/.h` | Pattern BPM, Quantize, Sample Playback Boundary Capture/Lazy Chop, Performance timeline | Separate regions/hooks and distinct responsibilities; review actual functions when rebasing |
| `core/source/mtStructs.h` | Pattern BPM, MIDI Slot Select, Sample Instrument Effects, Sample Instrument Modulation | Separate pattern/instrument/config structures; Sample Instrument Modulation specifically extends the Sample FX instrument structure |
| `core/interface/shiftPattern/*` | Pattern Settings, Quantize | Quantize genuinely extends the screen/category system |
| `core/interface/patternEditor/fPatternEdit.cpp` | Pattern Settings, Quantize, Performance playhead | Multiple editor integration points; not a blanket dependency |
| `core/AudioEngine/mtAudioEngine.cpp/.h` | Sample Instrument Effects, Sample Instrument Modulation, Performance additions | Shared audio-engine integration surface; inspect individual processing/state paths |
| `core/interface/samplePlayback/fSamplePlay.cpp` | Boundary Capture, Lazy Chop | Shared preview hooks; separate session state and commit paths |

See the [Feature Dependency and Source Lineage Matrix](feature-dependency-source-lineage.md) for PR-by-PR path lists.

## Retrigger FX

Retrigger is an optional Pattern FX enabled in the default build for Original Tracker, Tracker+ and Tracker Mini. It supports Normal, Rising and Falling modes with independent per-track timing. See [Retrigger FX documentation](retrigger-fx.md) for its encoding, velocity behavior, lifecycle and validation details.

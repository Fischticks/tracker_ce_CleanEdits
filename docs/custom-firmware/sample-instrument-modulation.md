# Sample Instrument Modulation

**Status:** Merged into the custom firmware in [PR #9](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/9).
**Integration model:** Unconditional base-firmware changes; no `CUSTOM_DEFINES` flag controls this work.
**Prerequisite:** The Sample Instrument Effects instrument-format baseline from [PR #8](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/8), specifically instrument format v10.

## Summary

PR #9 expands sample-instrument modulation in several related areas:

- Extends `envFinetune` pitch modulation with independent semitone and cent depth. The two values are combined in cents and applied as a cached pitch ratio without accumulating into base pitch or glide.
- Adds independent **Bipolar / Unipolar** polarity and signed depth for non-amplitude LFO destinations. Existing amplitude-LFO behavior is unchanged.
- Adds editor sub-parameters and a combined pitch-depth display.
- Adds centered MIDI CC mapping for signed depth: CC 0 = −100%, CC 64 = 0%, CC 127 = +100%.
- Preserves high-increment overshoot in both directions of forward-loop playback and in fast/glide wavetable paths.
- Corrects Performance-mode finetune-LFO note-on initialization so the Performance source remains authoritative even when the instrument finetune envelope is disabled.

## Instrument persistence and dependency

PR #9 extends the shared instrument structure to **version 11 / 380 bytes**.

| Instrument version | Structure size | Migration relevance |
|---|---:|---|
| v1–v7 | 368 bytes | Earlier structure |
| v8–v9 | 372 bytes | Pre-Sample-FX structure |
| v10 | 376 bytes | Sample FX fields from PR #8 |
| v11 | 380 bytes | Sample FX plus modulation fields from PR #9 |

The v10→v11 migration:
- Preserves the existing Sample FX fields and their offsets.
- Initializes new modulation fields to 0 semitones / +100 cents, Bipolar.
- Clears reserved bytes to zero.

Earlier versions migrate sequentially. The dependency is therefore not merely that the PRs touch some of the same files: PR #9 was explicitly stacked on PR #8 and relies on its v10 instrument structure. Port the Sample Instrument Effects serialization layer before this extension.

## Source files changed by PR #9

| File | Area |
|---|---|
| `core/AudioEngine/mtAudioEngine.cpp`, `mtAudioEngine.h` | Engine state and modulation integration |
| `core/AudioEngine/mtAudioNoteOnHandle.cpp` | Note-on initialization |
| `core/AudioEngine/mtAudioPerformanceMode.cpp` | Performance-mode modulation integration |
| `core/AudioEngine/mtAudioSequencer.cpp` | Sequencer/audio integration |
| `core/AudioEngine/mtAudioUpdateHandle.cpp` | Live modulation updates |
| `core/FileManager/fileManagerInstrument.cpp` | Instrument persistence |
| `core/FileManager/instrumentFileValidation.cpp` | Version and structure validation |
| `core/FileManager/mtFileManagerOldVersionRecovery.cpp` | Legacy migration/recovery |
| `core/interface/instrumentEditor/fIinstrEdit.cpp`, `gInstrEdit.cpp`, `instrumentEditor.h` | Modulation editor controls and display |
| `core/libs/Audio/play_memory.cpp`, `play_memory.h` | Sample playback core |
| `core/libs/Audio/play_memory_granular.cpp` | Granular playback path |
| `core/libs/Audio/play_memory_loop_backward.cpp`, `play_memory_loop_forward.cpp`, `play_memory_loop_pingpong.cpp` | Loop playback paths |
| `core/libs/Audio/play_memory_single_shot.cpp`, `play_memory_wavetable.cpp` | One-shot and wavetable paths |
| `core/source/mtEnvelopeGenerator.cpp`, `mtEnvelopeGenerator.h` | Envelope/modulation generation |
| `core/source/mtStructs.h` | Instrument structure v11 |

The authoritative changed-file list is [PR #9](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/9).

## Validation evidence

PR #9 reports GitHub Actions run [#29](https://github.com/Fischticks/tracker_ce_CleanEdits/actions/runs/45061636693) passed for Original Tracker, Tracker+, Tracker Mini, Sample Editor Effects, and Synth plugin packaging.

The PR reports incremental linker usage relative to the PR #8 baseline:

| Target | Flash increase | Internal RAM increase |
|---|---:|---:|
| Original Tracker | 3,912 B | 864 B |
| Tracker+ | 3,920 B | 1,872 B (DTC/ITC/OC combined) |
| Tracker Mini | 3,904 B | 1,872 B (DTC/ITC/OC combined) |

External RAM allocation was reported unchanged. The PR also noted tight absolute memory headroom on Tracker+ and Mini. This is build/linker evidence, not CPU profiling or hardware validation. The PR did not claim hardware validation. It identified high-positive-modulation first-prefetch pitch priority and pattern-boundary FX ownership as runtime checks still needed. MOD export was not extended to represent signed depth/polarity.

## Reproduction notes

1. Port PR #8's v10 instrument fields and migration first.
2. Recheck the exact offsets and size of the v10 structure on the new baseline.
3. Apply the v10→v11 fields and migration without moving or reinterpreting the Sample FX fields.
4. Trace every playback mode listed above; a change only to the common playback path would miss mode-specific implementations.
5. Recheck Performance-mode finetune source priority, MIDI CC endpoints, editor refresh, and save/load round trips.
6. Rebuild all three targets and compare linker usage against the new baseline. Repeat runtime validation on hardware.

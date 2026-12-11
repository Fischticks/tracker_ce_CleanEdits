# Sample Instrument Effects — Sample-Rate Reduction and Tone Filter

**Status:** Merged into the custom firmware in [PR #8](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/8).
**Integration model:** Unconditional base-firmware changes; no `CUSTOM_DEFINES` flag controls these processors.
**Dependency:** Neither processor requires the other. Both are part of the same sample-instrument audio-graph and instrument-format change.

## Summary

PR #8 adds two static, per-instrument sample effects:

- **Sample-Rate Reduction (SRR):** a shared two-channel capture phase with independent held samples.
- **Tone Filter:** shared two-pole filter coefficients with independent per-channel filter state.

Both are integrated into the per-voice sample audio graph, expose instrument-editor controls, refresh live parameter changes, and participate in note-on, FX note-on, and preview lifecycle handling.

## Audio graph and integration

The processing order is:

`Memory Player → Bit Reduction → SRR → Main Instrument Filter → Tone Filter → Amplifier → downstream stages`

- One shared two-channel SRR and Tone Filter are allocated per voice on all three hardware target families.
- Mono playback is handled with a null right-channel input.
- Reverb and Delay send taps were moved to immediately after Tone Filter.
- SRR and Tone Filter are static instrument parameters. They are **not** destinations in the modulation system.
- The PR also corrected the right Bit Depth processor connection (single-output processor output 0 to SRR input 1) and preview refresh-flag handling.

## Instrument persistence

PR #8 advances the instrument format from v9 to **v10** and adds the v9→v10 migration. New effect values migrate to neutral defaults.

The subsequent PR #9 documentation records these structure sizes:

| Instrument version | Structure size | Meaning |
|---|---:|---|
| v1–v7 | 368 bytes | Earlier instrument structure |
| v8–v9 | 372 bytes | Pre-Sample-FX structure |
| v10 | 376 bytes | Sample FX fields |
| v11 | 380 bytes | Sample FX plus modulation fields |

The effects are instrument data, not project-pattern data. When porting, verify the version check, migration order, structure size, editor load/save path, and preservation of existing instrument values.

## Source files changed by PR #8

| File | Area |
|---|---|
| `core/AudioEngine/AudioVoice.cpp`, `AudioVoice.h` | Per-voice processor ownership and audio graph |
| `core/AudioEngine/mtAudioEngine.cpp`, `mtAudioEngine.h` | Engine integration and processor state |
| `core/AudioEngine/mtAudioNoteOnHandle.cpp` | Note-on lifecycle |
| `core/AudioEngine/mtAudioUpdateHandle.cpp` | Live parameter refresh |
| `core/FileManager/instrumentFileValidation.cpp` | Instrument format validation |
| `core/FileManager/mtFileManagerOldVersionRecovery.cpp` | Legacy instrument migration/recovery |
| `core/interface/instrumentEditor/fIinstrEdit.cpp`, `gInstrEdit.cpp`, `instrumentEditor.h` | Editor controls, values and refresh |
| `core/libs/Audio/Audio.h` | Audio processor declarations/integration |
| `core/libs/Audio/effect_sampleRateReduction.cpp`, `effect_sampleRateReduction.h` | SRR processor |
| `core/libs/Audio/filter_tone.cpp`, `filter_tone.h` | Tone Filter processor |
| `core/source/mtStructs.h` | Instrument structure and version fields |

The authoritative PR changed-file list is [PR #8](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/8).

## Dependencies and relationships

- No compile-time feature flag is involved.
- SRR and Tone Filter are separate processors; disabling one conceptually does not require disabling the other, although the merged implementation integrates both together.
- PR #9 (Sample Instrument Modulation) builds on the v10 instrument structure introduced here. The modulation migration must preserve the Sample FX values and field offsets.
- Shared files such as `mtAudioEngine.cpp`, `mtAudioEngine.h`, `mtAudioUpdateHandle.cpp`, and `mtStructs.h` are later touched by modulation and Performance changes. This is source overlap, not evidence that those other systems depend on SRR or Tone Filter at runtime.

## Validation evidence and limitations

The PR description records source-level review corrections but explicitly reports that firmware compilation, automated tests, hardware playback tests, instrument save/load round trips, CPU profiling, and audio-block high-water measurements had not been performed at that point.

Do not treat the merge as evidence of hardware validation. Update this section only when later build, test, or hardware evidence is available.

## Reproduction notes

When porting to a newer Tracker CE baseline:

1. Re-identify the sample voice construction and audio graph insertion points.
2. Recheck processor channel topology, mono handling, per-voice ownership, and send-tap placement.
3. Recheck preview, normal note-on, FX note-on, and live editor-refresh paths.
4. Reapply instrument structure fields and the v9→v10 migration against the new serialization chain.
5. Confirm the v10 fields remain stable when applying the v10→v11 modulation extension.
6. Build all device targets and measure audio CPU/headroom; the original PR did not supply those measurements.


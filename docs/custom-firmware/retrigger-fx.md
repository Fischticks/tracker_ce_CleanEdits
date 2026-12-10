# Retrigger FX

**Definition:** `MOD_RETRIGGER_FX`  
**Default build:** Enabled in `custom-firmware.mk` for Original Tracker, Tracker+, and Tracker Mini.  
**Dependencies:** None on other custom features. Uses the existing sequencer note dispatch and sample/MIDI/synth destinations.  
**Status:** Draft implementation PR [#27](https://github.com/Fischticks/tracker_ce_CleanEdits/pull/27); firmware CI and Tracker Plus hardware validation pending.

## Behavior

Retrigger is a dedicated Pattern FX command. It does not change the existing Roll command.

- One pattern step is 48 uSteps, divided into 16 divisions of 3 uSteps each.
- Decoded interval range: `01`–`40` hexadecimal.
- Default: `10` hexadecimal (48 uSteps).
- Maximum: `40` hexadecimal (192 uSteps / four pattern steps).
- Stored mode bands:
  - Normal: `01`–`40`
  - Rising: `41`–`80`
  - Falling: `81`–`C0`
- The UI shows the decoded interval in uppercase hex. Rising uses an `R` prefix and Falling uses an `F` prefix (for example `R10` or `F10`).
- Normal preserves the source note velocity. Rising/Falling change velocity on each Retrigger event, never pitch.
- Rising/Falling use 8 percentage points per event in the normalized 0–100 volume domain, clamped at 100/0. The first Retrigger event uses the captured reference volume unchanged; each subsequent event moves by 8 points. For note-triggered activation, the reference is the new note's explicit step volume, paired Volume FX value, or instrument-volume fallback. For FX-only activation on a sample track, the reference is the sample player's current effective volume (`getMostSignificantVolume()`), matching FX-only Roll. Thus a short hit that has naturally decayed to zero can begin an FX-only Rising Retrigger at zero and rise from there. Direction changes inherit the current live level without an initial jump.
- Each event releases the currently active note immediately before sending the replacement note-on. There is no half-interval gate or independent timed note-off.
- Empty-step/FX-only activation is supported and fires its first Retrigger event immediately; normal note activation waits one complete configured interval.
- Retrigger has an independent per-track scheduler and takes precedence over Roll on the same step regardless of FX-slot order.
- The existing scheduler order for Performance Step Repeater and Arp is preserved ahead of Retrigger. Combined behavior needs hardware validation.

## Build and test

The feature is enabled by default through the root `custom-firmware.mk`; GitHub Actions uses the same configuration for all three firmware targets.

Build all default targets:

```sh
make clean
make all
```

Build Tracker+ only with the feature enabled:

```sh
make clean
make plus
```

Build Tracker+ with Retrigger disabled while retaining the other default custom features:

```sh
make clean
make plus CUSTOM_DEFINES="-DMOD_PATTERN_BPM -DMOD_PATTERN_SETTINGS -DMOD_SAMPLE_BOUNDARY_CAPTURE -DMOD_LAZY_CHOP -DMOD_SHIFT_PATTERN_QUANTIZE -DMOD_MIDI_SLOT_SELECT"
```

Always run `make clean` after changing feature definitions because compiler flags are not tracked by the makefiles.

## Hardware validation checklist

- [ ] Normal mode repeats at the selected interval without changing velocity.
- [ ] Rising increases velocity by one step per event and clamps at the maximum.
- [ ] Falling decreases velocity by one step per event and clamps at the minimum.
- [ ] Interval `10` is 48 uSteps; interval `40` is 192 uSteps.
- [ ] Intervals continue across ordinary pattern-step boundaries.
- [ ] FX-only activation immediately retriggers the previously active note.
- [ ] FX-only Rising/Falling captures the live sample volume and inherits the current level when taking over from Roll or changing direction.
- [ ] Replacing an active FX-only Retrigger in the same FX slot does not release the note before capturing its current effective volume.
- [ ] A new note-triggered Retrigger starts a fresh ramp from that new note's source velocity.
- [ ] Every replacement sends note-off immediately before note-on.
- [ ] Playback stop, explicit note-off, FX Off, new-note replacement, and cancellation do not leave stuck notes.
- [ ] Retrigger wins over Roll in either FX-slot order.
- [ ] Existing Roll behavior remains unchanged when Retrigger is absent.
- [ ] Sample, MIDI, and synth destinations behave correctly.
- [ ] Arp and Performance Step Repeater combinations are checked; their current scheduler priority is preserved pending a user decision if the behavior is unsuitable.

No hardware test is claimed until it has been performed on the Tracker Plus.

## Source files

- `core/source/mtSequencer.h`
- `core/source/mtSequencer.cpp`
- `core/source/mtSequencer_patternEdit.cpp`
- `core/source/mtStructs.h`
- `core/interface/core/interfaceDefs.h`
- `core/interface/core/interfaceFxDesc.h`
- `custom-firmware.mk`

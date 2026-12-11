# Investigation: tracker freezes while loading the MDMULT `.psyn` synth

**Status:** Under investigation. A leading cause is identified from source and host measurements. **Not reproduced or confirmed on hardware. No firmware fix is implemented.**

Investigated 2026-12-03 against `main` at `9ef2875`, with MDMULT built from [`Fischticks/PSYN_workshop`](https://github.com/Fischticks/PSYN_workshop) branch `prototype/mdmult-main-alt` at `95cafe9`.

## 1. Reported symptom

- Loading MDMULT into a synth slot occasionally freezes the whole tracker. Sound continues.
- Only MDMULT does this. It can happen in any of the three synth slots.
- The problem has existed for some time.

The report references these `PSYN_workshop` Actions runs: [47193436946](https://github.com/Fischticks/PSYN_workshop/actions/runs/47193436946), [47193415562](https://github.com/Fischticks/PSYN_workshop/actions/runs/47193415562), [47193399298](https://github.com/Fischticks/PSYN_workshop/actions/runs/47193399298). Their logs and artifacts were not inspected; MDMULT was rebuilt locally from the branch its workflow checks out.

## 2. Leading explanation: internal heap exhaustion

1. MDMULT exposes 263 parameters, so each loaded patch costs far more heap than any stock synth.
2. Changing a slot's synth briefly holds two patches for that slot.
3. The heap is 138,752 bytes (135.5 KiB), shared with all other dynamic allocation.
4. After boot, a failed `malloc` spins forever in the calling thread. Audio interrupts keep running.

### 2.1 What a failed allocation does (verified in source and object code)

[`platforms/imx/source/PlatformTrackerIMX.cpp`](../../../platforms/imx/source/PlatformTrackerIMX.cpp) replaces `malloc`:

```cpp
void* malloc(size_t size)
{
    auto ptr = _malloc_r(0, size);
    if (ptr == nullptr && enableMallocCheck) [[unlikely]]
    {
        assert(false);
        while (1) { }
    }
    return ptr;
}
```

- `main()` sets `enableMallocCheck = true` after `trackerInstance->init()`.
- Release builds define `NDEBUG`, so `assert(false)` compiles to nothing. Disassembly of the compiled object (GCC 13.2) shows a bare branch-to-self on this path, with no message or fault.
- `operator new` ([`cpp_config.cpp`](../../../platforms/imx/source/cpp_config.cpp)) calls this `malloc`.
- `_sbrk` from `libcr_newlib_nohost.a` refuses to grow past `_pvHeapLimit`.

An allocation that fails while the audio DMA interrupt is masked (`DISABLE_AUDIO_INTERRUPTS()`, for example during voice creation) would stall audio as well. Patch construction happens outside that mask.

### 2.2 Measured heap cost per patch

Method: the firmware's own `PsynLoader` and `PatchImpl`, compiled for 32-bit ARM and run under `qemu-arm`, loading real `.psyn` binaries (see [section 7](#7-reproducing-the-measurements)). Byte counts include an estimate of newlib-nano allocator overhead. The compiler differs from the project's GCC 10.3, so expect small differences on a device. 1 KiB = 1,024 bytes.

| Synth | Parameters | Bytes per patch | KiB |
|---|---:|---:|---:|
| FAT | 26 | 7,472 | 7.3 |
| ACD | 30 | 8,128 | 7.9 |
| DIRT | 34 | 8,936 | 8.7 |
| PERC | 84 | 12,976 | 12.7 |
| VAP | 61 | 14,240 | 13.9 |
| WTFM | 64 | 14,808 | 14.5 |
| **MDMULT** | **263** | **34,344** | **33.5** |

MDMULT's largest single request is 14,728 bytes (263 × `sizeof(Patch::Metadata::Param)` = 56). It therefore also needs a large contiguous block, which makes fragmentation relevant.

## 3. Why there are two patches on load

[`SynthEditor.cpp`](../../../core/interface/instrumentEditor/SynthEditor.cpp), on a synth type change:

```cpp
synth->setInstrumentType(syntPartIdx, ...);  // creates patch #1 and assigns it
changeSynthPolyphony(0);
showSynthModel(syntPartIdx);
initCurrentPatch();                          // initPatch() creates patch #2
```

`setInstrumentType()` needs a patch for the new engine. `initCurrentPatch()` is also the "Init patch" action. `Synth::initPatch()` builds a new patch **before** releasing the current one. The second call appears to be there for its follow-up work (this is a reading of the code; history was not checked):

- save the patch to the project workspace
- reset the slot's macro values
- refresh the audio engine's synth settings
- copy the patch name into the project, mark it changed, update the screen and show the popup

Peaks for the slot being changed to MDMULT:

| Step | Alive for that slot | Bytes |
|---|---|---:|
| `setInstrumentType()` | old synth's patch + MDMULT #1 | 41,816 to 49,152 (sum of measured patches, replacing a stock synth) |
| `initPatch()` | MDMULT #1 + MDMULT #2 | 69,144 measured |

### Patch memory at the `initPatch()` peak, including the other two slots

| Other two slots | Bytes | KiB | Share of heap |
|---|---:|---:|---:|
| FAT + ACD | 84,744 | 82.8 | 61% |
| VAP + WTFM | 98,192 | 95.9 | 71% |
| MDMULT + WTFM | 118,296 | 115.5 | 85% |
| MDMULT + MDMULT | 137,832 | 134.6 | 99% |

These figures are patches only. How much heap the rest of the firmware holds at that moment has **not** been measured. Three MDMULT patches at rest are 103,032 bytes (100.6 KiB).

## 4. Memory layout (Tracker+ / Mini)

Two physically separate kinds of RAM: 512 KB inside the i.MX RT1051 (FlexRAM, sixteen 32 KB banks) and 64 MB of external SDRAM. The original Tracker (MK66) has a different layout and was not analyzed.

Region sizes come from the linker scripts and source. Used/free figures are quoted from [`docs/memory_map.md`](../../memory_map.md) and were not re-verified by a build.

| Internal region | Banks | Size | Used | Free |
|---|---:|---:|---:|---:|
| ITC (code RAM) | 4 | 128 KB | ~61.6 KB | ~66.4 KB |
| DTC (data RAM) | 11 | 352 KB | ~335.8–337.4 KB | ~14.6–16.2 KB |
| OC | 1 | 32 KB | ~22.7 KB | ~9.3 KB |

DTC contains the 135.5 KB heap, a 20 KB stack, and about 180–182 KB of other static data.

External SDRAM (65,536 KB): sample memory 55,136; synth pool 6,144 (includes the 1,920 KB `.psyn` arena); delay 1,536; scratch 768; display lists 88; wavetable envelopes 64; reverb 32; other buffers about 1,747 (by subtraction); free about 20.5.

MDMULT's code and voice state live in the external synth pool. Patch and parameter metadata live in the internal heap.

## 5. Options under consideration

None of these is implemented or approved.

### 5.1 Remove the redundant patch on synth change

Split the follow-up work out of `initPatch()` / `initCurrentPatch()` and have the synth-change path call only that. Keep the **Init patch** button and the `initPatch()` fallback in `Synth.cpp` as they are.

- The peak for the changed slot falls from 69,144 bytes to the `setInstrumentType()` figure (about 41.8–49.2 thousand bytes when replacing a stock synth), a saving of roughly 20–27 thousand bytes.
- **Init patch** on a slot already running MDMULT would still hold two copies.

### 5.2 Expand the internal heap

| Option | Gain | Change | Notes |
|---|---|---|---|
| A. Use spare DTC | ~12 KB | `_HeapSize` in [`linkerScript.ld`](../../../platforms/imx/linker/linkerScript.ld) | Low risk |
| B. Move one FlexRAM bank from ITC to DTC | 32 KB | See below | Needs boot testing |

Option B:

- `IOMUXC_GPR_GPR17` in [`startup_mimxrt1051.cpp`](../../../platforms/imx/startup/startup_mimxrt1051.cpp): `0xAAAAABFD` → `0xAAAAAAFD` (bank 4 from ITC to DTC).
- Both `TrackerPlus` and `TrackerMini` `memory.ld`: `SRAM_ITC` length `0x1fff8` → `0x17ff8`, `SRAM_DTC` length `0x58000` → `0x60000`, plus the `__top_*` symbols.
- Raise `_HeapSize` to match.
- Leaves about 34 KB of ITC for future fast code.
- To check: `ResetISR` loads the stack pointer with the new top of DTC before writing GPR17; review that ordering. Also review MPU regions and anything else that assumes the current split.

A + B gives a heap of roughly 179.5 KiB. With two MDMULT slots already loaded, loading a third would leave about 45 KiB beyond patches today's way, or roughly 64–72 KiB with 5.1 as well.

### 5.3 Heap in external SDRAM

| | Internal DTC (today) | External SDRAM |
|---|---|---|
| Speed | Zero wait | Fast on cache hits, much slower on misses |
| Timing | Predictable | Depends on cache use (32 KB D-cache) |
| DMA | No cache maintenance | Needs cache clean/invalidate |
| Startup | Available immediately | SDRAM must be initialized before the first allocation |
| Size | 135.5 KB | Can be 1 MB or more, taken from sample memory |

Main risk: audio code reads patch parameter and modulation values from the heap, so cache misses could raise CPU load. Not measured. DMA use of heap buffers has not been audited.

Middle paths: move only bulky interface-only metadata (names, formatters, layouts) to SDRAM; or overflow to SDRAM only when DTC is full (simpler benefit, less predictable performance).

### 5.4 Other

- Replace the silent spin with a visible out-of-memory report. This would confirm or rule out this explanation on a device.
- Share parameter metadata between patches of the same engine.
- Reduce MDMULT's parameter count (saved-patch compatibility would need review).

### Suggested order

1. Add diagnostics (5.4, and a true remaining-heap readout).
2. Apply 5.1 and A + B as separate commits.
3. If margin is still thin, move interface-only metadata to SDRAM.

## 6. Open questions and verification plan

### Hardware tests (not yet run)

Save the project first.

1. Put MDMULT in two slots, then select it in the third. By the measurements there is essentially no room, so it should freeze almost every time. **If it loads reliably, this explanation is wrong or incomplete.**
2. With FAT and ACD in the other slots, freezes should be much rarer.
3. An empty `/.develop` file on the SD card shows `freeRamBytes()` on the Config screen. It returns `mallinfo().fordblks`, which counts only free space already claimed from the heap region, so it is **not** total headroom. True headroom also includes `_pvHeapLimit` minus the current `sbrk` position.

### Not yet established

- That the field freeze is actually an allocation failure.
- Baseline heap use and fragmentation on a running device.
- Heap behavior on other paths: project load, patch browsing, and MDMULT engine changes (parameters flagged `invalidates_metadata` rebuild metadata).
- A successful full firmware build with any proposed memory change. A local build with GCC 13.2 did not complete.
- Original Tracker (MK66) exposure.

### Checked, with no problem found

- MDMULT's slot pages have 30 elements, equal to `kMaxSynthParamStringsCount` (30), and the editor stops at that limit.
- Its 9 sections plus 7 editable macros equal the 4 × 4 section grid.
- All stock and MDMULT plugins fit the boot preload (all reported loaded after `scanAndRegister()`).

These were limited checks, not a full audit of MDMULT or the loader.

## 7. Reproducing the measurements

[`heap-measurement/`](heap-measurement/) holds the host harness. It is a diagnostic tool and is not part of any firmware build.

```bash
sudo apt-get install g++-arm-linux-gnueabihf qemu-user
mkdir -p /tmp/synths
cp synth/prebuilt/*.psyn /tmp/synths/
cp /path/to/MDMULT.psyn /tmp/synths/   # built in PSYN_workshop: make psyn in instruments/MDMULT
docs/investigations/mdmult-load-freeze/heap-measurement/run.sh /tmp/synths
```

Reading the output: `heap per patch` is the live cost of one patch; `peak with 2nd copy` is the high-water mark of building another while the first exists.

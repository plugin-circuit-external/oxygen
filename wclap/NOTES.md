# oXygen as a WCLAP

Based on v1.2.3. `module.wasm` has the original's processor, `ui.wasm` the original's editor on a second instance of it that never
plays. `sync.h` lists what the two exchange beside parameters and states.

## Changes to the original's sources
- `OXYGEN_HEADLESS` builds without the editors (`OXYGEN_NEW_EDITOR` in `MasteringModule.h`), for the module.
- The assistant's thread pool is made for its first job, so the module starts no thread. In WebAssembly the job runs on the
  editor's thread instead, 10 ms per frame (`runAssistantJob`). For that its long functions are coroutines (`AI/AnalysisSteps.h`), which can
  pause where the original asks whether it was cancelled. Natively they run to the end in the original's thread. The calculations
  and their order are the original's, and so are the results, to the bit.
- `showProcessedAudio()`, `showLevels()` and `setModuleOrder()` in the processor: the first two give the editor's instance what the
  module has processed, the third takes the rack's order without a whole state. `prepareAssistantHistory()` is a part of `prepareToPlay`.
- The size of `AudioBufferQueue` can be set. The module's holds 131072 samples, because it carries the audio to the page.
- `ModuleRack.cpp` calls `createEditor()` through `MasteringModule`: in JUCE 8.0.18 it is private in `AudioProcessor`.

The sound's code is as it was.

## The assistant
The original never used a machine learning model: the class for one is an empty stub, and the suggestions come from fixed rules and
trial renders of the rack. The analysis runs in the editor, on the audio the module has sent since the listening began.

## A source the original doesn't name
The K-weighting filters in `Source/DSP/ProgramLoudness.h` match `ebur128_init_filter` of libebur128 (MIT) in constants, intermediate
values and the order of the expressions. The original doesn't mention it. `port.toml` names it, so its notice is in the bundle.

## What is different, or doesn't work
- The assistant's analysis takes longer than natively, because it shares the editor's thread: for a full minute about 5 seconds, with a
  reference about 15 (natively about 3). The editor goes on meanwhile and Cancel works.
- Closing the editor ends a listening session, as in the original. The A/B comparison is switched off up to a second after it.
- No bypass for the whole plugin. The original doesn't have this limit: JUCE adds a bypass to its VST3. A/B and each module's bypass
  are here.
- Only stereo. The original doesn't have this limit either: it also takes mono.
- The numbers under the meters change only when that part of the editor is drawn anew. The original's code does the same.
- The original names the fonts Outfit and Unbounded but doesn't bring them, and shows the system's default. Here that is DejaVu Sans.
- On a small screen the editor opens smaller and scrolls, as the original does.

The editor was compared with pictures the unchanged v1.2.3 drew of itself, built natively with its own JUCE 8.0.9.

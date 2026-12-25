# oXygen as a WCLAP

Based on v1.2.3. `module.wasm` has the original's processor, `ui.wasm` the original's editor on a second instance of it that never
plays. `sync.h` lists what the two exchange beside parameters and states.

## Changes to the original's sources
- `OXYGEN_HEADLESS` builds without the editors (`OXYGEN_NEW_EDITOR` in `MasteringModule.h`), for the module.
- The assistant's thread pool is made for its first job, so the module starts no thread. In WebAssembly the job runs on the
  editor's thread instead (`runAssistantJob`).
- `showProcessedAudio()`, `showLevels()` and `setModuleOrder()` in the processor: the first two give the editor's instance what the
  module has processed, the third takes the rack's order without a whole state. `prepareAssistantHistory()` is a part of `prepareToPlay`.
- The size of `AudioBufferQueue` can be set. The module's holds 131072 samples, because it carries the audio to the page.
- `ModuleRack.cpp` calls `createEditor()` through `MasteringModule`: in JUCE 8.0.18 it is private in `AudioProcessor`.

The engine is as it was.

## The assistant
The original never used a machine learning model: the class for one is an empty stub, and the suggestions come from fixed rules and
trial renders of the rack. The analysis runs in the editor, on the audio the module has sent since the listening began.

## What is different, or doesn't work
- While the assistant analyses, and while a reference file loads, the editor stands still and Cancel does nothing. The sound goes on.
  The analysis of a full minute takes 3 to 10 seconds, depending on the browser.
- Closing the editor ends a listening session, as in the original. The A/B comparison is switched off up to a second after it.
- The original's VST3 has a bypass for the whole plugin, which JUCE adds. It isn't there; A/B and each module's bypass are.
- Only stereo. The original also takes mono.
- The numbers under the meters change only when that part of the editor is drawn anew. The original's code does the same.
- The original names the fonts Outfit and Unbounded but doesn't bring them, and shows the system's default. Here that is DejaVu Sans.
- On a small screen the editor opens smaller and scrolls, as the original does.

The editor was compared with pictures the unchanged v1.2.3 drew of itself, built natively with its own JUCE 8.0.9.

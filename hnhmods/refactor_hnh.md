╭─── Claude Code v2.1.201 ─────────────────────────────────────────────────────╮
│                                                    │ Tips for getting        │
│                    Welcome back!                   │ started                 │
│                                                    │ Run /init to create a … │
│                       ▐▛███▜▌                      │ ─────────────────────── │
│                      ▝▜█████▛▘                     │ What's new              │
│                        ▘▘ ▝▝                       │ Claude Sonnet 5 sessio… │
│                                                    │ Changed `AskUserQuesti… │
│ nvidia/nemotron-3-ultra-550b-… · API Usage Billing │ Changed the "default" … │
│           C:\Codes\firodj\re-sbz\hnhmods           │ /release-notes for more │
╰──────────────────────────────────────────────────────────────────────────────╯


✻ Conversation compacted (ctrl+o for history)


  Thought for 1s (ctrl+o to expand)

● The restructuring is complete. Let me provide a summary of what was
  accomplished:

  Summary of Restructuring

  Files Moved to Appropriate Modules

  Core object lifecycle files moved from rendering/ to core/:
  - CHanaObj__Free_40C1E4.cpp - Central object lifecycle management
  - CHanaObj__NewFrameT3EC_S354.cpp - Object creation, scene hierarchy, matrix
  stack
  - MemAlloc_40DEF7.cpp - Core memory management (GlobalAlloc/GlobalFree, heap
  ref counting)

  New Modules Created

  File: src/core/timing.cpp
  Category: Core
  Functions: GetTimerScaleFactor, SetTimerScaleFactor, GetFrameTime,
    FrameTimer_BeginFrame, FrameTimer_EndFrame
  ────────────────────────────────────────
  File: src/core/math.cpp
  Category: Core
  Functions: IntPow, ZeroPadNumberToString, FormatFileLastWriteTime
  ────────────────────────────────────────
  File: src/core/dsound.cpp
  Category: Core
  Functions: LoadWav, LoadWavToDS3DBuffer, DSErrToString, DDErrToString
  ────────────────────────────────────────
  File: src/ui/text.cpp
  Category: UI
  Functions: DrawTextOnSurfaceSpaced, DrawTextOnSurface
  ────────────────────────────────────────
  File: src/ui/dialog.cpp
  Category: UI
  Functions: ShowFadeDialog
  ────────────────────────────────────────
  File: src/resource/datafile.cpp
  Category: Resource
  Functions: LoadDataFiles

  Mixed Files Cleaned Up

  - PlayScreenFade.cpp - Removed 5 timing functions (moved to core/timing.cpp)
  - SetFogEnable_40DFB0.cpp - Removed text drawing, math, dialog, and datafile
  functions (kept only fog + sprite methods)

  Build System & Registration Updated

  - hnhmods.vcxproj - Added all 6 new ClCompile entries
  - exemain.cpp - Added registration calls for new modules
  - hnh_main.cpp - Added registration calls for new modules
  - shared.hpp - Removed old forward declarations, added new registration
  function declarations

  Final Directory Structure

  src/
  ├── core/          # Memory, timing, math, hooks, dsound, object lifecycle
  ├── rendering/     # Fog, sprites, screen fade, frame drawing
  ├── scene/         # Gameplay scenes, frames, morp
  ├── audio/         # Sound effects, dsound
  ├── input/         # Input handling
  ├── ui/            # Text, dialog, menus
  ├── resource/      # Bitmaps, data files
  ├── script/        # Script parsing
  └── video/         # Video playback

  The codebase is now properly organized by engine subsystem, making it much
  easier to navigate and maintain.

✻ Churned for 14m 29s

❯ /compact                                                                      
  ⎿  Compacted (ctrl+o to see full summary)
     Tip: You have access to Opus 1M with 5x more context
  ⎿  Referenced file src\core\shared.hpp
  ⎿  Read hnh_main.cpp (529 lines)
  ⎿  Read exemain.cpp (80 lines)
  ⎿  Referenced file hnhmods.vcxproj
  ⎿  Read src\rendering\SetFogEnable_40DFB0.cpp (180 lines)


 Summary of Restructuring

  Files Moved to Appropriate Modules

  Core object lifecycle files moved from rendering/ to core/:
  - CHanaObj__Free_40C1E4.cpp - Central object lifecycle management
  - CHanaObj__NewFrameT3EC_S354.cpp - Object creation, scene hierarchy, matrix stack
  - MemAlloc_40DEF7.cpp - Core memory management (GlobalAlloc/GlobalFree, heap ref counting)

  New Modules Created

  ┌───────────────────────────┬──────────┬───────────────────────────────────────────────────────────────────────────┐
  │           File            │ Category │                                 Functions                                 │
  ├───────────────────────────┼──────────┼───────────────────────────────────────────────────────────────────────────┤
  │ src/core/timing.cpp       │ Core     │ GetTimerScaleFactor, SetTimerScaleFactor, GetFrameTime,                   │
  │                           │          │ FrameTimer_BeginFrame, FrameTimer_EndFrame                                │
  ├───────────────────────────┼──────────┼───────────────────────────────────────────────────────────────────────────┤
  │ src/core/math.cpp         │ Core     │ IntPow, ZeroPadNumberToString, FormatFileLastWriteTime                    │
  ├───────────────────────────┼──────────┼───────────────────────────────────────────────────────────────────────────┤
  │ src/core/dsound.cpp       │ Core     │ LoadWav, LoadWavToDS3DBuffer, DSErrToString, DDErrToString                │
  ├───────────────────────────┼──────────┼───────────────────────────────────────────────────────────────────────────┤
  │ src/ui/text.cpp           │ UI       │ DrawTextOnSurfaceSpaced, DrawTextOnSurface                                │
  ├───────────────────────────┼──────────┼───────────────────────────────────────────────────────────────────────────┤
  │ src/ui/dialog.cpp         │ UI       │ ShowFadeDialog                                                            │
  ├───────────────────────────┼──────────┼───────────────────────────────────────────────────────────────────────────┤
  │ src/resource/datafile.cpp │ Resource │ LoadDataFiles                                                             │
  └───────────────────────────┴──────────┴───────────────────────────────────────────────────────────────────────────┘

  Mixed Files Cleaned Up

  - PlayScreenFade.cpp - Removed 5 timing functions (moved to core/timing.cpp)
  - SetFogEnable_40DFB0.cpp - Removed text drawing, math, dialog, and datafile functions (kept only fog + sprite
  methods)

  Build System & Registration Updated

  - hnhmods.vcxproj - Added all 6 new ClCompile entries
  - exemain.cpp - Added registration calls for new modules
  - hnh_main.cpp - Added registration calls for new modules
  - shared.hpp - Removed old forward declarations, added new registration function declarations

  Build System & Registration Updated

  - hnhmods.vcxproj - Added all 6 new ClCompile entries
  - exemain.cpp - Added registration calls for new modules
  - hnh_main.cpp - Added registration calls for new modules
  - shared.hpp - Removed old forward declarations, added new registration function declarations

  Final Directory Structure

  src/
  ├── core/          # Memory, timing, math, hooks, dsound, object lifecycle
  ├── rendering/     # Fog, sprites, screen fade, frame drawing
  ├── scene/         # Gameplay scenes, frames, morp

  src/
  ├── core/          # Memory, timing, math, hooks, dsound, object lifecycle
  ├── rendering/     # Fog, sprites, screen fade, frame drawing
  ├── scene/         # Gameplay scenes, frames, morp
  ├── audio/         # Sound effects, dsound
  ├── input/         # Input handling
  ├── ui/            # Text, dialog, menus
  ├── resource/      # Bitmaps, data files
  ├── script/        # Script parsing
  └── video/         # Video playback

  The codebase is now properly organized by engine subsystem, making it much easier to navigate and maintain.

===

 New Directory Structure (src/)

  src/
  ├── core/                    # Core engine infrastructure
  │   ├── dx7.hpp/cpp         # D3DX type definitions, interfaces, function pointers
  │   ├── hnh_hook.hpp/cpp    # MinHook wrapper (hnh_Hook, hnh_HookOn/Off)
  │   ├── shared.hpp          # Extern declarations for globals/function pointers
  │   ├── struct.hpp/cpp      # Packed struct definitions (CHanaFrame, CHanaMesh, etc.)
  │   └── WinMain_485CE0.cpp  # Entry point
  ├── rendering/               # D3D7/D3DX rendering pipeline
  │   ├── ProcessFrame_40600C.cpp      # Recursive frame renderer
  │   ├── CHanaObj__NewFrameT3EC_S354.cpp
  │   ├── CHanaObj__Free_40C1E4.cpp
  │   ├── SetFogEnable_40DFB0.cpp
  │   ├── PlayScreenFade.cpp
  │   └── MemAlloc_40DEF7.cpp
  ├── scene/                   # Scene management & gameplay scenes
  │   ├── GameMainLoop_47F013.cpp      # Main loop with scene dispatch (types 1-6)
  │   ├── PlayOdsDialogueScene_477F90.cpp  # ODS dialogue (type 1)
  │   ├── PlayExploring_45BCAE.cpp     # Map exploration/battle (type 2)
  │   ├── PlayHunting_44C38D.cpp       # VS-battle/duel (type 3)
  │   ├── PlayAssault_4703AE.cpp       # Assault (type 4)
  │   ├── PlayTugOfWar_45460A.cpp      # Tug of war minigame
  │   ├── PlayCutInScene_46A76F.cpp    # Cut-in scenes
  │   ├── SetupHeroEntry_4593E0.cpp    # Hero setup
  │   └── GameCustomLoop.cpp           # Custom game loop
  ├── audio/                   # DirectSound wrappers
  │   ├── LoadSoundEffects_47EB7F.cpp  # Sound effect loading
  │   └── DSErrToString_423CE7.cpp
  ├── input/                   # Input handling
  │   ├── RestartInputThread.cpp
  │   ├── WndProcTitleMenu.cpp
  │   └── WndProcCheckSystem_485FC2.cpp
  ├── ui/                      # Menus & UI
  │   ├── InGameMenu_4799E2.cpp
  │   ├── SystemMenu_4655AB.cpp
  │   ├── ShowTitleMenu.cpp
  │   ├── MenuCharSelect.cpp
  │   └── RunModeSelectScreen.cpp
  ├── video/                   # Video playback
  │   └── PlayVideoWith3DAudio_4791A3.cpp
  ├── resource/                # File loading & path resolution
  │   ├── CDROM_VerifyDiscSignature_485C50.cpp
  │   ├── CheckInstalledDirRoot_4869A7.cpp
  │   └── CheckRunGame_4863C8.cpp
  └── script/                  # ODS/ODF/SEK parsing & script execution
      ├── ParseODS_483932.cpp
      ├── ParseODFContent_441A5D.cpp
      └── ParseExecStr_487D89.cpp

  Changes Made

  1. Created 9 module directories under src/
  2. Moved 38 source files into appropriate modules
  3. Updated all #include directives in subdirectory files to use relative paths (e.g., #include "../core/dx7.hpp")
  4. Updated hnhmods.vcxproj with new file paths for all ClInclude and ClCompile entries
  5. Updated exemain.cpp and hnh_main.cpp to reference the new core header paths

  The core/ files retain local includes (e.g., #include "dx7.hpp"), while all subdirectory files use ../core/ prefixes.
  The console.hpp header remains accessible via the project's include path (SB3ImGuiHook).


====


  Analysis of audio\ Module

  LoadSoundEffects_47EB7F.cpp contains 5 functions:

  ┌──────────────────────────────────┬──────────────────────────┬────────────────────────────┬──────────────────────┐
  │             Function             │         Category         │          Used By           │    Recommendation    │
  ├──────────────────────────────────┼──────────────────────────┼────────────────────────────┼──────────────────────┤
  │                                  │ Scene audio lifecycle    │                            │                      │
  │ hook_LoadSoundEffects_47EB7F     │ (loads UI effects,       │ GameMainLoop only          │ Keep in audio/ -     │
  │                                  │ footsteps, darken        │                            │ scene-specific init  │
  │                                  │ surface)                 │                            │                      │
  ├──────────────────────────────────┼──────────────────────────┼────────────────────────────┼──────────────────────┤
  │                                  │ Scene audio lifecycle    │                            │ Keep in audio/ -     │
  │ hook_ReleaseSoundEffects         │ cleanup                  │ GameMainLoop only          │ scene-specific       │
  │                                  │                          │                            │ cleanup              │
  ├──────────────────────────────────┼──────────────────────────┼────────────────────────────┼──────────────────────┤
  │                                  │ Core WAV loader (mmio →  │ 12 xrefs: menus, battles,  │ Move to              │
  │ hook_LoadWav_422E7B              │ DirectSound buffer)      │ ParseExecStr,              │ core/dsound.cpp      │
  │                                  │                          │ LoadSoundEffects           │                      │
  ├──────────────────────────────────┼──────────────────────────┼────────────────────────────┼──────────────────────┤
  │                                  │ Core 3D WAV loader (with │ 9 xrefs: PlayHunting,      │ Move to              │
  │ hook_LoadWavToDS3DBuffer_42277E  │  3D positioning)         │ PlayAssault, ParseOds3DON, │ core/dsound.cpp      │
  │                                  │                          │  LoadSoundEffects          │                      │
  ├──────────────────────────────────┼──────────────────────────┼────────────────────────────┼──────────────────────┤
  │ register_LoadSoundEffects_47EB7F │ Hook registration        │ -                          │ Stays with its       │
  │                                  │                          │                            │ functions            │
  └──────────────────────────────────┴──────────────────────────┴────────────────────────────┴──────────────────────┘

  DSErrToString_423CE7.cpp contains 3 functions:

  ┌───────────────────────────────┬───────────────────────────────┬────────────┬───────────────────────────────────┐
  │           Function            │           Category            │  Used By   │          Recommendation           │
  ├───────────────────────────────┼───────────────────────────────┼────────────┼───────────────────────────────────┤
  │ hook_DSErrToString_423CE7     │ DirectSound error → string    │ Debug      │ Move to core/dsound.cpp           │
  │                               │ (diagnostic)                  │ logging    │                                   │
  ├───────────────────────────────┼───────────────────────────────┼────────────┼───────────────────────────────────┤
  │ hook_DDErrToString_41898E     │ DirectDraw error → string     │ Debug      │ Move to core/dsound.cpp (or       │
  │                               │ (diagnostic)                  │ logging    │ core/ddraw.cpp)                   │
  ├───────────────────────────────┼───────────────────────────────┼────────────┼───────────────────────────────────┤
  │ register_DSErrToString_423CE7 │ Hook registration             │ -          │ Stays with its functions          │
  └───────────────────────────────┴───────────────────────────────┴────────────┴───────────────────────────────────┘

  ---
  Recommended Restructuring

  1. Create core/dsound.cpp (new) - Core DirectSound utilities

  Move these generic, widely-used functions:
  - LoadWav_422E7B (0x422E7B)
  - LoadWavToDS3DBuffer_42277E (0x42277E)
  - FreeSoundStruct_422C72 (referenced in ReleaseSoundEffects - need to locate)
  - DSErrToString_423CE7 (0x423CE7)
  - DDErrToString_41898E (0x41898E)

  2. Rename audio/LoadSoundEffects_47EB7F.cpp → audio/sound_manager.cpp

  Keep only scene-lifecycle functions:
  - LoadSoundEffects_47EB7F (0x47EB7F)
  - ReleaseSoundEffects_47EEEC (0x47EEEC)

  3. The darken overlay surface (g_pSurfaceDarkenBmp_52F1A8)

  Currently loaded in LoadSoundEffects but it's a DDraw surface for UI rendering. Could move to rendering/ but it's tied
  to the audio load/release cycle called from GameMainLoop. Best to leave in audio/sound_manager.cpp for now.


===

 Input Module Restructuring Analysis

  Current State

  All three files are in src/input/:
  - RestartInputThread.cpp — Input thread management (double-buffered ring buffer, mouse/keyboard capture)
  - WndProcTitleMenu.cpp — Title menu window proc + rendering + bitmap handling + config screen UI
  - WndProcCheckSystem_485FC2.cpp — System startup window proc + D3D/DirectSound init + system checks

  ---
  Recommendation: Split by Subsystem

  ┌──────────────────────────────────────────────────────────────┬───────────────┬──────────────────────────────────┐
  │                       File / Functions                       │ Target Module │            Rationale             │
  ├──────────────────────────────────────────────────────────────┼───────────────┼──────────────────────────────────┤
  │                                                              │               │ Pure input: thread lifecycle,    │
  │ RestartInputThread.cpp (all)                                 │ input/        │ ring buffer, cursor/keyboard     │
  │                                                              │               │ state                            │
  ├──────────────────────────────────────────────────────────────┼───────────────┼──────────────────────────────────┤
  │ WndProcTitleMenu.cpp → hook_WndProcTitleMenu_428C11 +        │               │ Title menu is a UI scene —       │
  │ TitleMenu_OnTimer/Paint/Input                                │ ui/           │ window proc, hit-testing,        │
  │                                                              │               │ rendering, config screen         │
  ├──────────────────────────────────────────────────────────────┼───────────────┼──────────────────────────────────┤
  │ WndProcTitleMenu.cpp → LoadBmp/FreeBmp,                      │ resource/ or  │ Bitmap loading/palette utilities │
  │ CreatePaletteFromBuffer, DrawTextPairs                       │ rendering/    │  are resource/rendering          │
  │                                                              │               │ primitives                       │
  ├──────────────────────────────────────────────────────────────┼───────────────┼──────────────────────────────────┤
  │ WndProcTitleMenu.cpp → GetNthActiveVideoMode,                │ rendering/    │ Video mode enumeration and       │
  │ GetNthValidDimensionString, UpdateRenderOptionsCheckboxes    │               │ renderer option sync             │
  ├──────────────────────────────────────────────────────────────┼───────────────┼──────────────────────────────────┤
  │ WndProcCheckSystem_485FC2.cpp →                              │ scene/ or     │ Startup sequence: CD check →     │
  │ hook_WndProcCheckSystem_485FC2, OnCheckSystem, OnEngineInit  │ core/         │ title menu → engine init (scene  │
  │                                                              │               │ bootstrap)                       │
  ├──────────────────────────────────────────────────────────────┼───────────────┼──────────────────────────────────┤
  │ WndProcCheckSystem_485FC2.cpp → D3DDeinit,                   │               │ D3D device init/teardown, pixel  │
  │ Renderer_InitializeTrigTablesAndPixelFormat,                 │ rendering/    │ format, device enumeration       │
  │ AllocateDevicesDescArray                                     │               │                                  │
  ├──────────────────────────────────────────────────────────────┼───────────────┼──────────────────────────────────┤
  │ WndProcCheckSystem_485FC2.cpp → HanaDS_Init/Shutdown,        │ audio/        │ DirectSound init/teardown, 3D    │
  │ HanaDS_Create3DListener, HanaHeap_*, HanaDS_*Heap            │               │ listener, audio heap             │
  ├──────────────────────────────────────────────────────────────┼───────────────┼──────────────────────────────────┤
  │ WndProcCheckSystem_485FC2.cpp → Renderer_CleanupFont,        │ rendering/ or │ Font management for UI rendering │
  │ SetUiFont_419BCD                                             │  ui/          │                                  │
  └──────────────────────────────────────────────────────────────┴───────────────┴──────────────────────────────────┘

  ---
  Proposed New Structure

  src/
  ├── input/
  │   └── RestartInputThread.cpp         # unchanged (pure input)
  ├── ui/
  │   ├── WndProcTitleMenu.cpp           # title menu window proc + input + paint
  │   └── TitleMenuConfig.cpp            # (extracted) config screen logic
  ├── scene/
  │   └── WndProcCheckSystem.cpp         # startup window proc (bootstrap sequence)
  ├── rendering/
  │   ├── D3DInit.cpp                    # D3DDeinit, Renderer_InitializeTrigTablesAndPixelFormat,
  AllocateDevicesDescArray
  │   ├── Font.cpp                       # Renderer_CleanupFont, SetUiFont_419BCD
  │   └── VideoMode.cpp                  # GetNthActiveVideoMode, GetNthValidDimensionString,
  UpdateRenderOptionsCheckboxes
  ├── audio/
  │   ├── DSoundInit.cpp                 # HanaDS_Init/Shutdown, HanaDS_Create3DListener, HanaHeap_*, HanaDS_*Heap
  │   └── dsound.cpp                     # (existing) generic DSound utilities
  └── resource/
      └── Bitmap.cpp                     # LoadBmp_420DF0, FreeBmp_4211ED, CreatePaletteFromBuffer, DrawTextPairs

  ---
  Hook Registration Impact

  Each module's register_* function should only hook what it owns:

  ┌───────────┬────────────────────────────────────┬─────────────────────────────────────────────────────────────────┐
  │  Module   │         Register Function          │                              Hooks                              │
  ├───────────┼────────────────────────────────────┼─────────────────────────────────────────────────────────────────┤
  │ input     │ register_RestartInputThread_481AE4 │ 0x481AE4, 0x481637, 0x4817B1, 0x4811FA, 0x481B37, 0x4815EC      │
  ├───────────┼────────────────────────────────────┼─────────────────────────────────────────────────────────────────┤
  │ ui        │ register_WndProcTitleMenu_428C11   │ 0x428C11                                                        │
  ├───────────┼────────────────────────────────────┼─────────────────────────────────────────────────────────────────┤
  │ resource  │ register_BitmapLoading (new)       │ 0x420DF0, 0x4211ED, 0x421095, 0x428BC1                          │
  ├───────────┼────────────────────────────────────┼─────────────────────────────────────────────────────────────────┤
  │ rendering │ register_VideoMode (new)           │ 0x42833C, 0x428A7C, 0x42889B                                    │
  ├───────────┼────────────────────────────────────┼─────────────────────────────────────────────────────────────────┤
  │ scene     │ register_WndProcCheckSystem_485FC2 │ 0x485FC2                                                        │
  ├───────────┼────────────────────────────────────┼─────────────────────────────────────────────────────────────────┤
  │ rendering │ register_D3DInit (new)             │ 0x40AC7C, 0x418620, 0x40AEFB, 0x41888E, 0x419BCD                │
  ├───────────┼────────────────────────────────────┼─────────────────────────────────────────────────────────────────┤
  │ audio     │ register_DSoundInit (new)          │ 0x422D50, 0x422690, 0x422E14, 0x423CCC, 0x427520, 0x424886,     │
  │           │                                    │ 0x427551, 0x42489D                                              │
  └───────────┴────────────────────────────────────┴─────────────────────────────────────────────────────────────────┘

  ---
  Next Steps

  1. Create ui/ module — move WndProcTitleMenu.cpp there, extract config screen helpers to TitleMenuConfig.cpp
  2. Create scene/ module — move WndProcCheckSystem.cpp there (rename from WndProcCheckSystem_485FC2.cpp)
  3. Create rendering/D3DInit.cpp, rendering/Font.cpp, rendering/VideoMode.cpp — extract D3D/font/video-mode functions
  4. Create audio/DSoundInit.cpp — extract DirectSound init/heap functions
  5. Create resource/Bitmap.cpp — extract bitmap/palette/text functions
  6. Update hnhmods.vcxproj with new file paths
  7. Update hnh_main.cpp / exemain.cpp to call new register functions


===


  Restructuring Summary

  New Module Structure

  Module: input/
  Files: RestartInputThread.cpp
  Responsibility: Pure input: thread lifecycle, double-buffered ring buffer (30 slots), mouse/keyboard capture, cursor
    pinning
  ────────────────────────────────────────
  Module: ui/
  Files: WndProcTitleMenu.cpp, ShowTitleMenu.cpp, InGameMenu_4799E2.cpp, MenuCharSelect.cpp, RunModeSelectScreen.cpp,
    SystemMenu_4655AB.cpp
  Responsibility: All UI scenes: title menu, in-game menu, character select, mode select, system menu
  ────────────────────────────────────────
  Module: resource/
  Files: Bitmap.cpp, CDROM_VerifyDiscSignature_485C50.cpp, CheckInstalledDirRoot_4869A7.cpp, CheckRunGame_4863C8.cpp
  Responsibility: Bitmap loading/palette/text rendering, CD verification, install path checks
  ────────────────────────────────────────
  Module: rendering/
  Files: VideoMode.cpp, D3DInit.cpp, CHanaObj__Free_40C1E4.cpp, CHanaObj__NewFrameT3EC_S354.cpp, MemAlloc_40DEF7.cpp,
    PlayScreenFade.cpp, ProcessFrame_40600C.cpp, SetFogEnable_40DFB0.cpp
  Responsibility: D3D device init/teardown, video mode enumeration, trig tables, pixel format, font, fog, frame
    processing
  ────────────────────────────────────────
  Module: scene/
  Files: WndProcCheckSystem.cpp, GameMainLoop_47F013.cpp, GameCustomLoop.cpp, PlayAssault_4703AE.cpp,
    PlayCutInScene_46A76F.cpp, PlayExploring_45BCAE.cpp, PlayHunting_44C38D.cpp, PlayOdsDialogueScene_477F90.cpp,
    PlayTugOfWar_45460A.cpp, SetupHeroEntry_4593E0.cpp
  Responsibility: Startup bootstrap, main game loop, all gameplay scenes
  ────────────────────────────────────────
  Module: audio/
  Files: DSoundInit.cpp, LoadSoundEffects_47EB7F.cpp, dsound.cpp
  Responsibility: DirectSound init/heap/3D listener, sound effect loading, generic DSound utilities
  ────────────────────────────────────────
  Module: script/
  Files: ParseExecStr_487D89.cpp, ParseODFContent_441A5D.cpp, ParseODS_483932.cpp
  Responsibility: Script/ODF/ODS parsing
  ────────────────────────────────────────
  Module: video/
  Files: PlayVideoWith3DAudio_4791A3.cpp
  Responsibility: Video playback with 3D audio
  ────────────────────────────────────────
  Module: core/
  Files: dsound.cpp, dx7.cpp, hnh_hook.cpp, struct.cpp, WinMain_485CE0.cpp
  Responsibility: Shared utilities, MinHook wrapper, common structs

  Key Changes

  1. Split WndProcTitleMenu.cpp → ui/WndProcTitleMenu.cpp (window proc + UI logic) + resource/Bitmap.cpp
  (bitmap/palette/text) + rendering/VideoMode.cpp (video mode enumeration + renderer options)
  2. Split WndProcCheckSystem_485FC2.cpp → scene/WndProcCheckSystem.cpp (startup window proc) + rendering/D3DInit.cpp
  (D3D init/teardown + font) + audio/DSoundInit.cpp (DirectSound init/heap/3D listener)
  3. Updated hnhmods.vcxproj with new file paths, removed old input/WndProcCheckSystem_485FC2.cpp and
  input/WndProcTitleMenu.cpp
  4. Updated hnh_main.cpp and exemain.cpp to call new register functions:
    - register_D3DInit(), register_VideoMode(), register_BitmapLoading(), register_DSoundInit()

  Hook Registration Mapping

  ┌────────────────────────────────────┬─────────────────────────────────────────────────────────────────────────────┐
  │         Register Function          │                                    Hooks                                    │
  ├────────────────────────────────────┼─────────────────────────────────────────────────────────────────────────────┤
  │ register_RestartInputThread_481AE4 │ 0x481AE4, 0x481637, 0x4817B1, 0x4811FA, 0x481B37, 0x4815EC                  │
  ├────────────────────────────────────┼─────────────────────────────────────────────────────────────────────────────┤
  │ register_WndProcTitleMenu_428C11   │ 0x428C11                                                                    │
  ├────────────────────────────────────┼─────────────────────────────────────────────────────────────────────────────┤
  │ register_BitmapLoading             │ 0x420DF0, 0x4211ED, 0x421095, 0x428BC1                                      │
  ├────────────────────────────────────┼─────────────────────────────────────────────────────────────────────────────┤
  │ register_VideoMode                 │ 0x42833C, 0x428A7C, 0x42889B                                                │
  ├────────────────────────────────────┼─────────────────────────────────────────────────────────────────────────────┤
  │ register_WndProcCheckSystem_485FC2 │ 0x485FC2                                                                    │
  ├────────────────────────────────────┼─────────────────────────────────────────────────────────────────────────────┤
  │ register_D3DInit                   │ 0x40AC7C, 0x418620, 0x40AEFB, 0x41888E, 0x419BCD                            │
  ├────────────────────────────────────┼─────────────────────────────────────────────────────────────────────────────┤
  │ register_DSoundInit                │ 0x422D50, 0x422690, 0x422E14, 0x423CCC, 0x427520, 0x424886, 0x427551,       │
  │                                    │ 0x42489D                                                                    │
  └────────────────────────────────────┴─────────────────────────────────────────────────────────────────────────────┘

===



# Changelog

## Unreleased

- Menu: Requires DearModdingUI 0.3.0 or newer. Older hosts show no Addictol menu.
- Menu: The menu search finds every setting and opens it, and a changed setting shows when it needs a restart.
- Menu: The Modules page opens the setting of a disabled module and shows skip reasons in full.
- Menu: Failed modules and facegen exceptions that did not resolve appear on DearModdingUI's Health page.
- Menu: Facegen exceptions save on every add, edit and remove. An entry whose plugin is not loaded no longer blocks saving the others.
- Menu: The Home page links open Addictol's Nexus Mods and GitHub pages again.
- Settings: Comments in `Addictol.toml` stay in English when the menu saves in another language.
- Added the "Texture Upload Wait" module, fixing corrupted textures and crashes during heavy loading.
- Encounter Zone Reset now applies only when leaving exterior zones on foot, so unloading nearby cells no longer restarts the timer.
- Encounter Zone Reset: Fixed interiors such as Super Duper Mart respawning enemies but not loot, locks or traps; an interior now resets once it has been left alone for the full respawn time, even if you passed by outside.
- Turning off telemetry now also disables operation profiling, plugin timing and slow-plugin warnings, even if individually enabled.
- Added the "Fixed LooseStream Recreate Buffer" module, fixes a unperfomance reading loose files.
- Warn To Leave Crash now also covers characters who walk up and wait to talk to you.
- Skinned Decal Crash now also covers decal cleanup running while new hits land.
- Removed the "Anim Signed Crash" module; the game already rejects the event IDs it guarded against.
- Removed the "Workbench Swap" module; it broke the game's locks during ordinary waits, which could leave quest and dialogue scripts missing after startup.
- Reference Handle Limit Warning: running out of handles returns an empty handle again instead of a leftover one.
- Over 30 older modules now check the game code before patching and log why they skip when it does not match.
- Added the "Missing Record Hang" module, fixing endless loading at startup when a mod refers to an NPC package or landscape grass that no longer exists. Bug found by uniwars' fixes for Skyrim; reimplemented for Fallout 4.
- Added the "Dialogue Reset Timer" module, fixing timed dialogue lines and repeatable speech challenges that came back late, or never when used after 23:00. Bug found by uniwars' fixes for Skyrim; reimplemented for Fallout 4.
- Added the "Magic Clock Drift" module, fixing timed effects running too fast, too slow or without end after long play sessions or many hours of waiting and sleeping. Bug found by uniwars' fixes for Skyrim; reimplemented for Fallout 4.
- Added the "Lost Melee Clicks" module, fixing quick attack and block taps being ignored with fists and melee weapons, and removing the short delay before melee attacks. Bug found by uniwars' fixes for Skyrim; reimplemented for Fallout 4.
- Added the "Perk Regrant" module, fixing perks that stop working when a script or the console grants them a second time; affected saves are repaired when loaded. Bug found by uniwars' fixes for Skyrim; reimplemented for Fallout 4.
- Added the "Unequip All Freeze" module, fixing a permanent freeze when a script or console command unequips everything from an actor holding a Syringer or a Junk Jet. Bug found by Yuof's Crash Fix Compendium for Skyrim; reimplemented for Fallout 4.
- Added the "Detection Listener Crash" module, fixing a rare crash and memory corruption when a character detects an enemy and enters combat. Bug found by Yuof's Crash Fix Compendium for Skyrim; reimplemented for Fallout 4.
- Added the "Sandbox Area Crash" module, fixing a crash when an NPC starts a random conversation after the area it was relaxing in was removed or replaced. Bug found by Yuof's Crash Fix Compendium for Skyrim; reimplemented for Fallout 4.
- Added the "Precipitation Crash" module, fixing a crash when the game world is first drawn with bPrecipitation=0 in Fallout4.ini. Bug found by uniwars' fixes for Skyrim; reimplemented for Fallout 4.
- Added the "Path Follower Lock" module, fixing a rare crash when a script stops a distant or flying actor while it is traveling. Bug found by Yuof's Crash Fix Compendium for Skyrim; reimplemented for Fallout 4.
- Added the "Rumble Slot" module, fixing controller vibration going to the wrong controller, or to none, when the active controller is not the first one connected. Bug found by uniwars' fixes for Skyrim; reimplemented for Fallout 4.
- Added the "Resurrect Invisible" module, fixing characters staying invisible after being resurrected if they had been disintegrated or turned to ash. Bug found by uniwars' fixes for Skyrim; reimplemented for Fallout 4.
- Added the "Slow Time Overlap" module, fixing slow time ending early when two slow-time effects overlap, such as Jet with Nerd Rage or legendary armor. Bug found by uniwars' fixes for Skyrim; reimplemented for Fallout 4.
- Added the "Stale Fire Node" module, fixing crashes when an actor's weapon model is rebuilt, for example after a resurrection, and the game keeps using the muzzle node of the deleted model.
- Added the "Sun Shadow Flicker" module, fixing sun shadows that shimmer and slide every few seconds while the sun moves; they now follow the sun smoothly and stay equally sharp whichever way you look. Turn off bContinuousSunShadows to keep the game's hold and turn, for example with mods that reuse shadow maps between frames.
- Added the "Sun Occlusion Flush" module, which stops the game from forcing extra graphics work submissions each frame while it checks whether the sun is hidden. Found by Zzyxzz's Hitch Hunter and Fixes for Skyrim; reimplemented for Fallout 4.
- Added the "Combat Music Cutoff" module, fixing combat music that stops at once, instead of after a few seconds, when enemies lost you and found you again earlier in the fight. Bug found by uniwars' fixes for Skyrim; reimplemented for Fallout 4.
- Added the "Thunder Uptime" module, fixing thunder that strikes far too often, with extra radiation in radstorms, when Windows has been running for more than 24 days. Bug found by uniwars' fixes for Skyrim; reimplemented for Fallout 4.
- Added the "Pip-Boy Map Zoom" module, making the gamepad zoom of the Pip-Boy map run at the same speed at any frame rate. Bug found by uniwars' fixes for Skyrim; reimplemented for Fallout 4.
- Many Items: dropping more than 32767 of an item no longer erases ownership and other extra data from the dropped piles.
- Added the optional Weapon Light Fix to keep weapon lights attached after throwing a grenade or placing a mine.

## 1.9.0

- Added the "HBAO Skip SAO" module, saving GPU time by skipping the game's ambient occlusion passes that HBAO+ overwrites.
- Added the "PipBoy Inventory" module, rebuilding only changed Pip-Boy inventory entries to reduce hitches with large inventories while the Pip-Boy is open.
- Added the "Form Type Cache" module, fixing a rare crash where a record loaded on one thread could be given another record's type by the game's shared signature lookup cache.
- Telemetry: Added Form Type Audit, which counts record type lookups where the game's shared cache returned the wrong type; with Form Type Cache off the game's answer is still returned.
- Added the "Post Load Update" module, ending the Papyrus catch-up after a door, fast travel or coc as soon as scripts are idle, instead of always holding the loading screen for 500 ms.
- Added the "Load Queue Wait" module, checking for finished loading work every 1 ms instead of every 50 ms while a loading screen waits on it.
- Added the "Load Fade Hold" module, shortening the black hold after a loading screen closes, before the fade-in starts.
- Added the "File Cache Freeze" module, fixing loading that hangs forever once the game's file cache runs out of free entries.
- Added the "Warn To Leave Crash" module, fixing a crash when a home owner warns the player to leave and pursues them. Bug found by Yuof's Crash Fix Compendium for Skyrim; reimplemented for Fallout 4.
- Added the "Skinned Decal Crash" module, fixing crashes and memory corruption when several projectiles hit the same character in one frame. Bug found by Yuof's Crash Fix Compendium for Skyrim; reimplemented for Fallout 4.
- Added the "Foot IK Raycast Crash" module, fixing a use-after-free crash when more than 50 characters with foot IK are loaded at once. Bug found by Yuof's Crash Fix Compendium for Skyrim; reimplemented for Fallout 4.
- Added the "Save Initial Data Crash" module, fixing a crash when a script lets go of a created reference that has no cell, such as an item now held in an inventory.
- InputSwitch: Fixed the camera snapping straight up or down when moving the mouse after using a controller.
- InputSwitch: Fixed the active device flipping without deliberate input, such as a nudged mouse, a drifting stick or the cursor reappearing on its own.
- InputSwitch: Fixed the Pip-Boy cursor jumping to an edge of the map when switching between controller and mouse; it now restarts mid-screen.
- CreateD3DAndSwapchain: Fixed an OG/NG startup crash when no fullscreen display mode matches the configured resolution.
- Added the "Texture Array Slice Crash" module, fixing a crash when a texture array, such as an NPC's face tints, is released while the streamer is still loading one of its slices.
- TextureCreateCrash: A streaming texture whose mip change D3D11 refuses keeps its current texture instead of losing it.
- UtilityShader: Fixed NG/AE crashes in alpha-tested LOD shadows that the fix let through.
- Added the "Effect Item Conditions" module: conditions of an effect whose magic effect is missing or the wrong type no longer attach to the previous effect.
- Fixed preload modules that skip, such as Plugin Hooks with both of its features off, being reported as failed installs.
- StringPoolRelease: Logs which code released an invalid string instead of silently swallowing the crash.
- Added the "Cubemap Array" module, fixing material cubemap reflections that turn off or scramble when one cubemap has an unexpected size, format or mip count; it replaces the Fix Cubemaps xEdit script.
- LeveledListCrash: Also guards plugin and save loading, and no longer refuses entries that reuse an empty slot.
- Threads: The engine's IO and model-loader threads no longer stay below normal priority, and the main thread now gets its highest-priority boost.
- Telemetry: Fixed a startup hang on OG when plugin timing, image memory, image sampling, or the slow plugin warning is enabled.
- LoadScreen: Fixed frames that could skip drawing the loading UI.
- Removed the "Alt-Tab Fullscreen" module; set bFull Screen=0 and bBorderless=1 in Fallout4Prefs.ini for borderless fullscreen.
- Added the "Navmesh Location Crash" module, fixing a use-after-free crash when combat AI searches the navmesh for a valid location to attack from or return to.
- ControlSamplers: Stopped logging an error at startup when Community Shaders is not installed.
- CreatedRefBaseCrash: Fixed a save-load crash when a created reference has lost its base object.
- Added the "Slow Plugin Warning" module, logging a warning when an F4SE plugin takes over a second to load or handle a game event.
- Telemetry: Added Save Load Timing, which times the native load steps, Papyrus restore, and the loading screen.
- Telemetry: Form Load Timing also times startup: each step before the main menu and of the background game-data load, and how long the main menu waits before Continue can load.
- BSMTAManager: Fixed NG/AE rendering crashes in alpha-tested geometry (e.g. seaweed and foliage LOD), caused by objects being registered without their alpha-group state.
- HighResLocalMaps: Lifted the Cell Cap which caused certain areas to appear as if they were empty.
- Added the "Grim Reaper's Sprint AP Fix" module, fixes Grim Reaper's Sprint refilling Action Points only up to the permanent cap.
- NeverFadesSpotlight: Now disabled by default to avoid unintended spotlights from appearing for example at the Starlight Drive In.
- Added the "Fix Broken AudioDataSrc" module, fixing a crash, or a "BIG REQUESTED SIZE" assertion, when a streamed sound's data chunk claims more bytes than its file holds (#75).
- Added the "Tint Race Crash" module, fixing a save load crash when an NPC has tint data but no race.
- Added the "Shield Slot" module, stopping Shield Biped Slot Equipment from making the Player block on POV switch.
- Removed the "Light Order" and "Light Priority" modules.

## 1.8.0

- Menu: The facegen exception editor saves with Enter, cancels with Escape, and completes plugin names from the load order with Tab (DearModdingUI 2.1 hosts).
- Menu: The Modules and Telemetry Series tables sort by clicking a column header, and failed or skipped modules are highlighted (DearModdingUI 2.2 hosts).
- Menu: Settings page buttons, tooltips and search use the DearModdingUI host's language.
- Telemetry: Video memory is sampled on the render thread, so a failed query can no longer disable the menu page being drawn.
- ControlSamplers: Mip bias is left to Community Shaders when it is loaded, so it no longer overrides CS's upscaling bias or leaks into its other passes.
- AudioSwitch: Sounds are no longer muffled or silent after changing the default playback device; reverb, audio monitors and 3D audio follow the new device, and a failed or device-less switch keeps the current output and retries.
- PapyrusGC: Fixed a memory leak on NG/AE where every Papyrus struct the garbage collector removed was destroyed but never freed.
- MaxPapyrusOps: Fixed NG unfreezing the Papyrus VM through AE field offsets, which locked and wrote the wrong GameVM memory.
- Added the "Papyrus Leaks" module, releasing Papyrus scripts the engine leaves bound to destroyed inventory items and to unused plugin-form wrappers; existing saves are cleaned on load (#73).
- Added the "Archive Stream Close" module, fixing heap corruption when compressed BA2 streams close mid-read (#72).
- DownwardAiming: Fixed a crash when NPCs fire projectiles during parallel projectile updates (#71).
- Added module [EXPERIMENTAL] [AE latest only] Increase from 2^21 to 2^23 available BSPointerHandle's by reducing the internal QRefCount counter from 2^10 to 2^8.
- Added the "Custom Scale" module. Fixes issues such as ADS, Terminal and Furniture Positions when using a custom player scale.
- Added the "Texture Create Crash" module. The deferred renderer queue registered textures without checking whether D3D11 created them, so a description the runtime refuses crashed the worker thread instead of failing the load.
- ScaleformAllocator: Route Scaleform allocations through the selected heap backend and guard against dangling reference-count releases that corrupt Scaleform free-list links.
- ControlSamplers: Mip bias now applies only to the engine's material samplers, fixing incorrect results in other plugins' effects (e.g. Community Shaders Volumetric Shadows) and engine reflections.
- Added the "Effect Env Map Crash" module.
- LightOrder: Fixed previs discarding object light lists, which left glass and other objects lit only by the sun. Ported from doodlum's Lighting Fixes.
- LightPriority: Fixed objects lit by more than four lights receiving the four weakest instead of the four strongest. Ported from doodlum's Lighting Fixes.
- Added the "Leveled Item Health" module, fixing heap corruption when a leveled list at container entry 16 or later carries a health other than 100%, such as on NPCs after a death reload.
- QuestLogBloat: Repeatable quest stages no longer add duplicate quest log entries, and saves already bloated by them load without freezing.
- NeverFadesSpotlight: Fixed shadow-casting spotlights marked Never Fades being culled instead of skipping the distance check.
- MoonRotation: Fixed directional light so that the light matches the movement of the moon.
- EscapeFreeze: Fixed the root cause of the combat freeze instead of releasing stuck locks; nSleepTimer and nMaxLockCount were removed.
- FasterWorkshop: Fixed the Workshop Icon Lag Hook for NG.
- FasterWorkshop: Recipes without a filter keyword appear under the default category again, and a submenu's own keyword is skipped when checking for children, matching vanilla.
- LeveledListCrash: Fixed an issue where the module did not catch overflows.
- MaxPapyrusOps: Fixed an incorrect offset being used for OG/NG.
- ReferenceHandleLimit: Queue the save-and-quit only once when reference handles run out.
- SafeExit: Save Fallout4Prefs.ini on exit and quit to desktop immediately; removed nQuitGameDelayMs.
- LODDistance: Fixed cell object LOD flashing when references are enabled or built; no longer alters weapon mod filtering on NG/AE.
- InteriorNavCut: Rebuild the navmesh only when interior workshop cuts change; removed bInteriorNavCutMultiThreading.
- ThirdPersonSpeedMult: Reworked from SprintSpeedMult and enabled by default, apply SpeedMult to third-person sprint and sneak on vanilla behavior graphs.
- ArmorPenetration: Now disabled by default.

## 1.7.1

- Settings: Packages now ship with an auto-generated TOML configuration file.
- ShaderReferenceEffectLifetime: Detach shaders when their magic effect is destroyed instead of keeping the effect alive.
- SprintSpeedMult: Now disabled by default.

## 1.7.0

- Added the "Local Map Rotation" module.
- Added the "Radio Silence" module [EXPERIMENTAL].
- Added the "Shader Reference Effect Lifetime" module.
- Added the "Sprint Speed Mult" module.
- Added an in-game changelog.
- ControlSamplers: Fixed sampler lifetime handling.
- FullPrecisionDecals: Removed the membrane vertex-buffer swap, which caused single-frame screen flashes.
- LibDeflate: Added selectable stock, zlib, zlib-ng, ISA-L, and hybrid decompression backends.
- LoadOrder: Completely skip the Blacklist instead of deferring.
- LoadScreen: Removed the requirement for High FPS Physics Fix.
- MemoryManager: Reworked Voltek and added mimalloc, rpmalloc, and stock allocator options.
- Menu: Requires DearModdingUI 0.2.0. Facegen exceptions are edited in a dialog, Discard and Reload ask for confirmation, and save results appear as notifications.
- MoonRotation: Corrected the moon's orbit, direction, daily rise timing, and apparent size.
- Settings: Generate inline TOML documentation, save only nondefault overrides, and use AddictolCustom.toml instead of Addictol.toml when present.
- Telemetry: Added optional allocator and decompression operation profiling, and per-DLL CPU, memory, and F4SE callback time attribution.
- Other internal fixes and improvements.

## 1.6.0

- Added the "AIProcess 3DUpdateFlag" module.
- Added the "Armor Penetration" module.
- Added the "Attach Light Crash" module.
- Added the "CosaveIO" module.
- Added the "Crafting Menu Fix" module.
- Added the "Full Precision Decals" module.
- Added the "High Res Local Maps" module.
- Added the "Magic Keyword Crash" module.
- Added the "Menu" module.
- Added the "Moon Rotation" module.
- Added the "NPC Health Overflow Fix" module.
- Added the "Process Icon" module.
- Added the "Sprint Stutter" module.
- Added the "Water Jetpack Fix" module.
- Added support for DearModdingUI.
- Added and improved existing compatibility checks.
- Removed the "RobCo Patcher Cache" module.
- ArchiveLimits: Fixed the LoadChunks patch on OG.
- ArchiveLimits: Added 1.11.240.0 support.
- AudioSwitch: Reworked AudioProxy into AudioSwitch (XAudio2.7).
- ControlSamplers: Fixed a rare startup crash.
- EscapeFreeze: Only release locks orphaned by a terminated owner thread.
- FasterWorkshop: Fixed ClearBuiltMap never being called.
- LoadOrder: Further fixes to prevent plugin shuffling.
- LoadOrder: Prevent a kGameDataReady freeze for larger load orders.
- MagicEffectConditions: Cache the game setting.
- MemoryManager: Decreased memory usage.
- MemoryManager: Fixes and improvements.
- MaxPapyrusOps: Fixed the script page allocation guard.
- MaxStdIO: Set the proper limits for OG.
- PackageAllocateLocation: Fixed an AE-specific issue.
- Telemetry: Reworked the Profiler into Telemetry.
- Tints: Removed the IsDLCMasterOrCCFile patch.
- Other internal fixes and improvements.

## 1.5.2

- Various Audio Proxy improvements.
- Disabled bAudioProxy by default for now.
- Added a check for Companion Shoots At Player Fix.

## 1.5.1

- Fixed the MusicOverlap module if the user removes combat music.
- Added XAPO support for the AudioProxy module.

## 1.5.0

- Added the "Audio Proxy" module.
- Added the "Climate Load" module.
- Added the "Companion Stray Bullet" module.
- Added the "Crash Remove Ref" module.
- Added the "HUD Message Queue" module.
- Added the "Load Order" module.
- Added the "Magic Effect Conditions" module.
- Added the "Music Overlap" module.
- Added the "Puddle Cubemaps" module.
- Added the "RobCo Patcher Cache" module.
- Added the "Save Compression" module.
- Added the "String Pool Release" module.
- CrashLogger: Improved and expanded introspection.
- CrashLogger: Log __fastfail and fail-fast exceptions via VEH.
- CrashLogger: Recover the caller chain for null function-pointer calls.
- CrashLogger: Survive stack-overflow crashes.
- CrashLogger: Updated the .221 PDB (~41K symbols).
- AltTabFullscreen: Fixed black screen issues.
- ArchiveLimits: Fixed the LOD issue when over the limits.
- ReferenceHandleLimit: Improved and remade to save and quit.
- SmallBlockAllocator: Improved and upgraded.
- Other internal fixes and improvements.

## 1.4.1

- Fixed bullets disappearing.
- Scaleform: Allow more than a 2 GB heap size.

## 1.4.0

- Added the "Alt-Tab Fullscreen" module.
- Added the "Anim Signed Crash" module.
- Added the "Bethesda.net Crash" module.
- Added the "Depth of Field Fix" module.
- Added the "Downward Aiming" module.
- Added the "DPI Scaling" module.
- Added the "High Res Bloom" module.
- Added the "Muzzle Flash Light" module.
- Added the "PipBoy Cursor Constraints" module.
- Added the "Power Grid Scrap" module.
- Added the "Reference Handle Limit Warning" module.
- Added the "Texture Load Crash" module.
- Added the "Toggle Grass Command" module.
- Added the "Viewmodel Shading" module.
- CrashLogger: Added the .221 PDB (~34K symbols).
- CrashLogger: Restrict logging to AddictolCrashLogger.log.
- CreateD3DAndSwapchain: Fixed a faulty hook.
- PapyrusGCBug: Fixed NG ID issues.
- WorkbenchSoundFix: Fixed console log spam.
- Other internal fixes and improvements.

## 1.3.0

- Added the "Combat Music Fix" module.
- Added the "Workbench Sound Fix" module.
- Added the "Actor Save Bloat Fix" module.
- Added the "Utility Shader" module.
- Addictol: New config file layout.
- Addictol: Config validation and module load summary.
- CrashLogger: Added extra safeguards.
- CrashLogger: Improved stability under Wine.
- CrashLogger: Added a warning about AddictolCrashLogger.log.
- CrashLogger: Switched to a TOML config file format.
- CrashLogger: New config file layout.
- Facegen: Added support to change NPCs from save files.
- InitTints: Fixed an occasional error when loading the game.
- InputSwitch: Disabled by default.
- LoadScreen: Improved compatibility with High FPS Performance Fix.
- MaxPapyrusOps: Fixed a freeze with the ReloadScripts command.
- PapyrusGCFix: Fixed NG/AE issues.
- PapyrusGCFix: Enabled by default.
- SafeExit: Deferred to fix a deadlock that could occur.
- Other internal fixes and improvements.

## 1.2.0

- Added the "COM Init" module (compatibility with ALR).
- Added the "Papyrus GC Fix" module ("Long Save Bug Fix" mod).
- Added the "Performance Profiler" module.
- Added the "Save Added Sound Categories" module.
- ArchiveLimits: Fixed an incorrect register used for StartStreamingChunksPatch on old-gen.
- ArchiveLimits: Improved archive lookup to allow multiple concurrent thread access.
- ArchiveLimits: Optimized hashing operations.
- CheckInternetAccess: Fixed an issue when a custom WinHTTP.dll is present.
- CheckInternetAccess: This fixes the Creation Club being inaccessible.
- ControlSamplers: Fixed an incompatibility with "Fallout 4 Upscaler".
- Facegen: Fixed a potential crash when reading the config caused by a missing null check.
- Facegen: Improved exception lookup performance.
- FasterWorkshop: Eliminated double hash lookups.
- InitTints: Fixed the module on old-gen.
- InputSwitch: Fixed auto-device detection for F4SE's "GetMappedKey" function.
- LibDeflate: Various fixes and improvements.
- LoadScreen: Fixed an issue where the back buffer was never released.
- MemoryManager: Various fixes and improvements.
- CrashLogger: Various fixes and improvements.
- Other internal fixes and improvements.

## 1.1.0

- Added Faster Workshop (improvement for NG/AE).
- Added the Archive Limits patch (for any supported version).
- Fixed the Papyrus function and added function x-cell for GVCM compatibility.
- Fixed a crash on startup when enumerating certain monitor display modes.
- Added the BSMTAManager patch for rendering performance improvement.
- Added a Wine check for the InteriorNavCut patch, for multithread or not.
- Set the default mipbias to -1.0f and anisotropy to 16; fixed the patch for the upscaler, and Addictol now rehooks.
- Disable the load screen patch if high physics is not found; it mod needs for fast load save files, this mod supported 21:9 display, for 16:9 enough high physics.
- Added a DuplicateAddonNodeIndex warning.
- Added Stolen Power Armor Ownership.
- Added a patch fixing memory leaks if the user plays without internet.
- Fixed dropped items now renamed on many items.
- Removed a spam message that causes freezes if the user value condition constant == 1.

## 1.0.0

- Initial mod.

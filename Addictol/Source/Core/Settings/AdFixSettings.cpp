#include <Core/Settings/AdSettings.h>

namespace Addictol
{
	using namespace std::literals;

	static constexpr SettingText lsFixesGreyMovie{
		"$Setting_FixesGreyMovie",
		"Fixes a bug where movies that don't define \"BackgroundAlpha\" on their movie root could load with a grey background."
	};
	static constexpr SettingText lsFixesPackageAllocateLocation{
		"$Setting_FixesPackageAllocateLocation",
		"Fixes a crash when allocating the location for a package."
	};
	static constexpr SettingText lsFixesInitTints{
		"$Setting_FixesInitTints",
		"Removes a block when loading NPC tints from Fallout4.esm, as well as for NPCs with the IsChargenPresent flag set."
	};
	static constexpr SettingText lsFixesLODDistance{
		"$Setting_FixesLODDistance",
		"Fixes a loaded cell's distant object LOD briefly reappearing when a reference with distant LOD is enabled or built."
	};
	static constexpr SettingText lsFixesActorIsHostileToActor{
		"$Setting_FixesActorIsHostileToActor",
		"Fixes a crash when invoking Actor.IsHostileToActor with a none form."
	};
	static constexpr SettingText lsFixesBGSAIWorldLocationRefRadius{
		"$Setting_FixesBGSAIWorldLocationRefRadius",
		"Fixes a crash with BGSAIWorldLocationRefRadius when the target ref is null."
	};
	static constexpr SettingText lsFixesSafeExit{
		"$Setting_FixesSafeExit",
		"Fixes crashes/freezes related to exiting the game. Covers both F4SE-plugin shutdown crashes and the quit-to-desktop freeze."
	};
	static constexpr SettingText lsFixesUnalignedLoad{
		"$Setting_FixesUnalignedLoad",
		"Fixes a crash related to SIMD intrinsics with an aligned move on unaligned memory."
	};
	static constexpr SettingText lsFixesCellInit{
		"$Setting_FixesCellInit",
		"Fixes a crash where a form does not get converted to a form pointer on unloaded cells."
	};
	static constexpr SettingText lsFixesMaxStdIO{
		"$Setting_FixesMaxStdIO",
		"Sets the maximum stdio handles. -1 selects 512; the runtime cap is 2048 on OG and 8192 on NG/AE."
	};
	static constexpr SettingText lsFixesMovementPlanner{
		"$Setting_FixesMovementPlanner",
		"Fixes a bug where the Movement Planner crashes with non-actors."
	};
	static constexpr SettingText lsFixesCompanionStrayBullet{
		"$Setting_FixesCompanionStrayBullet",
		"Stops companions/teammates from shooting the player during and shortly after combat (re-equips their weapons on combat exit)."
	};
	static constexpr SettingText lsFixesEscapeFreeze{
		"$Setting_FixesEscapeFreeze",
		"Fixes a combat freeze (deadlock) in perk condition checks by evaluating them without the global condition lock."
	};
	static constexpr SettingText lsFixesIOChacher{
		"$Setting_FixesIOChacher",
		"Use disk cache for IO for less disk activity."
	};
	static constexpr SettingText lsFixesCosaveIO{
		"$Setting_FixesCosaveIO",
		"Buffers F4SE co-save reads into memory so loading a save issues one read instead of thousands of syscalls."
	};
	static constexpr SettingText lsFixesTESObjectREFRGetEncounterZone{
		"$Setting_FixesTESObjectREFRGetEncounterZone",
		"Fixes a crash when looking up the Encounter Zone on a reference that has not yet been initialized."
	};
	static constexpr SettingText lsFixesPipBoyLightInv{
		"$Setting_FixesPipBoyLightInv",
		"Fixes a crash when you have the PipBoy light on and are checking the inventory."
	};
	static constexpr SettingText lsFixesInteriorNavCut{
		"$Setting_FixesInteriorNavCut",
		"Fixes the engine bug that causes Workshop Navmesh cuts to persist throughout all interior cells."
	};
	static constexpr SettingText lsFixesMagicEffectApplyEvent{
		"$Setting_FixesMagicEffectApplyEvent",
		"Fixes a crash when Magic Effect Apply events are dispatched on null references."
	};
	static constexpr SettingText lsFixesMagicEffectConditions{
		"$Setting_FixesMagicEffectConditions",
		"Fixes a floating-point precision bug where magic-effect conditions eventually stop being re-evaluated during long sessions."
	};
	static constexpr SettingText lsFixesEncounterZoneReset{
		"$Setting_FixesEncounterZoneReset",
		"Prevents premature resets when leaving an exterior encounter zone on foot."
	};
	static constexpr SettingText lsFixesLeveledListCrash{
		"$Setting_FixesLeveledListCrash",
		"Prevents an issue where leveled lists can have over 255 entries, which will cause them to crash the game when they are resolved."
	};
	static constexpr SettingText lsFixesBakaMaxPapyrusOps{
		"$Setting_FixesBakaMaxPapyrusOps",
		"Fixes Script Page Allocation and the Toggle Scripts Command, adjusts the maximum papyrus operations per frame via nMaxPapyrusOpsPerFrame."
	};
	static constexpr SettingText lsFixesPapyrusGCBug{
		"$Setting_FixesPapyrusGCBug",
		"Fixes a critical bug in garbage collection that causes premature loop termination, preventing incremental GC starvation and \"Long Save Bug\"."
	};
	static constexpr SettingText lsFixesCreateD3DAndSwapchain{
		"$Setting_FixesCreateD3DAndSwapchain",
		"Fixes a crash on startup when enumerating certain monitor display modes."
	};
	static constexpr SettingText lsFixesCheckInternetAccess{
		"$Setting_FixesCheckInternetAccess",
		"Eliminates memory leaks if you have lost internet access."
	};
	static constexpr SettingText lsFixesStolenPowerArmorOwnership{
		"$Setting_FixesStolenPowerArmorOwnership",
		"Fixes an issue where the Player is never given proper ownership of stolen Power Armor Frames."
	};
	static constexpr SettingText lsFixesManyItems{
		"$Setting_FixesManyItems",
		"Fixes the Item Stack Limit, allowing you to add / drop more than 32767 items (stacked generation), similar to the Add/Drop7FFFPatch mods."
	};
	static constexpr SettingText lsFixesCombatMusic{
		"$Setting_FixesCombatMusic",
		"Fixes an issue where combat music can continue to loop when combat ends or when you load a save."
	};
	static constexpr SettingText lsFixesWorkbenchSound{
		"$Setting_FixesWorkbenchSound",
		"Fixes an issue where workbench sound effects loop infinitely on actors. This is commonly referred to as the \"Sewing Machine Sound Bug\"."
	};
	static constexpr SettingText lsFixesActorCauseSaveBloat{
		"$Setting_FixesActorCauseSaveBloat",
		"Removes unused ActorCause data from projectiles when a cell is unloaded to reduce save size."
	};
	static constexpr SettingText lsFixesBethesdaNetCrash{
		"$Setting_FixesBethesdaNetCrash",
		"Fixes a startup CTD on non-English Windows installs caused by Bethesda.net response headers containing non-ASCII characters."
	};
	static constexpr SettingText lsFixesUtilityShader{
		"$Setting_FixesUtilityShader",
		"Fixes a crash when a shader can't be found for a given technique id."
	};
	static constexpr SettingText lsFixesPipBoyCursorConstraints{
		"$Setting_FixesPipBoyCursorConstraints",
		"Automatically sets PipBoy Cursor Constraints based on PipBoy resolution for controllers."
	};
	static constexpr SettingText lsFixesMuzzleFlashLight{
		"$Setting_FixesMuzzleFlashLight",
		"Fixes a bug where the muzzle-flash light keeps illuminating the scene after the flash ends."
	};
	static constexpr SettingText lsFixesWeaponLightFix{
		"$Setting_FixesWeaponLightFix",
		"Keeps weapon lights such as the Laser Musket's glow attached after throwing a grenade or placing a mine."
	};
	static constexpr SettingText lsFixesPowerGridScrap{
		"$Setting_FixesPowerGridScrap",
		"Fixes a CTD when scrapping or wiring after a settlement mod has been removed, by cleaning up orphan power-grid entries left behind by deleted references."
	};
	static constexpr SettingText lsFixesViewmodelShading{
		"$Setting_FixesViewmodelShading",
		"Fixes wrong specular lighting on the first-person viewmodel caused by the eye-position vector missing the engine's per-frame light offset."
	};
	static constexpr SettingText lsFixesDofFix{
		"$Setting_FixesDofFix",
		"Fixes the first-person viewmodel getting blurred by depth-of-field (iron-sight ADS, dialogue camera) by re-rasterizing it after the DoF pass."
	};
	static constexpr SettingText lsFixesToggleGrassCommand{
		"$Setting_FixesToggleGrassCommand",
		"Fixes the \"ToggleGrass\" / \"tg\" command being a reference function in the AE versions of the game."
	};
	static constexpr SettingText lsFixesTextureLoadCrash{
		"$Setting_FixesTextureLoadCrash",
		"Fixes a crash if NiTexture is nullptr when created, fixes degrade level and also logs texture load errors."
	};
	static constexpr SettingText lsFixesTextureCreateCrash{
		"$Setting_FixesTextureCreateCrash",
		"Fixes a crash when the renderer registers a texture that D3D11 refused to create, such as a block-compressed texture whose top mip is not a multiple of 4."
	};
	static constexpr SettingText lsFixesSaveInitialDataCrash{
		"$Setting_FixesSaveInitialDataCrash",
		"Fixes a crash when a script releases a created reference that has no cell, such as an item that was moved into an inventory."
	};
	static constexpr SettingText lsFixesTextureArraySliceCrash{
		"$Setting_FixesTextureArraySliceCrash",
		"Fixes a crash when the texture streamer uploads into a texture array, such as an NPC's face tints, that was released while the slice was being read."
	};
	static constexpr SettingText lsFixesTextureUploadWait{
		"$Setting_FixesTextureUploadWait",
		"Waits for texture uploads to finish before reusing their data, preventing mixed-up textures and crashes under heavy loading."
	};
	static constexpr SettingText lsFixesFullPrecisionDecals{
		"$Setting_FixesFullPrecisionDecals",
		"Enables fixes for decal projection and effect-shader particles on full-precision meshes."
	};
	static constexpr SettingText lsFixesShaderReferenceEffectLifetime{
		"$Setting_FixesShaderReferenceEffectLifetime",
		"Prevents crashes when an actor with an active effect shader unloads by detaching the shader when its magic effect is destroyed."
	};
	static constexpr SettingText lsFixesMagicKeywordCrash{
		"$Setting_FixesMagicKeywordCrash",
		"Fixes a crash when a magic effect item has no effect setting."
	};
	static constexpr SettingText lsFixesEffectEnvMapCrash{
		"$Setting_FixesEffectEnvMapCrash",
		"Fixes a crash when an effect shader material has environment mapping enabled but no environment texture."
	};
	static constexpr SettingText lsFixesNavmeshLocationCrash{
		"$Setting_FixesNavmeshLocationCrash",
		"Fixes a crash when combat AI searches the navmesh for a valid location to attack from or return to."
	};
	static constexpr SettingText lsFixesWarnToLeaveCrash{
		"$Setting_FixesWarnToLeaveCrash",
		"Fixes a crash when a home owner warns the player to leave and starts to pursue them, or when a character walks up and waits to talk."
	};
	static constexpr SettingText lsFixesSkinnedDecalCrash{
		"$Setting_FixesSkinnedDecalCrash",
		"Fixes crashes and memory corruption when several projectiles hit the same character in one frame, or while the game cleans up old decals."
	};
	static constexpr SettingText lsFixesMissingRecordHang{
		"$Setting_FixesMissingRecordHang",
		"Fixes endless loading at startup when a mod refers to a missing NPC package or landscape grass."
	};
	static constexpr SettingText lsFixesDialogueResetTimer{
		"$Setting_FixesDialogueResetTimer",
		"Fixes timed dialogue lines and repeatable speech challenges returning late, or never when used shortly before midnight."
	};
	static constexpr SettingText lsFixesMagicClockDrift{
		"$Setting_FixesMagicClockDrift",
		"Fixes timed effects such as chems, healing and slow time running too fast, too slow or never ending after long play sessions or many hours of waiting and sleeping."
	};
	static constexpr SettingText lsFixesLostMeleeClicks{
		"$Setting_FixesLostMeleeClicks",
		"Fixes quick attack and block taps being ignored with fists and melee weapons, and removes the 50 ms delay on melee attacks."
	};
	static constexpr SettingText lsFixesPerkRegrant{
		"$Setting_FixesPerkRegrant",
		"Fixes perks losing their effect when a script or the console grants a perk the character already has, and repairs saves where this already happened."
	};
	static constexpr SettingText lsFixesUnequipAllFreeze{
		"$Setting_FixesUnequipAllFreeze",
		"Fixes a permanent freeze when a script or console command unequips everything from an actor holding a Syringer or a Junk Jet."
	};
	static constexpr SettingText lsFixesDetectionListenerCrash{
		"$Setting_FixesDetectionListenerCrash",
		"Fixes a rare crash and memory corruption when a character detects an enemy and enters combat."
	};
	static constexpr SettingText lsFixesSandboxAreaCrash{
		"$Setting_FixesSandboxAreaCrash",
		"Fixes a crash when an NPC tries to start a random conversation after the area it was relaxing in was removed or replaced."
	};
	static constexpr SettingText lsFixesPrecipitationCrash{
		"$Setting_FixesPrecipitationCrash",
		"Fixes a crash when the game world is first drawn with bPrecipitation=0 set in Fallout4.ini."
	};
	static constexpr SettingText lsFixesPathFollowerLock{
		"$Setting_FixesPathFollowerLock",
		"Fixes a rare crash when a script stops a distant or flying actor while the game is moving it along its path."
	};
	static constexpr SettingText lsFixesRumbleSlot{
		"$Setting_FixesRumbleSlot",
		"Fixes controller vibration going to the wrong controller, or to none, when the active controller is not the first one connected."
	};
	static constexpr SettingText lsFixesResurrectInvisible{
		"$Setting_FixesResurrectInvisible",
		"Fixes characters staying invisible after being resurrected if they had been disintegrated or turned to ash."
	};
	static constexpr SettingText lsFixesSlowTimeOverlap{
		"$Setting_FixesSlowTimeOverlap",
		"Fixes slow time ending early when two slow-time effects overlap, such as Jet with Nerd Rage or legendary armor."
	};
	static constexpr SettingText lsFixesStaleFireNode{
		"$Setting_FixesStaleFireNode",
		"Fixes crashes when an actor's weapon model is rebuilt and the game keeps using the old muzzle position, for example after a resurrection."
	};
	static constexpr SettingText lsFixesSunShadowFlicker{
		"$Setting_FixesSunShadowFlicker",
		"Stops sun shadows from shimmering and sliding while the sun moves, follows the sun every frame, and keeps them equally sharp whichever way you look."
	};
	static constexpr SettingText lsFixesSunOcclusionFlush{
		"$Setting_FixesSunOcclusionFlush",
		"Stops the game from forcing extra graphics work submissions each frame while it checks whether the sun is hidden."
	};
	static constexpr SettingText lsFixesCombatMusicCutoff{
		"$Setting_FixesCombatMusicCutoff",
		"Fixes combat music stopping at once, instead of after a few seconds, if enemies lost you and found you again earlier in the fight."
	};
	static constexpr SettingText lsFixesThunderUptime{
		"$Setting_FixesThunderUptime",
		"Fixes thunder striking far too often, with extra radiation in radstorms, when Windows has been running for more than 24 days."
	};
	static constexpr SettingText lsFixesPipBoyMapZoom{
		"$Setting_FixesPipBoyMapZoom",
		"Makes the gamepad zoom of the Pip-Boy map run at the same speed at any frame rate."
	};
	static constexpr SettingText lsFixesFootIkRaycastCrash{
		"$Setting_FixesFootIkRaycastCrash",
		"Fixes a crash when more than 50 characters with foot IK are loaded at once."
	};
	static constexpr SettingText lsFixesEffectItemConditions{
		"$Setting_FixesEffectItemConditions",
		"Stops conditions of an effect whose magic effect is missing or the wrong type from attaching to the previous effect."
	};
	static constexpr SettingText lsFixesCreatedRefBaseCrash{
		"$Setting_FixesCreatedRefBaseCrash",
		"Fixes a crash while loading a save when a created reference has lost its base object."
	};
	static constexpr SettingText lsFixesAttachLightCrash{
		"$Setting_FixesAttachLightCrash",
		"Fixes a crash when a light hit effect has no attach root."
	};
	static constexpr SettingText lsFixesDownwardAiming{
		"$Setting_FixesDownwardAiming",
		"Fixes a bug where shots don't fire properly if you're aiming downward while crouching on a ridge."
	};
	static constexpr SettingText lsFixesThirdPersonSpeedMult{
		"$Setting_FixesThirdPersonSpeedMult",
		"Makes the player's SpeedMult actor value affect third-person sprint and sneak speeds, matching first person."
	};
	static constexpr SettingText lsFixesSprintStutter{
		"$Setting_FixesSprintStutter",
		"Removes the first-person sprint camera micro-stutter by raising the position-delta snap threshold."
	};
	static constexpr SettingText lsFixesMoonRotation{
		"$Setting_FixesMoonRotation",
		"Corrects the lunar disc orientation during moon initialization."
	};
	static constexpr SettingText lsFixesCrashRemoveRefFix{
		"$Setting_FixesCrashRemoveRefFix",
		"Fixes a crash where remove reference function BGSObjectVisibilityManager class send no TESObjectREFR."
	};
	static constexpr SettingText lsFixesClimateLoad{
		"$Setting_FixesClimateLoad",
		"Fixes a bug where the game fails to properly apply sunrise and sunset data from Climate records if you load a saved game in an interior."
	};
	static constexpr SettingText lsFixesMusicOverlap{
		"$Setting_FixesMusicOverlap",
		"Fixes a bug where multiple music tracks are playing at the same time."
	};
	static constexpr SettingText lsFixesPuddleCubemaps{
		"$Setting_FixesPuddleCubemaps",
		"Blanks each worldspace's water environment-map cubemap to remove flicker on water puddles / blood pools (also removes water cubemap reflections)."
	};
	static constexpr SettingText lsFixesCubemapArray{
		"$Setting_FixesCubemapArray",
		"Fixes material cubemap reflections turning off when one cubemap has an unexpected size, format or mip count, by converting every cubemap into a fixed 128x128 array (replaces the Fix Cubemaps xEdit script)."
	};
	static constexpr SettingText lsFixesStringPoolRelease{
		"$Setting_FixesStringPoolRelease",
		"Catches the crash when the game releases an invalid string and logs which code released it."
	};
	static constexpr SettingText lsFixesLoadOrder{
		"$Setting_FixesLoadOrder",
		"Fixes multiple AE Load Order issues when the Creations Platform is enabled, including plugins being disabled or moved, inability to toggle some plugins in-game, and a freeze while loading."
	};
	static constexpr SettingText lsFixesHUDMessageQueue{
		"$Setting_FixesHUDMessageQueue",
		"Fixes a crash related to queued HUD messages on NG & AE."
	};
	static constexpr SettingText lsFixesWaterJetpackFix{
		"$Setting_FixesWaterJetpackFix",
		"Fixes a bug where entering water does not reset the Jetpack's state, allowing the Player to Jump / Fly again."
	};
	static constexpr SettingText lsFixesCraftingMenuFix{
		"$Setting_FixesCraftingMenuFix",
		"Reduces the lag when browsing mod slots in the weapon/armor crafting menu. The menu stops walking the whole COBJ/OMOD form arrays on every slot switch."
	};
	static constexpr SettingText lsFixesAIProcess3DUpdateFlag{
		"$Setting_FixesAIProcess3DUpdateFlag",
		"Fixes a bug where there is no check for nullptr when AI for a character is disabled."
	};
	static constexpr SettingText lsFixesNPCHealthOverflowFix{
		"$Setting_FixesNPCHealthOverflowFix",
		"Fixes auto-calculated NPC health and action points wrapping negative on high level NPCs, which could make them drop dead instantly."
	};
	static constexpr SettingText lsFixesGrimReaperAPFix{
		"$Setting_FixesGrimReaperAPFix",
		"Fixes Grim Reaper's Sprint refilling Action Points only up to the permanent cap, leaving temporary bonuses from alcohol, food and chems unfilled."
	};
	static constexpr SettingText lsFixesLeveledItemHealth{
		"$Setting_FixesLeveledItemHealth",
		"Fixes TESObjectREFR::InitLeveledItems writing leveled item health past its scrap array when a leveled list at container entry 16 or later carries a health other than 100%, which corrupts the heap."
	};
	static constexpr SettingText lsFixesArmorPenetration{
		"$Setting_FixesArmorPenetration",
		"Fixes an issue where Armor Penetration does not get reset when unequipping or changing Weapons."
	};
	static constexpr SettingText lsFixesLocalMapRotation{
		"$Setting_FixesLocalMapRotation",
		"Fixes an issue where Player Map Markers in rotated cells are not placed where you expect them to be."
	};
	static constexpr SettingText lsFixesNeverFadesSpotlight{
		"$Setting_FixesNeverFadesSpotlight",
		"Fixes shadow-casting spotlights marked Never Fades being culled instead of skipping the distance check."
	};
	static constexpr SettingText lsFixesRadioSilence{
		"$Setting_FixesRadioSilence",
		"[EXPERIMENTAL] Fixes an issue where Radio Signals can go silent after some time."
	};
	static constexpr SettingText lsFixesQuestLogBloat{
		"$Setting_FixesQuestLogBloat",
		"Prevents repeatable quest stages from appending duplicate quest log nodes and deduplicates bloated quest logs on save load."
	};
	static constexpr SettingText lsFixesCustomScale{
		"$Setting_FixesCustomScale",
		"Fixes ADS issues that occur when the player scale is changed."
	};
	static constexpr SettingText lsFixesArchiveStreamClose{
		"$Setting_FixesArchiveStreamClose",
		"Waits for in-flight BA2 streamer reads to finish before closing compressed archive streams, preventing heap corruption."
	};
	static constexpr SettingText lsFixesPapyrusLeaks{
		"$Setting_FixesPapyrusLeaks",
		"Releases Papyrus scripts the engine leaves bound to destroyed inventory items and unused plugin-form wrappers; existing saves are cleaned on load."
	};
	static constexpr SettingText lsFixesBrokenAudioDataSrc{
		"$Setting_FixesBrokenAudioDataSrc",
		"Fixes a crash when a streamed WAV or XWM sound's data chunk claims more bytes than the file holds, which made the game request about 4 GB of memory."
	};
	static constexpr SettingText lsFixesFileCacheFreeze{
		"$Setting_FixesFileCacheFreeze",
		"Fixes loading hanging forever once the game's file cache runs out of free entries."
	};
	static constexpr SettingText lsFixesTintRaceCrash{
		"$Setting_FixesTintRaceCrash",
		"Fixes a save load crash when an NPC has tint data but no race."
	};
	static constexpr SettingText lsFixesFormTypeCache{
		"$Setting_FixesFormTypeCache",
		"Fixes a rare crash where a record loaded on one thread could be given another record's type by a shared lookup cache."
	};
	static constexpr SettingText lsFixesShieldSlot{
		"$Setting_FixesShieldSlot",
		"Stops Shield Biped Slot Equipment from making the Player block on POV switch."
	};
	static constexpr SettingText lsFixesLooseStreamRecreateBuffer{
		"$Setting_FixesLooseStreamRecreateBuffer",
		"Fixes a unperfomance reading loose files."
	};

	BoolSetting bFixesGreyMovie{
		"Fixes"sv,
		"bGreyMovie"sv,
		SettingDisplayCategory::kVisuals,
		true,
		std::addressof(lsFixesGreyMovie),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesPackageAllocateLocation{
		"Fixes"sv,
		"bPackageAllocateLocation"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesPackageAllocateLocation),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesInitTints{
		"Fixes"sv,
		"bInitTints"sv,
		SettingDisplayCategory::kVisuals,
		true,
		std::addressof(lsFixesInitTints),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesLODDistance{
		"Fixes"sv,
		"bLODDistance"sv,
		SettingDisplayCategory::kPerformance,
		true,
		std::addressof(lsFixesLODDistance),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesActorIsHostileToActor{
		"Fixes"sv,
		"bActorIsHostileToActor"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesActorIsHostileToActor),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesBGSAIWorldLocationRefRadius{
		"Fixes"sv,
		"bBGSAIWorldLocationRefRadius"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesBGSAIWorldLocationRefRadius),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesSafeExit{
		"Fixes"sv,
		"bSafeExit"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesSafeExit),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesUnalignedLoad{
		"Fixes"sv,
		"bUnalignedLoad"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesUnalignedLoad),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesCellInit{
		"Fixes"sv,
		"bCellInit"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesCellInit),
		SettingApplyTiming::kNextLaunch
	};

	I32Setting nFixesMaxStdIO{
		"Fixes"sv,
		"nMaxStdIO"sv,
		SettingDisplayCategory::kPerformance,
		-1,
		std::addressof(lsFixesMaxStdIO),
		SettingApplyTiming::kNextLaunch,
		SettingNumericRange{ std::nullopt, 8192.0 }
	};

	BoolSetting bFixesMovementPlanner{
		"Fixes"sv,
		"bMovementPlanner"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesMovementPlanner),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesCompanionStrayBullet{
		"Fixes"sv,
		"bCompanionStrayBullet"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesCompanionStrayBullet),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesEscapeFreeze{
		"Fixes"sv,
		"bEscapeFreeze"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesEscapeFreeze),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesIOChacher{
		"Fixes"sv,
		"bIOCacher"sv,
		SettingDisplayCategory::kPerformance,
		true,
		std::addressof(lsFixesIOChacher),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesCosaveIO{
		"Fixes"sv,
		"bCosaveIO"sv,
		SettingDisplayCategory::kPerformance,
		true,
		std::addressof(lsFixesCosaveIO),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesTESObjectREFRGetEncounterZone{
		"Fixes"sv,
		"bTESObjectREFRGetEncounterZone"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesTESObjectREFRGetEncounterZone),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesPipBoyLightInv{
		"Fixes"sv,
		"bPipBoyLightInv"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesPipBoyLightInv),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesInteriorNavCut{
		"Fixes"sv,
		"bInteriorNavCut"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesInteriorNavCut),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesMagicEffectApplyEvent{
		"Fixes"sv,
		"bMagicEffectApplyEvent"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesMagicEffectApplyEvent),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesMagicEffectConditions{
		"Fixes"sv,
		"bMagicEffectConditions"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesMagicEffectConditions),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesEncounterZoneReset{
		"Fixes"sv,
		"bEncounterZoneReset"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesEncounterZoneReset),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesLeveledListCrash{
		"Fixes"sv,
		"bLeveledListCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesLeveledListCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesBakaMaxPapyrusOps{
		"Fixes"sv,
		"bBakaMaxPapyrusOps"sv,
		SettingDisplayCategory::kPerformance,
		true,
		std::addressof(lsFixesBakaMaxPapyrusOps),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesPapyrusGCBug{
		"Fixes"sv,
		"bPapyrusGCBug"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesPapyrusGCBug),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesCreateD3DAndSwapchain{
		"Fixes"sv,
		"bCreateD3DAndSwapchain"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesCreateD3DAndSwapchain),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesCheckInternetAccess{
		"Fixes"sv,
		"bCheckInternetAccess"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesCheckInternetAccess),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesStolenPowerArmorOwnership{
		"Fixes"sv,
		"bStolenPowerArmorOwnership"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesStolenPowerArmorOwnership),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesManyItems{
		"Fixes"sv,
		"bManyItems"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesManyItems),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesCombatMusic{
		"Fixes"sv,
		"bCombatMusic"sv,
		SettingDisplayCategory::kAudio,
		true,
		std::addressof(lsFixesCombatMusic),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesWorkbenchSound{
		"Fixes"sv,
		"bWorkbenchSound"sv,
		SettingDisplayCategory::kAudio,
		true,
		std::addressof(lsFixesWorkbenchSound),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesActorCauseSaveBloat{
		"Fixes"sv,
		"bActorCauseSaveBloat"sv,
		SettingDisplayCategory::kPerformance,
		true,
		std::addressof(lsFixesActorCauseSaveBloat),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesBethesdaNetCrash{
		"Fixes"sv,
		"bBethesdaNetCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesBethesdaNetCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesUtilityShader{
		"Fixes"sv,
		"bUtilityShader"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesUtilityShader),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesPipBoyCursorConstraints{
		"Fixes"sv,
		"bPipBoyCursorConstraints"sv,
		SettingDisplayCategory::kInterface,
		true,
		std::addressof(lsFixesPipBoyCursorConstraints),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesMuzzleFlashLight{
		"Fixes"sv,
		"bMuzzleFlashLight"sv,
		SettingDisplayCategory::kVisuals,
		true,
		std::addressof(lsFixesMuzzleFlashLight),
		SettingApplyTiming::kNextLaunch
	};

	// Keeps weapon lights such as the Laser Musket's glow attached after throwing a grenade or placing a mine.
	BoolSetting bFixesWeaponLightFix{
		"Fixes"sv,
		"bWeaponLightFix"sv,
		SettingDisplayCategory::kVisuals,
		false,
		std::addressof(lsFixesWeaponLightFix),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesPowerGridScrap{
		"Fixes"sv,
		"bPowerGridScrap"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesPowerGridScrap),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesViewmodelShading{
		"Fixes"sv,
		"bViewmodelShading"sv,
		SettingDisplayCategory::kVisuals,
		true,
		std::addressof(lsFixesViewmodelShading),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesDofFix{
		"Fixes"sv,
		"bDofFix"sv,
		SettingDisplayCategory::kVisuals,
		true,
		std::addressof(lsFixesDofFix),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesToggleGrassCommand{
		"Fixes"sv,
		"bToggleGrassCommand"sv,
		SettingDisplayCategory::kInterface,
		true,
		std::addressof(lsFixesToggleGrassCommand),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesTextureLoadCrash{
		"Fixes"sv,
		"bTextureLoadCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesTextureLoadCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesTextureCreateCrash{
		"Fixes"sv,
		"bTextureCreateCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesTextureCreateCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesSaveInitialDataCrash{
		"Fixes"sv,
		"bSaveInitialDataCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesSaveInitialDataCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesTextureArraySliceCrash{
		"Fixes"sv,
		"bTextureArraySliceCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesTextureArraySliceCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesTextureUploadWait{
		"Fixes"sv,
		"bTextureUploadWait"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesTextureUploadWait),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesFullPrecisionDecals{
		"Fixes"sv,
		"bFullPrecisionDecals"sv,
		SettingDisplayCategory::kVisuals,
		true,
		std::addressof(lsFixesFullPrecisionDecals),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesShaderReferenceEffectLifetime{
		"Fixes"sv,
		"bShaderReferenceEffectLifetime"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesShaderReferenceEffectLifetime),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesMagicKeywordCrash{
		"Fixes"sv,
		"bMagicKeywordCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesMagicKeywordCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesEffectEnvMapCrash{
		"Fixes"sv,
		"bEffectEnvMapCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesEffectEnvMapCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesNavmeshLocationCrash{
		"Fixes"sv,
		"bNavmeshLocationCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesNavmeshLocationCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesWarnToLeaveCrash{
		"Fixes"sv,
		"bWarnToLeaveCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesWarnToLeaveCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesSkinnedDecalCrash{
		"Fixes"sv,
		"bSkinnedDecalCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesSkinnedDecalCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesMissingRecordHang{
		"Fixes"sv,
		"bMissingRecordHang"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesMissingRecordHang),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesDialogueResetTimer{
		"Fixes"sv,
		"bDialogueResetTimer"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesDialogueResetTimer),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesMagicClockDrift{
		"Fixes"sv,
		"bMagicClockDrift"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesMagicClockDrift),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesLostMeleeClicks{
		"Fixes"sv,
		"bLostMeleeClicks"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesLostMeleeClicks),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesPerkRegrant{
		"Fixes"sv,
		"bPerkRegrant"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesPerkRegrant),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesUnequipAllFreeze{
		"Fixes"sv,
		"bUnequipAllFreeze"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesUnequipAllFreeze),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesDetectionListenerCrash{
		"Fixes"sv,
		"bDetectionListenerCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesDetectionListenerCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesSandboxAreaCrash{
		"Fixes"sv,
		"bSandboxAreaCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesSandboxAreaCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesPrecipitationCrash{
		"Fixes"sv,
		"bPrecipitationCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesPrecipitationCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesPathFollowerLock{
		"Fixes"sv,
		"bPathFollowerLock"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesPathFollowerLock),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesRumbleSlot{
		"Fixes"sv,
		"bRumbleSlot"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesRumbleSlot),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesResurrectInvisible{
		"Fixes"sv,
		"bResurrectInvisible"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesResurrectInvisible),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesSlowTimeOverlap{
		"Fixes"sv,
		"bSlowTimeOverlap"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesSlowTimeOverlap),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesStaleFireNode{
		"Fixes"sv,
		"bStaleFireNode"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesStaleFireNode),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesSunShadowFlicker{
		"Fixes"sv,
		"bSunShadowFlicker"sv,
		SettingDisplayCategory::kVisuals,
		true,
		std::addressof(lsFixesSunShadowFlicker),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesSunOcclusionFlush{
		"Fixes"sv,
		"bSunOcclusionFlush"sv,
		SettingDisplayCategory::kPerformance,
		true,
		std::addressof(lsFixesSunOcclusionFlush),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesCombatMusicCutoff{
		"Fixes"sv,
		"bCombatMusicCutoff"sv,
		SettingDisplayCategory::kAudio,
		true,
		std::addressof(lsFixesCombatMusicCutoff),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesThunderUptime{
		"Fixes"sv,
		"bThunderUptime"sv,
		SettingDisplayCategory::kAudio,
		true,
		std::addressof(lsFixesThunderUptime),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesPipBoyMapZoom{
		"Fixes"sv,
		"bPipBoyMapZoom"sv,
		SettingDisplayCategory::kInterface,
		true,
		std::addressof(lsFixesPipBoyMapZoom),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesFootIkRaycastCrash{
		"Fixes"sv,
		"bFootIkRaycastCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesFootIkRaycastCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesEffectItemConditions{
		"Fixes"sv,
		"bEffectItemConditions"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesEffectItemConditions),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesCreatedRefBaseCrash{
		"Fixes"sv,
		"bCreatedRefBaseCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesCreatedRefBaseCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesAttachLightCrash{
		"Fixes"sv,
		"bAttachLightCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesAttachLightCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesDownwardAiming{
		"Fixes"sv,
		"bDownwardAiming"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesDownwardAiming),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesThirdPersonSpeedMult{
		"Fixes"sv,
		"bThirdPersonSpeedMult"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesThirdPersonSpeedMult),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesSprintStutter{
		"Fixes"sv,
		"bSprintStutter"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesSprintStutter),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesMoonRotation{
		"Fixes"sv,
		"bMoonRotation"sv,
		SettingDisplayCategory::kVisuals,
		true,
		std::addressof(lsFixesMoonRotation),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesCrashRemoveRefFix{
		"Fixes"sv,
		"bCrashRemoveRefFix"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesCrashRemoveRefFix),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesClimateLoad{
		"Fixes"sv,
		"bClimateLoad"sv,
		SettingDisplayCategory::kVisuals,
		true,
		std::addressof(lsFixesClimateLoad),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesMusicOverlap{
		"Fixes"sv,
		"bMusicOverlap"sv,
		SettingDisplayCategory::kAudio,
		true,
		std::addressof(lsFixesMusicOverlap),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesPuddleCubemaps{
		"Fixes"sv,
		"bPuddleCubemaps"sv,
		SettingDisplayCategory::kVisuals,
		false,
		std::addressof(lsFixesPuddleCubemaps),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesCubemapArray{
		"Fixes"sv,
		"bCubemapArray"sv,
		SettingDisplayCategory::kVisuals,
		true,
		std::addressof(lsFixesCubemapArray),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesStringPoolRelease{
		"Fixes"sv,
		"bStringPoolRelease"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesStringPoolRelease),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesLoadOrder{
		"Fixes"sv,
		"bLoadOrder"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesLoadOrder),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesHUDMessageQueue{
		"Fixes"sv,
		"bHUDMessageQueue"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesHUDMessageQueue),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesWaterJetpackFix{
		"Fixes"sv,
		"bWaterJetpackFix"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesWaterJetpackFix),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesCraftingMenuFix{
		"Fixes"sv,
		"bCraftingMenuFix"sv,
		SettingDisplayCategory::kInterface,
		true,
		std::addressof(lsFixesCraftingMenuFix),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesAIProcess3DUpdateFlag{
		"Fixes"sv,
		"bAIProcess3DUpdateFlag"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesAIProcess3DUpdateFlag),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesNPCHealthOverflowFix{
		"Fixes"sv,
		"bNPCHealthOverflowFix"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesNPCHealthOverflowFix),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesGrimReaperAPFix{
		"Fixes"sv,
		"bGrimReaperAPFix"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesGrimReaperAPFix),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesLeveledItemHealth{
		"Fixes"sv,
		"bLeveledItemHealth"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesLeveledItemHealth),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesArmorPenetration{
		"Fixes"sv,
		"bFixesArmorPenetration"sv,
		SettingDisplayCategory::kGameplay,
		false,
		std::addressof(lsFixesArmorPenetration),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesLocalMapRotation{
		"Fixes"sv,
		"bFixesLocalMapRotation"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesLocalMapRotation),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesNeverFadesSpotlight{
		"Fixes"sv,
		"bNeverFadesSpotlight"sv,
		SettingDisplayCategory::kVisuals,
		false,
		std::addressof(lsFixesNeverFadesSpotlight),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesRadioSilence{
		"Fixes"sv,
		"bFixesRadioSilence"sv,
		SettingDisplayCategory::kGameplay,
		false,
		std::addressof(lsFixesRadioSilence),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesQuestLogBloat{
		"Fixes"sv,
		"bQuestLogBloat"sv,
		SettingDisplayCategory::kPerformance,
		true,
		std::addressof(lsFixesQuestLogBloat),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesCustomScale{
		"Fixes"sv,
		"bCustomScale"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesCustomScale),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesArchiveStreamClose{
		"Fixes"sv,
		"bArchiveStreamClose"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesArchiveStreamClose),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesPapyrusLeaks{
		"Fixes"sv,
		"bPapyrusLeaks"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesPapyrusLeaks),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesBrokenAudioDataSrc{
		"Fixes"sv,
		"bBrokenAudioDataSrc"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesBrokenAudioDataSrc),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesFileCacheFreeze{
		"Fixes"sv,
		"bFileCacheFreeze"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesFileCacheFreeze),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesTintRaceCrash{
		"Fixes"sv,
		"bTintRaceCrash"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesTintRaceCrash),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesFormTypeCache{
		"Fixes"sv,
		"bFormTypeCache"sv,
		SettingDisplayCategory::kStability,
		true,
		std::addressof(lsFixesFormTypeCache),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesShieldSlot{
		"Fixes"sv,
		"bShieldSlot"sv,
		SettingDisplayCategory::kGameplay,
		true,
		std::addressof(lsFixesShieldSlot),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bFixesLooseStreamRecreateBuffer{
		"Fixes"sv,
		"bLooseStreamRecreateBuffer"sv,
		SettingDisplayCategory::kPerformance,
		true,
		std::addressof(lsFixesLooseStreamRecreateBuffer),
		SettingApplyTiming::kNextLaunch
	};
}
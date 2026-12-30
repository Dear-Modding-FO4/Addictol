#include <Core/AdPlugin.h>
#include <Core/Settings/AdSettings.h>
#include <Core/AdUtils.h>
#include <Modules/AdModuleThreads.h>
#include <Modules/AdModuleGreyMovie.h>
#include <Modules/AdModulePackageAllocateLocation.h>
#include <Modules/AdModuleLibDeflate.h>
#include <Modules/AdModuleSaveCompression.h>
#include <Modules/AdModuleProfile.h>
#include <Modules/AdModuleLoadScreen.h>
#include <Modules/AdModuleAchievements.h>
#include <Modules/AdModuleLODDistance.h>
#include <Modules/AdModuleInitTints.h>
#include <Modules/AdModuleActorIsHostileToActor.h>
#include <Modules/AdModuleFacegen.h>
#include <Modules/AdModuleFormLoadTiming.h>
#include <Modules/AdModuleSaveLoadTiming.h>
#include <Modules/AdModuleBGSAIWorldLocationRefRadius.h>
#include <Modules/AdModuleSafeExit.h>
#include <Modules/AdModuleUnalignedLoad.h>
#include <Modules/AdModuleCellInit.h>
#include <Modules/AdModuleMemoryManager.h>
#include <Modules/AdModuleSmallblockAllocator.h>
#include <Modules/AdModuleScaleformAllocator.h>
#include <Modules/AdModuleWorkbenchSwap.h>
#include <Modules/AdModuleManyItemsFix.h>
#include <Modules/AdModuleMaxStdIO.h>
#include <Modules/AdModuleMovementPlanner.h>
#include <Modules/AdModuleEscapeFreeze.h>
#include <Modules/AdModuleIOCacher.h>
#include <Modules/AdModuleCosaveIO.h>
#include <Modules/AdModuleBSMTAManager.h>
#include <Modules/AdModuleBSPreCulledObjects.h>
#include <Modules/AdModuleTESObjectREFRGetEncounterZone.h>
#include <Modules/AdModuleINISettingCollection.h>
#include <Modules/AdModulePipBoyLightInv.h>
#include <Modules/AdModulePluginTiming.h>
#include <Modules/AdModuleSlowPluginWarning.h>
#include <Modules/AdModuleImageMemory.h>
#include <Modules/AdModuleImageSampling.h>
#include <Modules/AdModuleInteriorNavCut.h>
#include <Modules/AdModuleControlSamplers.h>
#include <Modules/AdModuleMagicEffectApplyEvent.h>
#include <Modules/AdModuleMagicEffectConditions.h>
#include <Modules/AdModuleEncounterZoneReset.h>
#include <Modules/AdModuleArchiveLimits.h>
#include <Modules/AdModuleImageSpaceAdapterWarning.h>
#include <Modules/AdModuleDuplicateAddonNodeIndex.h>
#include <Modules/AdModuleInputSwitch.h>
#include <Modules/AdModuleLeveledListCrash.h>
#include <Modules/AdModuleMaxPapyrusOps.h>
#include <Modules/AdModuleCreateD3DAndSwapchain.h>
#include <Modules/AdModuleCheckInternetAccess.h>
#include <Modules/AdModuleFasterWorkshop.h>
#include <Modules/AdModuleStolenPowerArmorOwnership.h>
#include <Modules/AdModuleSaveAddedSoundCategories.h>
#include <Modules/AdModuleCOMInit.h>
#include <Modules/AdModulePapyrusGC.h>
#include <Modules/AdModuleCombatMusic.h>
#include <Modules/AdModuleWorkbenchSound.h>
#include <Modules/AdModuleActorCauseSaveBloat.h>
#include <Modules/AdModuleBethesdaNetCrash.h>
#include <Modules/AdModuleMuzzleFlashLight.h>
#include <Modules/AdModuleWeaponLightFix.h>
#include <Modules/AdModuleHighResBloom.h>
#include <Modules/AdModulePowerGridScrap.h>
#include <Modules/AdModuleDpiScaling.h>
#include <Modules/AdModuleViewmodelShading.h>
#include <Modules/AdModuleDofFix.h>
#include <Modules/AdModuleUtilityShader.h>
#include <Modules/AdModulePipBoyCursorConstraints.h>
#include <Modules/AdModuleReferenceHandleLimitWarning.h>
#include <Modules/AdModuleToggleGrassCommand.h>
#include <Modules/AdModuleTextureLoadCrash.h>
#include <Modules/AdModuleTextureCreateCrash.h>
#include <Modules/AdModuleTextureArraySliceCrash.h>
#include <Modules/AdModuleTextureUploadWait.h>
#include <Modules/AdModuleSaveInitialDataCrash.h>
#include <Modules/AdModuleFullPrecisionDecals.h>
#include <Modules/AdModuleShaderReferenceEffectLifetime.h>
#include <Modules/AdModuleMagicKeywordCrash.h>
#include <Modules/AdModuleEffectEnvMapCrash.h>
#include <Modules/AdModuleNavmeshLocationCrash.h>
#include <Modules/AdModuleWarnToLeaveCrash.h>
#include <Modules/AdModuleSkinnedDecalCrash.h>
#include <Modules/AdModuleMissingRecordHang.h>
#include <Modules/AdModuleDialogueResetTimer.h>
#include <Modules/AdModuleMagicClockDrift.h>
#include <Modules/AdModuleLostMeleeClicks.h>
#include <Modules/AdModulePerkRegrant.h>
#include <Modules/AdModuleUnequipAllFreeze.h>
#include <Modules/AdModuleDetectionListenerCrash.h>
#include <Modules/AdModuleSandboxAreaCrash.h>
#include <Modules/AdModulePrecipitationCrash.h>
#include <Modules/AdModulePathFollowerLock.h>
#include <Modules/AdModuleRumbleSlot.h>
#include <Modules/AdModuleResurrectInvisible.h>
#include <Modules/AdModuleSlowTimeOverlap.h>
#include <Modules/AdModuleStaleFireNode.h>
#include <Modules/AdModuleSunShadowFlicker.h>
#include <Modules/AdModuleSunOcclusionFlush.h>
#include <Modules/AdModuleCombatMusicCutoff.h>
#include <Modules/AdModuleThunderUptime.h>
#include <Modules/AdModulePipBoyMapZoom.h>
#include <Modules/AdModuleFootIkRaycastCrash.h>
#include <Modules/AdModuleCreatedRefBaseCrash.h>
#include <Modules/AdModuleEffectItemConditions.h>
#include <Modules/AdModuleAttachLightCrash.h>
#include <Modules/AdModuleDownwardAiming.h>
#include <Modules/AdModuleSprintStutter.h>
#include <Modules/AdModuleThirdPersonSpeedMult.h>
#include <Modules/AdModuleMoonRotation.h>
#include <Modules/AdModuleNeverFadesSpotlight.h>
#include <Modules/AdModuleCrashRemoveRef.h>
#include <Modules/AdModuleClimateLoad.h>
#include <Modules/AdModuleMusicOverlap.h>
#include <Modules/AdModulePuddleCubemaps.h>
#include <Modules/AdModuleCubemapArray.h>
#include <Modules/AdModuleCompanionStrayBullet.h>
#include <Modules/AdModuleAudioSwitch.h>
#include <Modules/AdModuleStringPoolRelease.h>
#include <Modules/AdModuleLoadOrder.h>
#include <Modules/AdModuleHUDMessageQueue.h>
#include <Modules/AdModuleProcessIcon.h>
#include <Modules/AdModuleWaterJetpackFix.h>
#include <Modules/AdModuleCraftingMenuFix.h>
#include <Modules/AdModuleAIProcess3DUpdateFlag.h>
#include <Modules/AdModuleHighResLocalMaps.h>
#include <Modules/AdModuleMenu.h>
#include <Modules/AdModuleLeveledItemHealth.h>
#include <Modules/AdModuleNPCHealthOverflowFix.h>
#include <Modules/AdModuleGrimReaperAPFix.h>
#include <Modules/AdModuleArmorPenetration.h>
#include <Modules/AdModuleLocalMapRotation.h>
#include <Modules/AdModuleRadioSilence.h>
#include <Modules/AdModuleQuestLogBloat.h>
#include <Modules/AdModuleRefExtended.h>
#include <Modules/AdModuleCustomScale.h>
#include <Modules/AdModuleArchiveStreamClose.h>
#include <Modules/AdModuleFixBrokenAudioDataSrc.h>
#include <Modules/PapyrusLeaks/AdModulePapyrusLeaks.h>
#include <Modules/AdModuleFileCacheFreeze.h>
#include <Modules/AdModuleTintRaceCrash.h>
#include <Modules/AdModuleLoadFadeHold.h>
#include <Modules/AdModuleLoadQueueWait.h>
#include <Modules/AdModulePostLoadUpdate.h>
#include <Modules/AdModulePipBoyInventory.h>
#include <Modules/AdModuleHBAOSkipSAO.h>
#include <Modules/AdModuleFormTypeCache.h>
#include <Modules/AdModuleShieldSlot.h>
#include <Modules/AdModuleFixedLooseStreamRecreateBuffer.h>

namespace
{
	template<class T>
	std::shared_ptr<T> MakeProcessLifetimeModule()
	{
		// Foreign IATs and callbacks remain callable during other DLLs' static teardown.
		return std::shared_ptr<T>{ new T, [](T*) {} };
	}
}

// Create patches
static auto sModuleThreads							= std::make_shared<Addictol::ModuleThreads>();
static auto sModuleGreyMovie						= std::make_shared<Addictol::ModuleGreyMovie>();
static auto sModulePackageAllocateLocation			= std::make_shared<Addictol::ModulePackageAllocateLocation>();
static auto sModuleLibDeflate						= std::make_shared<Addictol::ModuleLibDeflate>();
static auto sModuleSaveCompression					= std::make_shared<Addictol::ModuleSaveCompression>();
static auto sModuleProfile							= std::make_shared<Addictol::ModuleProfile>();
static auto sModuleLoadScreen						= std::make_shared<Addictol::ModuleLoadScreen>();
static auto sModuleAchievements						= std::make_shared<Addictol::ModuleAchievements>();
static auto sModuleLODDistance						= std::make_shared<Addictol::ModuleLODDistance>();
static auto sModuleInitTints						= std::make_shared<Addictol::ModuleInitTints>();
static auto sModuleActorIsHostileToActor			= std::make_shared<Addictol::ModuleActorIsHostileToActor>();
static auto sModuleFacegen							= std::make_shared<Addictol::ModuleFacegen>();
static auto sModulePostLoadUpdate					= std::make_shared<Addictol::ModulePostLoadUpdate>();
static auto sModulePipBoyInventory					= std::make_shared<Addictol::ModulePipBoyInventory>();
static auto sModuleHBAOSkipSAO						= std::make_shared<Addictol::ModuleHBAOSkipSAO>();
static auto sModuleBGSAIWorldLocationRefRadius		= std::make_shared<Addictol::ModuleBGSAIWorldLocationRefRadius>();
static auto sModuleSafeExit							= std::make_shared<Addictol::ModuleSafeExit>();
static auto sModuleUnalignedLoad					= std::make_shared<Addictol::ModuleUnalignedLoad>();
static auto sModuleCellInit							= std::make_shared<Addictol::ModuleCellInit>();
static auto sModuleMemoryManager					= std::make_shared<Addictol::ModuleMemoryManager>();
static auto sModuleSmallblockAllocator				= std::make_shared<Addictol::ModuleSmallblockAllocator>();
static auto sModuleScaleformAllocator				= std::make_shared<Addictol::ModuleScaleformAllocator>();
static auto sModuleWorkbenchSwap					= std::make_shared<Addictol::ModuleWorkbenchSwap>();
static auto sModuleManyItemsFix						= std::make_shared<Addictol::ModuleManyItemsFix>();
static auto sModuleMaxStdIO							= std::make_shared<Addictol::ModuleMaxStdIO>();
static auto sModuleMovementPlanner					= std::make_shared<Addictol::ModuleMovementPlanner>();
static auto sModuleEscapeFreeze						= std::make_shared<Addictol::ModuleEscapeFreeze>();
static auto sModuleIOCacher							= std::make_shared<Addictol::ModuleIOCacher>();
static auto sModuleCosaveIO							= std::make_shared<Addictol::ModuleCosaveIO>();
static auto sModuleBSMTAManager						= std::make_shared<Addictol::ModuleBSMTAManager>();
static auto sModuleBSPreCulledObjects				= std::make_shared<Addictol::ModuleBSPreCulledObjects>();
static auto sModuleTESObjectREFRGetEncounterZone	= std::make_shared<Addictol::ModuleTESObjectREFRGetEncounterZone>();
static auto sModuleINISettingCollection				= std::make_shared<Addictol::ModuleINISettingCollection>();
static auto sModulePipBoyLightInv					= std::make_shared<Addictol::ModulePipBoyLightInv>();
static auto sModuleInteriorNavCut					= std::make_shared<Addictol::ModuleInteriorNavCut>();
static auto sModuleControlSamplers					= std::make_shared<Addictol::ModuleControlSamplers>();
static auto sModuleMagicEffectApplyEvent			= std::make_shared<Addictol::ModuleMagicEffectApplyEvent>();
static auto sModuleMagicEffectConditions			= std::make_shared<Addictol::ModuleMagicEffectConditions>();
static auto sModuleEncounterZoneReset				= std::make_shared<Addictol::ModuleEncounterZoneReset>();
static auto sModuleArchiveLimits					= std::make_shared<Addictol::ModuleArchiveLimits>();
static auto sModuleImageSpaceAdapterWarning			= std::make_shared<Addictol::ModuleImageSpaceAdapterWarning>();
static auto sModuleDuplicateAddonNodeIndex			= std::make_shared<Addictol::ModuleDuplicateAddonNodeIndex>();
static auto sModuleInputSwitch						= std::make_shared<Addictol::ModuleInputSwitch>();
static auto sModuleLeveledListCrash					= std::make_shared<Addictol::ModuleLeveledListCrash>();
static auto sModuleMaxPapyrusOps					= std::make_shared<Addictol::ModuleMaxPapyrusOps>();
static auto sModuleCreateD3DAndSwapchain			= std::make_shared<Addictol::ModuleCreateD3DAndSwapchain>();
static auto sModuleCheckInternetAccess				= std::make_shared<Addictol::ModuleCheckInternetAccess>();
static auto sModuleFasterWorkshop					= std::make_shared<Addictol::ModuleFasterWorkshop>();
static auto sModuleStolenPowerArmorOwnership		= std::make_shared<Addictol::ModuleStolenPowerArmorOwnership>();
static auto sModuleSaveAddedSoundCategories			= std::make_shared<Addictol::ModuleSaveAddedSoundCategories>();
static auto sModuleCOMInit							= std::make_shared<Addictol::ModuleCOMInit>();
static auto sModulePapyrusGC						= std::make_shared<Addictol::ModulePapyrusGC>();
static auto sModuleCombatMusic						= std::make_shared<Addictol::ModuleCombatMusic>();
static auto sModuleWorkbenchSound					= std::make_shared<Addictol::ModuleWorkbenchSound>();
static auto sModuleActorCauseSaveBloat				= std::make_shared<Addictol::ModuleActorCauseSaveBloat>();
static auto sModuleBethesdaNetCrash					= std::make_shared<Addictol::ModuleBethesdaNetCrash>();
static auto sModuleMuzzleFlashLight					= std::make_shared<Addictol::ModuleMuzzleFlashLight>();
static auto sModuleWeaponLightFix					= std::make_shared<Addictol::ModuleWeaponLightFix>();
static auto sModuleHighResBloom						= std::make_shared<Addictol::ModuleHighResBloom>();
static auto sModulePowerGridScrap					= std::make_shared<Addictol::ModulePowerGridScrap>();
static auto sModuleDpiScaling						= std::make_shared<Addictol::ModuleDpiScaling>();
static auto sModuleViewmodelShading					= std::make_shared<Addictol::ModuleViewmodelShading>();
static auto sModuleDofFix							= std::make_shared<Addictol::ModuleDofFix>();
static auto sModuleUtilityShader					= std::make_shared<Addictol::ModuleUtilityShader>();
static auto sModulePipBoyCursorConstraints			= std::make_shared<Addictol::ModulePipBoyCursorConstraints>();
static auto sModuleReferenceHandleLimitWarning		= std::make_shared<Addictol::ModuleReferenceHandleLimitWarning>();
static auto sModuleToggleGrassCommand				= std::make_shared<Addictol::ModuleToggleGrassCommand>();
static auto sModuleTextureLoadCrash					= std::make_shared<Addictol::ModuleTextureLoadCrash>();
static auto sModuleTextureCreateCrash				= std::make_shared<Addictol::ModuleTextureCreateCrash>();
static auto sModuleTextureArraySliceCrash			= std::make_shared<Addictol::ModuleTextureArraySliceCrash>();
static auto sModuleTextureUploadWait				= std::make_shared<Addictol::ModuleTextureUploadWait>();
static auto sModuleSaveInitialDataCrash				= std::make_shared<Addictol::ModuleSaveInitialDataCrash>();
static auto sModuleFullPrecisionDecals				= std::make_shared<Addictol::ModuleFullPrecisionDecals>();
static auto sModuleShaderReferenceEffectLifetime	= std::make_shared<Addictol::ModuleShaderReferenceEffectLifetime>();
static auto sModuleMagicKeywordCrash				= std::make_shared<Addictol::ModuleMagicKeywordCrash>();
static auto sModuleEffectEnvMapCrash				= std::make_shared<Addictol::ModuleEffectEnvMapCrash>();
static auto sModuleNavmeshLocationCrash				= std::make_shared<Addictol::ModuleNavmeshLocationCrash>();
static auto sModuleWarnToLeaveCrash					= std::make_shared<Addictol::ModuleWarnToLeaveCrash>();
static auto sModuleSkinnedDecalCrash				= std::make_shared<Addictol::ModuleSkinnedDecalCrash>();
static auto sModuleMissingRecordHang				= std::make_shared<Addictol::ModuleMissingRecordHang>();
static auto sModuleDialogueResetTimer				= std::make_shared<Addictol::ModuleDialogueResetTimer>();
static auto sModuleMagicClockDrift					= std::make_shared<Addictol::ModuleMagicClockDrift>();
static auto sModuleLostMeleeClicks					= std::make_shared<Addictol::ModuleLostMeleeClicks>();
static auto sModulePerkRegrant						= std::make_shared<Addictol::ModulePerkRegrant>();
static auto sModuleUnequipAllFreeze					= std::make_shared<Addictol::ModuleUnequipAllFreeze>();
static auto sModuleDetectionListenerCrash			= std::make_shared<Addictol::ModuleDetectionListenerCrash>();
static auto sModuleSandboxAreaCrash					= std::make_shared<Addictol::ModuleSandboxAreaCrash>();
static auto sModulePrecipitationCrash				= std::make_shared<Addictol::ModulePrecipitationCrash>();
static auto sModulePathFollowerLock					= std::make_shared<Addictol::ModulePathFollowerLock>();
static auto sModuleRumbleSlot						= std::make_shared<Addictol::ModuleRumbleSlot>();
static auto sModuleResurrectInvisible				= std::make_shared<Addictol::ModuleResurrectInvisible>();
static auto sModuleSlowTimeOverlap					= std::make_shared<Addictol::ModuleSlowTimeOverlap>();
static auto sModuleStaleFireNode					= std::make_shared<Addictol::ModuleStaleFireNode>();
static auto sModuleSunShadowFlicker					= std::make_shared<Addictol::ModuleSunShadowFlicker>();
static auto sModuleSunOcclusionFlush				= std::make_shared<Addictol::ModuleSunOcclusionFlush>();
static auto sModuleCombatMusicCutoff				= std::make_shared<Addictol::ModuleCombatMusicCutoff>();
static auto sModuleThunderUptime					= std::make_shared<Addictol::ModuleThunderUptime>();
static auto sModulePipBoyMapZoom					= std::make_shared<Addictol::ModulePipBoyMapZoom>();
static auto sModuleFootIkRaycastCrash				= std::make_shared<Addictol::ModuleFootIkRaycastCrash>();
static auto sModuleCreatedRefBaseCrash				= std::make_shared<Addictol::ModuleCreatedRefBaseCrash>();
static auto sModuleEffectItemConditions				= std::make_shared<Addictol::ModuleEffectItemConditions>();
static auto sModuleAttachLightCrash					= std::make_shared<Addictol::ModuleAttachLightCrash>();
static auto sModuleDownwardAiming					= std::make_shared<Addictol::ModuleDownwardAiming>();
static auto sModuleSprintStutter					= std::make_shared<Addictol::ModuleSprintStutter>();
static auto sModuleThirdPersonSpeedMult				= std::make_shared<Addictol::ModuleThirdPersonSpeedMult>();
static auto sModuleMoonRotation						= std::make_shared<Addictol::ModuleMoonRotation>();
static auto sModuleNeverFadesSpotlight				= std::make_shared<Addictol::ModuleNeverFadesSpotlight>();
static auto sModuleCrashRemoveRef					= std::make_shared<Addictol::ModuleCrashRemoveRef>();
static auto sModuleClimateLoadFix					= std::make_shared<Addictol::ModuleClimateLoadFix>();
static auto sModuleMusicOverlap						= std::make_shared<Addictol::ModuleMusicOverlap>();
static auto sModulePuddleCubemaps					= std::make_shared<Addictol::ModulePuddleCubemaps>();
static auto sModuleCubemapArray						= std::make_shared<Addictol::ModuleCubemapArray>();
static auto sModuleCompanionStrayBullet				= std::make_shared<Addictol::ModuleCompanionStrayBullet>();
static auto sModuleAudioSwitch						= std::make_shared<Addictol::ModuleAudioSwitch>();
static auto sModuleStringPoolRelease				= std::make_shared<Addictol::ModuleStringPoolRelease>();
static auto sModuleLoadOrder						= std::make_shared<Addictol::ModuleLoadOrder>();
static auto sModuleHUDMessageQueue					= std::make_shared<Addictol::ModuleHUDMessageQueue>();
static auto sModuleProcessIcon						= std::make_shared<Addictol::ModuleProcessIcon>();
static auto sModuleWaterJetpackFix					= std::make_shared<Addictol::ModuleWaterJetpackFix>();
static auto sModuleCraftingMenuFix					= std::make_shared<Addictol::ModuleCraftingMenuFix>();
static auto sModuleAIProcess3DUpdateFlag			= std::make_shared<Addictol::ModuleAIProcess3DUpdateFlag>();
static auto sModuleHighResLocalMaps					= std::make_shared<Addictol::ModuleHighResLocalMaps>();
static auto sModuleMenu								= std::make_shared<Addictol::ModuleMenu>();
static auto sModuleLeveledItemHealth				= std::make_shared<Addictol::ModuleLeveledItemHealth>();
static auto sModuleNPCHealthOverflowFix				= std::make_shared<Addictol::ModuleNPCHealthOverflowFix>();
static auto sModuleGrimReaperAPFix					= std::make_shared<Addictol::ModuleGrimReaperAPFix>();
static auto sModuleArmorPenetration					= std::make_shared<Addictol::ModuleArmorPenetration>();
static auto sModuleLocalMapRotation					= std::make_shared<Addictol::ModuleLocalMapRotation>();
static auto sModuleRadioSilence						= std::make_shared<Addictol::ModuleRadioSilence>();
static auto sModuleQuestLogBloat					= std::make_shared<Addictol::ModuleQuestLogBloat>();
static auto sModuleRefExtended						= std::make_shared<Addictol::ModuleRefExtended>();
static auto sModuleCustomScale						= std::make_shared<Addictol::ModuleCustomScale>();
static auto sModuleArchiveStreamClose				= std::make_shared<Addictol::ModuleArchiveStreamClose>();
static auto sModuleFixBrokenAudioDataSrc			= std::make_shared<Addictol::ModuleFixBrokenAudioDataSrc>();
static auto sModulePapyrusLeaks						= std::make_shared<Addictol::ModulePapyrusLeaks>();
static auto sModuleFileCacheFreeze					= std::make_shared<Addictol::ModuleFileCacheFreeze>();
static auto sModuleTintRaceCrash					= std::make_shared<Addictol::ModuleTintRaceCrash>();
static auto sModuleFormTypeCache					= std::make_shared<Addictol::ModuleFormTypeCache>();
static auto sModuleLoadFadeHold						= std::make_shared<Addictol::ModuleLoadFadeHold>();
static auto sModuleLoadQueueWait					= std::make_shared<Addictol::ModuleLoadQueueWait>();
static auto sModuleShieldSlot						= std::make_shared<Addictol::ModuleShieldSlot>();
static auto sModuleFixedLooseStreamRecreateBuffer	= std::make_shared<Addictol::ModuleFixedLooseStreamRecreateBuffer>();



void AdRegisterPreloadModules()
{
	auto plugin = Addictol::Plugin::GetSingleton();
	if (!plugin) return;

	auto& modules = plugin->GetModules();

	// Registers preload stage patches
	modules.Register(sModuleMaxStdIO);
	modules.Register(sModuleCheckInternetAccess);
	modules.Register(sModuleCOMInit);
	modules.Register(sModuleDpiScaling);
	modules.Register(sModuleProcessIcon);
	if (Addictol::bTelemetryEnabled.GetValue())
	{
		modules.Register(MakeProcessLifetimeModule<Addictol::ModulePluginTiming>());
		modules.Register(MakeProcessLifetimeModule<Addictol::ModuleImageMemory>());
	}
}

void AdRegisterModules()
{
	using enum Addictol::ModuleManager::Type;

	// for OG preload stage not implemented
	if (RELEX::IsRuntimeOG())
		AdRegisterPreloadModules();

	auto plugin = Addictol::Plugin::GetSingleton();
	if (!plugin) return;

	auto& modules = plugin->GetModules();

	// Registers load stage patches
	const bool telemetry = Addictol::bTelemetryEnabled.GetValue();
	if (telemetry)
		modules.Register(MakeProcessLifetimeModule<Addictol::ModuleImageSampling>());
	modules.Register(sModuleGreyMovie);
	modules.Register(sModulePackageAllocateLocation);
	modules.Register(sModuleLibDeflate);
	modules.Register(sModuleSaveCompression);
	modules.Register(sModuleProfile);
	modules.Register(sModuleAchievements);
	modules.Register(sModuleLODDistance);
	modules.Register(sModuleInitTints);
	modules.Register(sModuleActorIsHostileToActor);
	modules.Register(sModuleFacegen);
	if (telemetry)
	{
		modules.Register(std::make_shared<Addictol::ModuleFormLoadTiming>());
		modules.Register(std::make_shared<Addictol::ModuleSaveLoadTiming>());
	}
	modules.Register(sModulePostLoadUpdate);
	modules.Register(sModulePipBoyInventory);
	modules.Register(sModuleBGSAIWorldLocationRefRadius);
	modules.Register(sModuleSafeExit);
	modules.Register(sModuleThreads);
	modules.Register(sModuleLoadQueueWait);
	modules.Register(sModuleLeveledListCrash);
	modules.Register(sModuleUnalignedLoad);
	modules.Register(sModuleCellInit);
	modules.Register(sModuleMemoryManager);
	modules.Register(sModuleSmallblockAllocator);
	modules.Register(sModuleScaleformAllocator);
	modules.Register(sModuleWorkbenchSwap);
	modules.Register(sModuleManyItemsFix);
	modules.Register(sModuleMovementPlanner);
	modules.Register(sModuleCompanionStrayBullet);
	modules.Register(sModuleEscapeFreeze);
	modules.Register(sModuleIOCacher);
	modules.Register(sModuleCosaveIO);
	modules.Register(sModuleBSMTAManager);
	modules.Register(sModuleBSPreCulledObjects);
	modules.Register(sModuleTESObjectREFRGetEncounterZone);
	modules.Register(sModuleINISettingCollection);
	modules.Register(sModulePipBoyLightInv);
	modules.Register(sModuleInteriorNavCut);
	modules.Register(sModuleMagicEffectApplyEvent);
	modules.Register(sModuleMagicEffectConditions);
	modules.Register(sModuleArchiveLimits);
	modules.Register(sModuleImageSpaceAdapterWarning);
	modules.Register(sModuleInputSwitch);
	modules.Register(sModuleCreateD3DAndSwapchain);
	modules.Register(sModuleControlSamplers);
	modules.Register(sModuleFasterWorkshop);
	modules.Register(sModuleStolenPowerArmorOwnership);
	modules.Register(sModuleCombatMusic);
	modules.Register(sModuleWorkbenchSound);
	modules.Register(sModuleActorCauseSaveBloat);
	modules.Register(sModuleBethesdaNetCrash);
	modules.Register(sModuleMuzzleFlashLight);
	modules.Register(sModuleWeaponLightFix);
	modules.Register(sModuleHighResBloom);
	modules.Register(sModulePowerGridScrap);
	modules.Register(sModuleViewmodelShading);
	modules.Register(sModuleDofFix);
	modules.Register(sModuleReferenceHandleLimitWarning);
	modules.Register(sModuleToggleGrassCommand);
	modules.Register(sModuleTextureLoadCrash);
	modules.Register(sModuleTextureCreateCrash);
	modules.Register(sModuleTextureArraySliceCrash);
	modules.Register(sModuleTextureUploadWait);
	modules.Register(sModuleSaveInitialDataCrash);
	modules.Register(sModuleFullPrecisionDecals);
	modules.Register(sModuleShaderReferenceEffectLifetime);
	modules.Register(sModuleMagicKeywordCrash);
	modules.Register(sModuleEffectEnvMapCrash);
	modules.Register(sModuleNavmeshLocationCrash);
	modules.Register(sModuleWarnToLeaveCrash);
	modules.Register(sModuleSkinnedDecalCrash);
	modules.Register(sModuleMissingRecordHang);
	modules.Register(sModuleDialogueResetTimer);
	modules.Register(sModuleMagicClockDrift);
	modules.Register(sModuleLostMeleeClicks);
	modules.Register(sModuleSunOcclusionFlush);
	modules.Register(sModuleCombatMusicCutoff);
	modules.Register(sModuleThunderUptime);
	modules.Register(sModulePipBoyMapZoom);
	modules.Register(sModulePerkRegrant);
	modules.Register(sModuleUnequipAllFreeze);
	modules.Register(sModuleDetectionListenerCrash);
	modules.Register(sModuleSandboxAreaCrash);
	modules.Register(sModulePrecipitationCrash);
	modules.Register(sModulePathFollowerLock);
	modules.Register(sModuleRumbleSlot);
	modules.Register(sModuleResurrectInvisible);
	modules.Register(sModuleSlowTimeOverlap);
	modules.Register(sModuleStaleFireNode);
	modules.Register(sModuleFootIkRaycastCrash);
	modules.Register(sModuleCreatedRefBaseCrash);
	modules.Register(sModuleEffectItemConditions);
	modules.Register(sModuleAttachLightCrash);
	modules.Register(sModuleDownwardAiming);
	modules.Register(sModuleSprintStutter);
	modules.Register(sModuleMoonRotation);
	modules.Register(sModuleNeverFadesSpotlight);
	modules.Register(sModuleCrashRemoveRef);
	modules.Register(sModuleClimateLoadFix);
	modules.Register(sModuleMusicOverlap);
	modules.Register(sModuleAudioSwitch);
	modules.Register(sModuleStringPoolRelease);
	modules.Register(sModuleLoadOrder);
	modules.Register(sModuleHUDMessageQueue);
	modules.Register(sModuleWaterJetpackFix);
	modules.Register(sModuleAIProcess3DUpdateFlag);
	modules.Register(sModuleHighResLocalMaps);
	modules.Register(sModuleLocalMapRotation);
	modules.Register(sModuleRadioSilence);
	modules.Register(sModuleQuestLogBloat);
	modules.Register(sModuleRefExtended);
	modules.Register(sModuleCustomScale);
	modules.Register(sModuleArchiveStreamClose);
	modules.Register(sModuleFixBrokenAudioDataSrc);
	modules.Register(sModulePapyrusLeaks);
	modules.Register(sModuleFileCacheFreeze);
	modules.Register(sModuleTintRaceCrash);
	modules.Register(sModuleFormTypeCache);
	modules.Register(sModuleShieldSlot);
	modules.Register(sModuleFixedLooseStreamRecreateBuffer);
	
	// Registers other patches
	modules.Register(sModuleFacegen,						kGameDataReady);
	modules.Register(sModuleSafeExit,						kGameDataReady);
	modules.Register(sModuleInteriorNavCut,					kGameDataReady);
	modules.Register(sModulePuddleCubemaps,					kGameDataReady);
	modules.Register(sModuleCubemapArray,					kGameDataReady);
	modules.Register(sModuleControlSamplers,				kGameDataReady);
	modules.Register(sModuleDuplicateAddonNodeIndex,		kGameDataReady);
	modules.Register(sModuleFasterWorkshop,					kGameDataReady);
	modules.Register(sModuleCombatMusic,					kGameDataReady);
	modules.Register(sModulePapyrusLeaks,					kGameDataReady);
	modules.Register(sModulePipBoyCursorConstraints,		kGameDataReady);
	modules.Register(sModuleCompanionStrayBullet,			kGameDataReady);
	modules.Register(sModuleCraftingMenuFix,				kGameDataReady);
	modules.Register(sModuleLeveledItemHealth,				kGameDataReady);
	modules.Register(sModuleNPCHealthOverflowFix,			kGameDataReady);
	modules.Register(sModuleGrimReaperAPFix,				kGameDataReady);
	modules.Register(sModuleArmorPenetration,				kGameDataReady);
	modules.Register(sModuleSunShadowFlicker,				kGameDataReady);
	modules.Register(sModuleThirdPersonSpeedMult,			kGameDataReady);
	modules.Register(sModuleLoadFadeHold,					kGameDataReady);
	modules.Register(sModuleHBAOSkipSAO,					kGameDataReady);
	modules.Register(sModuleEncounterZoneReset,				kGameLoaded);
	modules.Register(sModuleInputSwitch,					kGameLoaded);
	modules.Register(sModuleLoadScreen,						kGameLoaded);
	if (telemetry)
		modules.Register(std::make_shared<Addictol::ModuleSlowPluginWarning>(), kGameLoaded);
	modules.Register(sModuleSaveAddedSoundCategories,		kGameLoaded);
	modules.Register(sModuleUtilityShader,					kGameLoaded);
	modules.Register(sModuleReferenceHandleLimitWarning,	kGameLoaded);
	modules.Register(sModuleMoonRotation,					kGameLoaded);
	modules.Register(sModuleMaxPapyrusOps,					kPostLoad);
	modules.Register(sModulePapyrusGC,						kPostLoad);
	modules.Register(sModuleMenu,							kPostPostLoad);
}

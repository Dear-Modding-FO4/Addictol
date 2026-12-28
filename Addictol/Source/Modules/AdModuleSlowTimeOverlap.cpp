// Thanks to uniwars for finding this bug in Skyrim: Crash and Bug Fix Bundle (Nexus Mods)
#include <Modules/AdModuleSlowTimeOverlap.h>
#include <Core/AdUtils.h>

#include <RE/A/ActiveEffect.h>
#include <RE/A/ActiveEffectList.h>
#include <RE/B/BGSEntryPoint.h>
#include <RE/B/BGSObjectInstance.h>
#include <RE/B/BSTimer.h>
#include <RE/E/EffectArchetypes.h>
#include <RE/E/EffectItem.h>
#include <RE/E/EffectSetting.h>
#include <RE/M/MagicItem.h>
#include <RE/P/PlayerCharacter.h>
#include <RE/V/VATS.h>

namespace Addictol
{
	namespace slowTimeOverlapDetail
	{
		using Flags = RE::ActiveEffect::Flags;

		// The list is sorted by name, so the elapsed time tells the newest.
		[[nodiscard]] static RE::ActiveEffect* FindNewestRunning(RE::PlayerCharacter* a_player, const RE::ActiveEffect* a_ending) noexcept
		{
			const auto* effects = a_player ? a_player->GetActiveEffectList() : nullptr;
			if (!effects)
				return nullptr;

			RE::ActiveEffect* newest = nullptr;
			for (const auto& entry : effects->data)
			{
				auto* effect = entry.get();
				if (!effect || effect == a_ending ||
					!effect->flags.all(Flags::kAppliedEffects) || effect->flags.any(Flags::kRemovedEffects) ||
					effect->effect->effectSetting->data.archetype != RE::EffectArchetypes::ArchetypeID::kSlowTime)
					continue;

				if (!newest || effect->elapsedSeconds < newest->elapsedSeconds)
					newest = effect;
			}
			return newest;
		}

		// Same values as SlowTimeEffect::Start.
		static void Apply(RE::VATS* a_vats, RE::PlayerCharacter* a_player, RE::ActiveEffect* a_effect) noexcept
		{
			static REL::Relocation<float*> playerMultSetting{ RE::ID::VATS::PlayerMagicTimeSlowdownMult };
			static REL::Relocation<float(RE::ActiveEffect*)> getMagnitude{ RE::ID::ActiveEffect::GetMagnitude };

			float playerMult = *playerMultSetting;
			RE::BGSObjectInstance spell{ a_effect->spell, nullptr };
			RE::BGSEntryPoint::HandleEntryPoint(RE::BGSEntryPoint::ENTRY_POINT::kModPlayerMagicSlowdown,
				static_cast<RE::Actor*>(a_player), &spell, &playerMult);
			a_vats->SetMagicTimeSlowdown(getMagnitude(a_effect), playerMult);
		}

		static void HKEndSlowdown(RE::VATS* a_vats, const RE::ActiveEffect* a_effect, float a_playerMult) noexcept
		{
			// Already finished: a second dose may have started since.
			if (a_effect->flags.any(Flags::kRemovedEffects))
				return;

			// Zero means VATS or a get-up ended the slowdown on purpose.
			if (a_vats->magicTimeSlowdown > 0.0F)
			{
				auto* player = RE::PlayerCharacter::GetSingleton();
				if (auto* running = FindNewestRunning(player, a_effect))
				{
					Apply(a_vats, player, running);
					return;
				}
			}
			a_vats->SetMagicTimeSlowdown(0.0F, a_playerMult);
		}

		// A kill cam that ends during slow time returns to the slow speed.
		static void HKEndPlayback(RE::BSTimer* a_timer, float a_mult, bool a_now) noexcept
		{
			const auto slowdown = RE::VATS::GetSingleton()->magicTimeSlowdown;
			a_timer->SetGlobalTimeMultiplier(slowdown > 0.0F ? slowdown : a_mult, a_now);
		}
	}

	ModuleSlowTimeOverlap::ModuleSlowTimeOverlap() :
		Module("Slow Time Overlap", &bFixesSlowTimeOverlap)
	{}

	bool ModuleSlowTimeOverlap::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace slowTimeOverlapDetail;

		const bool isOG = RELEX::IsRuntimeOG();
		const auto finishBase = RE::ID::SlowTimeEffect::Finish.address();
		const auto destroyBase = RE::ID::SlowTimeEffect::Dtor.address();
		const auto finish = finishBase + 0x39;
		const auto destroy = destroyBase + (isOG ? 0x4E : 0x55);
		const auto endPlayback = REL::Relocation<uintptr_t>{ RE::ID::VATS::SetMode, REL::Offset{ 0x3B5, 0x43C } }.address();

		// xorps xmm1, xmm1; NG/AE load the VATS singleton between it and the call.
		const auto finishArg = finish - (isOG ? 3 : 10);
		const auto destroyArg = destroy - (isOG ? 3 : 10);

		if (!RELEX::Validate(finishBase + 0x0A, { 0x48, 0x8B, 0xF9 }) ||  // mov rdi, rcx
			!RELEX::Validate(destroyBase + (isOG ? 0x0A : 0x0F), { 0x48, 0x8B, 0xF9 }, { 0x48, 0x8B, 0xF1 }))  // mov rdi/rsi, rcx
			return SkipMismatch("the slow time effect register"sv);

		if (!RELEX::Validate(finishArg, { 0x0F, 0x57, 0xC9, 0xE8 }, { 0x0F, 0x57, 0xC9, 0x48, 0x8B, 0x0D }) ||
			!RELEX::Validate(destroyArg, { 0x0F, 0x57, 0xC9, 0xE8 }, { 0x0F, 0x57, 0xC9, 0x48, 0x8B, 0x0D }) ||
			!RELEX::IsCallTo(finish, RE::ID::VATS::SetMagicTimeSlowdown.address()) ||
			!RELEX::IsCallTo(destroy, RE::ID::VATS::SetMagicTimeSlowdown.address()))
			return SkipMismatch("the slow time reset"sv);

		if (!RELEX::Validate(RE::ID::ActiveEffect::GetMagnitude.address(),
				{ 0x48, 0x83, 0xEC, 0x38, 0x8B, 0x81, 0x84, 0x00, 0x00, 0x00 }))
			return SkipMismatch("the effect magnitude"sv);

		if (!RELEX::IsCallTo(endPlayback, RE::ID::BSTimer::SetGlobalTimeMultiplier.address()))
			return SkipMismatch("the VATS playback end"sv);

		if (!RELEX::DetourCall(finish, reinterpret_cast<uintptr_t>(&HKEndSlowdown)))
			return false;
		RELEX::WriteSafe(finishArg, { 0x48, 0x8B, 0xD7 });  // mov rdx, rdi (the effect)

		if (!RELEX::DetourCall(destroy, reinterpret_cast<uintptr_t>(&HKEndSlowdown)))
			return false;
		if (isOG)
			RELEX::WriteSafe(destroyArg, { 0x48, 0x8B, 0xD7 });  // mov rdx, rdi
		else
			RELEX::WriteSafe(destroyArg, { 0x48, 0x8B, 0xD6 });  // mov rdx, rsi

		return RELEX::DetourCall(endPlayback, reinterpret_cast<uintptr_t>(&HKEndPlayback)) != 0;
	}
}

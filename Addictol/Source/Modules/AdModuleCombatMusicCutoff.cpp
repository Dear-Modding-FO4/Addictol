// Thanks to uniwars for finding this bug in Skyrim: https://www.nexusmods.com/skyrimspecialedition/mods/205793
#include <Modules/AdModuleCombatMusicCutoff.h>
#include <Core/AdUtils.h>

#include <RE/C/CombatManager.h>

#include <limits>

namespace Addictol
{
	namespace combatMusicCutoffDetail
	{
		static bool (*ShouldPlayCombatMusic_orig)(RE::CombatManager*) = nullptr;

		static bool HKShouldPlayCombatMusic(RE::CombatManager* a_manager) noexcept
		{
			const bool play = ShouldPlayCombatMusic_orig(a_manager);

			// The game clears a pending stop only when music starts or ends.
			if (play)
			{
				constexpr auto unset = std::numeric_limits<float>::lowest();
				a_manager->combatMusicStopTimer = { unset, unset };
			}

			return play;
		}
	}

	ModuleCombatMusicCutoff::ModuleCombatMusicCutoff() :
		Module("Combat Music Cutoff", &bFixesCombatMusicCutoff)
	{}

	bool ModuleCombatMusicCutoff::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace combatMusicCutoffDetail;

		const auto target = RE::ID::CombatManager::ShouldPlayCombatMusic.address();
		if (!RELEX::Validate(target,
			{ 0x40, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56 },  // push rbp, rsi, rdi, r12, r14
			{ 0x48, 0x89, 0x4C, 0x24, 0x08, 0x56, 0x57 }))  // mov [rsp+8], rcx; push rsi, rdi
			return SkipMismatch("the combat music check"sv);

		*reinterpret_cast<uintptr_t*>(&ShouldPlayCombatMusic_orig) =
			RELEX::DetourJump(target, reinterpret_cast<uintptr_t>(&HKShouldPlayCombatMusic));
		return ShouldPlayCombatMusic_orig != nullptr;
	}
}

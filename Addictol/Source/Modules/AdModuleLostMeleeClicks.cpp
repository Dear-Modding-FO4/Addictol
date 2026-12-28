// Thanks to uniwars for finding this bug in Skyrim: https://www.nexusmods.com/skyrimspecialedition/mods/205793
#include <Modules/AdModuleLostMeleeClicks.h>
#include <Core/AdUtils.h>

namespace Addictol
{
	ModuleLostMeleeClicks::ModuleLostMeleeClicks() :
		Module("Lost Melee Clicks", &bFixesLostMeleeClicks)
	{}

	bool ModuleLostMeleeClicks::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		// NG/AE inline the check into OnButtonEvent.
		const auto target = REL::Relocation<uintptr_t>{
			RELEX::IsRuntimeOG() ? RE::ID::AttackBlockHandler::PerformDualAttackCheck : RE::ID::AttackBlockHandler::OnButtonEvent,
			REL::Offset{ 0xA2, 0x1E4 } }.address();

		// ja Pending; left type check; jbe Wait; Pending: cmp [handler+28h], 0
		if (!RELEX::Validate(target,
			{ 0x77, 0x08, 0x8D, 0x47, 0x01, 0x83, 0xF8, 0x07, 0x76, 0x0B, 0x48, 0x83, 0x7E, 0x28, 0x00 },
			{ 0x77, 0x09, 0x41, 0x8D, 0x46, 0x01, 0x83, 0xF8, 0x07, 0x76, 0x07, 0x48, 0x83, 0x7F, 0x28, 0x00 }))
			return SkipMismatch("the dual attack check"sv);

		// Melee has no dual attack to wait for, and the wait drops short presses.
		RELEX::WriteSafe(target, { 0xEB });
		return true;
	}
}

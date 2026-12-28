// Thanks to uniwars for finding this bug in Skyrim: https://www.nexusmods.com/skyrimspecialedition/mods/205793
#include <Modules/AdModuleMagicClockDrift.h>
#include <Core/AdUtils.h>

#include <RE/B/BSTimer.h>

#include <bit>

namespace Addictol
{
	namespace magicClockDriftDetail
	{
		static double s_clock = 0.0;

		// A double keeps the part of each frame that the float clock rounds away.
		static float HKAddDelta(float a_clock) noexcept
		{
			// Waits and resets also write it. Bits, as /fp:fast mishandles NaN.
			if (std::bit_cast<uint32_t>(static_cast<float>(s_clock)) != std::bit_cast<uint32_t>(a_clock))
				s_clock = a_clock;

			s_clock += RE::BSTimer::QGameDeltaTime();
			return static_cast<float>(s_clock);
		}
	}

	ModuleMagicClockDrift::ModuleMagicClockDrift() :
		Module("Magic Clock Drift", &bFixesMagicClockDrift)
	{}

	bool ModuleMagicClockDrift::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace magicClockDriftDetail;

		const auto add = REL::Relocation<uintptr_t>{ RE::ID::ProcessLists::UpdateProcessLists, REL::Offset{ 0x194, 0x183 } }.address();
		const auto load = add - 17;
		const auto loadDelta = add - 9;
		const auto store = add + 12;

		if (!RELEX::ValidateAll({
				{ load, { 0xF3, 0x0F, 0x10, 0x05 } },  // movss xmm0, [clock]
				{ loadDelta, { 0xF3, 0x44, 0x0F, 0x10, 0x0D } },  // movss xmm9, [game delta]
				{ add, { 0xF3, 0x41, 0x0F, 0x58, 0xC1, 0x0F, 0x2F, 0x05 } },  // addss xmm0, xmm9; comiss xmm0, [limit]
				{ store, { 0xF3, 0x0F, 0x11, 0x05 } }  // movss [clock], xmm0
			}) ||
			RELEX::ResolveRip(load + 4) != RELEX::ResolveRip(store + 4) ||
			RELEX::ResolveRip(loadDelta + 5) != RE::ID::BSTimer::QGameDeltaTime.address())
			return SkipMismatch("the magic clock update"sv);

		// A call fits over the addss: no volatile register but xmm0 is live.
		return RELEX::DetourCall(add, reinterpret_cast<uintptr_t>(&HKAddDelta)) != 0;
	}
}

// Thanks to uniwars for finding this bug in Skyrim: https://www.nexusmods.com/skyrimspecialedition/mods/204770
#include <Modules/AdModulePerkRegrant.h>
#include <Core/AdUtils.h>

#include <RE/A/Actor.h>
#include <RE/B/BGSLoadGameBuffer.h>
#include <RE/B/BGSPerk.h>
#include <RE/P/PerkRankData.h>

#include <algorithm>

namespace Addictol
{
	namespace perkRegrantDetail
	{
		inline constexpr size_t kEntryRankOffset = 0x08;  // BGSPerkEntry, zero-based

		// NumRanks counts the nextPerk chain, so only entries tell which ranks exist.
		[[nodiscard]] static uint32_t GetLastEntryRank(const RE::BGSPerk& a_perk) noexcept
		{
			uint32_t last = 0;
			for (const auto* const entry : a_perk.perkEntries)
				if (entry)
					last = std::max(last, *(reinterpret_cast<const uint8_t*>(entry) + kEntryRankOffset) + 1u);

			return last;
		}

		// The caller ranks up to the result plus one, and refuses above NumRanks.
		static uint8_t HKGetPerkRank(RE::Actor* a_actor, RE::BGSPerk* a_perk) noexcept
		{
			const auto rank = a_actor->GetPerkRank(a_perk);
			const auto numRanks = static_cast<uint8_t>(a_perk->data.numRanks);
			const auto last = GetLastEntryRank(*a_perk);

			// 255 plus one would wrap to rank 0.
			return last && rank >= last && numRanks != UINT8_MAX ? numRanks : rank;
		}

		// Repairs saves where a second grant already moved the perk past its entries.
		static void HKLoadDataEndian(RE::BGSLoadGameBuffer* a_buffer, uint8_t* a_rank, uint32_t a_size, uint32_t a_count) noexcept
		{
			a_buffer->LoadDataEndian(a_rank, a_size, a_count);

			const auto* const record = reinterpret_cast<const RE::PerkRankData*>(a_rank - offsetof(RE::PerkRankData, currentRank));
			const auto last = record->perk ? GetLastEntryRank(*record->perk) : 0;
			if (last && *a_rank > last)
				*a_rank = static_cast<uint8_t>(last);
		}
	}

	ModulePerkRegrant::ModulePerkRegrant() :
		Module("Perk Regrant", &bFixesPerkRegrant)
	{}

	bool ModulePerkRegrant::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace perkRegrantDetail;

		const auto rankUp = REL::Relocation<uintptr_t>{ RE::ID::Perks::AddPerkImpl, REL::Offset{ 0x30, 0x2F } }.address();
		const auto loadRank = REL::Relocation<uintptr_t>{ RE::ID::Perks::LoadGame, REL::Offset{ 0x1B8, 0x12F } }.address();

		// lea esi/edi, [rax+1]; cmp [perk+5Ah], sil/dil
		if (!RELEX::IsCallTo(rankUp, RE::ID::Actor::GetPerkRank.address()) ||
			!RELEX::Validate(rankUp + 5, { 0x8D, 0x70, 0x01, 0x41, 0x38, 0x76, 0x5A }, { 0x8D, 0x78, 0x01, 0x40, 0x38, 0x7D, 0x5A }))
			return SkipMismatch("the perk rank-up"sv);

		// mov r8d, r9d; add rdx, 8 / add rdx, 8; mov rcx, rbp
		if (!RELEX::IsCallTo(loadRank, RE::ID::BGSLoadGameBuffer::LoadDataEndian.address()) ||
			!RELEX::Validate(loadRank - 7, { 0x45, 0x8B, 0xC1, 0x48, 0x83, 0xC2, 0x08 }, { 0x48, 0x83, 0xC2, 0x08, 0x48, 0x8B, 0xCD }))
			return SkipMismatch("the perk rank load"sv);

		return RELEX::DetourCall(rankUp, reinterpret_cast<uintptr_t>(&HKGetPerkRank)) &&
			RELEX::DetourCall(loadRank, reinterpret_cast<uintptr_t>(&HKLoadDataEndian));
	}
}

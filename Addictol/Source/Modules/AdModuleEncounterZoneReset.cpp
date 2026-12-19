#include <Modules/AdModuleEncounterZoneReset.h>
#include <Core/AdUtils.h>

#include <RE/B/BGSEncounterZone.h>
#include <RE/B/BGSSaveLoadGame.h>
#include <RE/C/Calendar.h>
#include <RE/M/Main.h>
#include <RE/P/PlayerCharacter.h>
#include <RE/T/TESObjectCELL.h>
#include <REL/ASM.h>

namespace Addictol
{
	namespace encounterZoneResetDetail
	{
		using Transfer = void (*)(RE::TESObjectCELL*, RE::TESObjectREFR*, bool);
		static Transfer s_transfer{};

		[[nodiscard]] bool IsRepositioning(const RE::PlayerCharacter& a_player) noexcept
		{
			const auto* main = RE::Main::GetSingleton();
			const auto* save = RE::BGSSaveLoadGame::GetSingleton();
			// Match the engine's cell detach guard during save restoration.
			return !main || main->resetGame || !save || (save->iGlobalFlags & 2) ||
				a_player.positioning || a_player.queuedTargetLoc.isValid;
		}

		void TransferPlayer(RE::TESObjectCELL* a_cell, RE::TESObjectREFR* a_ref, bool a_flag)
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (!player || a_ref != player || !a_cell || a_cell->IsInterior() || IsRepositioning(*player))
				return s_transfer(a_cell, a_ref, a_flag);

			// The transfer can clear the old parent before assigning the new one.
			const auto* from = player->GetParentCell();
			if (!from || from == a_cell || !from->IsAttached() || from->IsInterior() ||
				!from->worldSpace || from->worldSpace != a_cell->worldSpace)
				return s_transfer(a_cell, a_ref, a_flag);

			auto* zone = from->GetEncounterZone();
			const auto* calendar = RE::Calendar::GetSingleton();
			if (!zone || !zone->GetFormID() || zone->NeverResets() || !calendar || !calendar->gameDaysPassed)
				return s_transfer(a_cell, a_ref, a_flag);

			const auto previous = zone->gameData.detachTime;
			const auto hours = calendar->GetHoursPassed();
			s_transfer(a_cell, a_ref, a_flag);

			// Never replace a forced reset (-1) or a newer engine write.
			if (player->GetParentCell() != a_cell || IsRepositioning(*player) ||
				zone->gameData.detachTime != previous || zone == a_cell->GetEncounterZone() ||
				!(hours > 0.0f && hours < static_cast<float>(UINT32_MAX)))
				return;

			const auto now = static_cast<uint32_t>(hours);
			if (previous < now)
				zone->SetDetachTime(now);
		}

		[[nodiscard]] bool IsPlayerTransfer(uintptr_t a_site, uintptr_t a_target) noexcept
		{
			return RELEX::IsCallTo(a_site, a_target) &&
				RELEX::Validate(a_site - 20, { 0xF0, 0xFF, 0x05 }) &&
				RELEX::Validate(a_site - 13, { 0x48, 0x8B, 0x15 }) &&
				RELEX::Validate(a_site - 6, { 0x45, 0x33, 0xC0, 0x48, 0x8B, 0xC8 }) &&
				RELEX::Validate(a_site + 5, { 0xF0, 0xFF, 0x0D }) &&
				RELEX::ResolveRip(a_site - 17) == RELEX::ResolveRip(a_site + 8);
		}
	}

	ModuleEncounterZoneReset::ModuleEncounterZoneReset() :
		Module("Encounter Zone Reset", &bFixesEncounterZoneReset)
	{}

	bool ModuleEncounterZoneReset::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace encounterZoneResetDetail;
		const auto version = REX::FModule::GetExecutingModule().GetFileVersion();
		const bool ae = version == F4SE::RUNTIME_1_11_240;
		if (!ae && version != F4SE::RUNTIME_1_10_163)
		{
			Skip("exterior player transfers not verified for this runtime"sv);
			return false;
		}

		// AE also inlines the JobListEnd crossing path in Main::OnIdle.
		const auto target = REL::ID{ 128520, 2200618 }.address();
		const auto crossing = REL::ID{ 826184, 2228948 }.address() + 0x113;
		const auto idle = ae ? RE::ID::Main::OnIdle.address() + 0x2A5 : 0;
		if (!RELEX::Validate(target, { 0x44, 0x88, 0x44, 0x24, 0x18, 0x48, 0x89, 0x54, 0x24, 0x10 }) ||
			!IsPlayerTransfer(crossing, target) || (ae && !IsPlayerTransfer(idle, target)))
		{
			Skip("exterior player transfer changed or already patched"sv);
			return false;
		}

		auto& trampoline = REL::GetTrampoline();
		const size_t callCount = ae ? 2 : 1;
		if (trampoline.free_size() < callCount * sizeof(REL::ASM::JMP14))
		{
			Skip("insufficient trampoline space for exterior player transfers"sv);
			return false;
		}
		s_transfer = reinterpret_cast<Transfer>(target);
		trampoline.write_call<5>(crossing, TransferPlayer);
		if (ae)
			trampoline.write_call<5>(idle, TransferPlayer);
		return true;
	}
}
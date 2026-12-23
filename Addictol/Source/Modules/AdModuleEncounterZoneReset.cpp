#include <Modules/AdModuleEncounterZoneReset.h>
#include <Core/AdUtils.h>

#include <RE/B/BGSEncounterZone.h>
#include <RE/B/BGSLocation.h>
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

		using ZoneShouldReset = bool (*)(RE::BGSEncounterZone*);
		static ZoneShouldReset s_zoneShouldReset{};

		using ZoneShouldResetCell = bool (*)(RE::BGSEncounterZone*, RE::TESObjectCELL*);
		static ZoneShouldResetCell s_zoneShouldResetCell{};

		// The engine only asks about the cell if the zone agrees first.
		bool DeferToCell(RE::BGSEncounterZone*)
		{
			return true;
		}

		[[nodiscard]] bool HasExpired(RE::TESObjectCELL* a_cell)
		{
			using GetDetachTime = uint32_t (*)(RE::TESObjectCELL*);
			using CheckShouldReset = bool (*)(uint32_t, uint32_t, bool);
			static REL::Relocation<GetDetachTime> getDetachTime{ REL::ID{ 551379, 2200239 } };
			static REL::Relocation<CheckShouldReset> checkShouldReset{ REL::ID{ 1049959, 2200355 } };

			const auto* calendar = RE::Calendar::GetSingleton();
			if (!calendar || !calendar->gameDaysPassed)
				return false;

			const auto* location = a_cell->GetLocation();
			return checkShouldReset(static_cast<uint32_t>(calendar->GetHoursPassed()),
				getDetachTime(a_cell), location && location->cleared);
		}

		bool ShouldResetCell(RE::BGSEncounterZone* a_zone, RE::TESObjectCELL* a_cell)
		{
			if (s_zoneShouldReset(a_zone) && s_zoneShouldResetCell(a_zone, a_cell))
				return true;

			// Visits elsewhere in the zone must not hold back an unvisited interior.
			return a_cell->IsInterior() && !a_zone->NeverResets() && !a_zone->IsWorkshop() &&
				HasExpired(a_cell);
		}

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

		[[nodiscard]] bool IsPlayerTransfer(uintptr_t a_site, uintptr_t a_target, uintptr_t a_player) noexcept
		{
			return RELEX::IsCallTo(a_site, a_target) &&
				RELEX::Validate(a_site - 20, { 0xF0, 0xFF, 0x05 }) &&
				RELEX::Validate(a_site - 13, { 0x48, 0x8B, 0x15 }) &&
				RELEX::ResolveRip(a_site - 10) == a_player &&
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
		const bool og = version == F4SE::RUNTIME_1_10_163;
		if (!og && version != F4SE::RUNTIME_1_10_984 && version != F4SE::RUNTIME_1_11_240)
		{
			Skip("exterior player transfers not verified for this runtime"sv);
			return false;
		}

		const auto target = REL::ID{ 128520, 2200618 }.address();
		const auto player = REL::ID{ 303410, 2698073 }.address();
		const auto crossing = REL::Relocation<uintptr_t>{ REL::ID{ 826184, 2228948 }, REL::Offset{ 0x113 } }.address();
		// OG calls the shared update; newer builds also inline it in Main::OnIdle.
		const auto idle = og ? 0 : REL::Relocation<uintptr_t>{ RE::ID::Main::OnIdle, REL::Offset{ 0x2A5 } }.address();
		if (!IsPlayerTransfer(crossing, target, player) ||
			(idle && !IsPlayerTransfer(idle, target, player)))
		{
			Skip("exterior player transfer changed or already patched"sv);
			return false;
		}

		const auto zoneCheck = REL::Relocation<uintptr_t>{ REL::ID{ 1080467, 2200352 }, REL::Offset{ 0x117, 0x175 } }.address();
		const auto cellCheck = zoneCheck + 0xF;
		const auto zoneShouldReset = REL::ID{ 1435586, 2199474 }.address();
		const auto zoneShouldResetCell = REL::ID{ 1449601, 2199470 }.address();
		// test al, al; jz past the cell check
		if (!RELEX::IsCallTo(zoneCheck, zoneShouldReset) || !RELEX::IsCallTo(cellCheck, zoneShouldResetCell) ||
			!RELEX::Validate(zoneCheck + 5, { 0x84, 0xC0, 0x74, 0x12 }))
		{
			Skip("cell reset decision changed or already patched"sv);
			return false;
		}

		auto& trampoline = REL::GetTrampoline();
		const size_t callCount = og ? 3 : 4;
		if (trampoline.free_size() < callCount * sizeof(REL::ASM::JMP14))
		{
			Skip("insufficient trampoline space for encounter zone hooks"sv);
			return false;
		}
		s_zoneShouldReset = reinterpret_cast<ZoneShouldReset>(zoneShouldReset);
		s_zoneShouldResetCell = reinterpret_cast<ZoneShouldResetCell>(zoneShouldResetCell);
		trampoline.write_call<5>(cellCheck, ShouldResetCell);
		trampoline.write_call<5>(zoneCheck, DeferToCell);

		s_transfer = reinterpret_cast<Transfer>(target);
		trampoline.write_call<5>(crossing, TransferPlayer);
		if (idle)
			trampoline.write_call<5>(idle, TransferPlayer);
		return true;
	}
}
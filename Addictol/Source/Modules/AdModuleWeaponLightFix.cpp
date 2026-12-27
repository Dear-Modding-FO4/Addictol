#include <Modules/AdModuleWeaponLightFix.h>

#include <Core/AdUtils.h>
#include <Core/AdXbyak.h>
#include <RE/B/BGSEquipSlot.h>
#include <RE/B/BGSObjectInstance.h>
#include <RE/T/TESObjectWEAP.h>

namespace Addictol
{
	namespace
	{
		using ClearLights = void (*)(RE::PlayerCharacter*);

		// The player-only branch runs in an attachment job. Inspect its current arguments only.
		// Slot 2 adds a throwable without replacing the gun. Its own lights still attach and detach normally.
		void HKClearWeaponLights(RE::PlayerCharacter* a_player, const RE::BGSObjectInstance* a_item,
			uint32_t a_index, ClearLights a_clear) noexcept
		{
			if (a_index == 2 && a_item && a_item->object && a_item->object->IsWeapon())
			{
				const auto* weapon = static_cast<const RE::TESObjectWEAP*>(a_item->object);
				if (weapon->IsThrownWeapon() && weapon->equipSlot && weapon->equipSlot->GetFormID() == 0x00046AAC)
					return;
			}

			a_clear(a_player);
		}

		// Actor::UseAmmo writes the remaining count to the gun's iWeaponCharge in both views.
		// A throwable has its own inventory count. Zero would play the gun's empty effect.
		struct WeaponChargePatch : RELEX::Stub
		{
			WeaponChargePatch(uintptr_t a_site, uintptr_t a_player)
			{
				Xbyak::Label original;
				cmp(ebx, 2);  // BGSEquipIndex of the throwable
				jne(original);
				mov(rax, a_player);
				cmp(r15, ptr[rax]);
				jne(original);

				// Both biped references are already held. Resume before the ammo and cleanup logic.
				JumpTo(a_site + 0x49);

				L(original);
				mov(rax, ptr[rsp + 0x60]);
				JumpTo(a_site + 5);
			}
		};

		struct WeaponLightCall : RELEX::Stub
		{
			explicit WeaponLightCall(uintptr_t a_clear)
			{
				// RCX already holds the player. Reuse the caller's return address and shadow space.
				mov(rdx, r14);
				mov(r8d, edi);
				mov(r9, a_clear);
				JumpTo(reinterpret_cast<uintptr_t>(&HKClearWeaponLights));
			}
		};
	}

	ModuleWeaponLightFix::ModuleWeaponLightFix() :
		Module("Weapon Light Fix", &bFixesWeaponLightFix)
	{}

	bool ModuleWeaponLightFix::DoQuery() const noexcept
	{
		if (REX::FModule::GetExecutingModule().GetFileVersion() != F4SE::RUNTIME_1_11_240)
		{
			Skip("weapon attachment verified only on 1.11.240"sv);
			return false;
		}
		if (IsModDLLPresent("WeaponLightTrace.dll"))
		{
			Skip("WeaponLightTrace already handles weapon attachment"sv);
			return false;
		}
		return true;
	}

	bool ModuleWeaponLightFix::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		// AE TESObjectREFR::AttachWeapon (0x511B10) saves the index in EDI and the item in R14.
		// The call at +0x7F clears playerLights before either biped has seen the new item.
		const auto attach = REL::ID{ 2201111 }.address();
		const auto clear = REL::ID{ 2233230 }.address();
		const auto site = attach + 0x7F;
		if (!RELEX::Validate(attach + 0x19, { 0x48, 0x8B, 0xF1, 0x41, 0x8B, 0xF8 }) ||
			!RELEX::Validate(attach + 0x2B, { 0x4C, 0x8B, 0xF2, 0x4A, 0x8B, 0x04, 0xC0 }) ||
			!RELEX::Validate(site - 9, { 0x75, 0x7E, 0x48, 0x8B, 0x0D, 0xE1, 0xB7, 0xDC, 0x02 }) ||
			!RELEX::IsCallTo(site, clear) ||
			!RELEX::Validate(clear, { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0xB1, 0xB0, 0x07, 0x00, 0x00 }))
		{
			Skip("weapon light clear changed or already patched"sv);
			return false;
		}

		// AE Actor::UseAmmo saves the equip index in EBX and the actor in R15.
		const auto useAmmo = REL::ID{ 2231061 }.address();
		const auto setGraphVar = REL::ID{ 2194367 }.address();
		const auto player = REL::ID{ 4798212 }.address();
		const auto charge = useAmmo + 0x25C;
		if (!RELEX::Validate(useAmmo + 0x28, { 0x41, 0x8B, 0xD8, 0x4C, 0x89, 0x74, 0x24, 0x50, 0x48, 0x8B, 0xF2, 0x4C, 0x8B, 0xF9 }) ||
			!RELEX::Validate(charge, { 0x48, 0x8B, 0x44, 0x24, 0x60, 0x48, 0x85, 0xC0, 0x74, 0x21, 0x45, 0x8B, 0xCC,
				0x4C, 0x8D, 0x05, 0x70, 0xE4, 0x41, 0x02, 0xBA, 0x29, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xC8 }) ||
			!RELEX::IsCallTo(charge + 0x1C, setGraphVar) ||
			!RELEX::Validate(charge + 0x21, { 0x48, 0x8B, 0x44, 0x24, 0x60, 0x48, 0x8B, 0x4C, 0x24, 0x68,
				0x48, 0x85, 0xC9, 0x74, 0x19, 0x48, 0x3B, 0xC8, 0x74, 0x14, 0x45, 0x8B, 0xCC, 0x4C, 0x8D, 0x05,
				0x45, 0xE4, 0x41, 0x02, 0xBA, 0x29, 0x00, 0x00, 0x00 }) ||
			!RELEX::IsCallTo(charge + 0x44, setGraphVar) ||
			!RELEX::Validate(charge + 0x49, { 0x45, 0x84, 0xF6, 0x74, 0x0E }))
		{
			Skip("weapon charge update changed or already patched"sv);
			return false;
		}

		if (!RELEX::XbyakJump<WeaponChargePatch>(charge, charge, player))
			return false;

		return RELEX::XbyakCall<WeaponLightCall>(site, clear) != 0;
	}
}

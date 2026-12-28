#include <Modules/AdModuleWeaponLightFix.h>

#include <Core/AdUtils.h>
#include <Core/AdXbyak.h>
#include <RE/IDs.h>

namespace Addictol
{
	namespace weaponLightFixDetail
	{
		// AttachWeapon only calls ClearLights for the player. Slot 2 leaves the gun in slot 0 equipped.
		struct WeaponLightCall : RELEX::Stub
		{
			WeaponLightCall(uintptr_t a_clear, bool a_og)
			{
				Xbyak::Label original;
				if (a_og)
					cmp(dword[rsp + 0x48], 2);  // AttachWeapon reloads R8D at [rsp + 0x40] outside this call.
				else
					cmp(edi, 2);
				jne(original);
				ret();

				L(original);
				JumpTo(a_clear);
			}
		};

		// Actor::UseAmmo writes the remaining throwable count to the gun's iWeaponCharge in both views.
		struct WeaponChargePatch : RELEX::Stub
		{
			WeaponChargePatch(uintptr_t a_site, uintptr_t a_player, bool a_og)
			{
				Xbyak::Label original;
				if (a_og)
					cmp(dword[rbp + 0xF0], 2);
				else
					cmp(ebx, 2);
				jne(original);
				push(rax);
				mov(rax, a_player);
				cmp(a_og ? rdi : r15, ptr[rax]);
				pop(rax);
				jne(original);

				// Resume before empty-stack handling and biped release.
				JumpTo(a_site + (a_og ? 0x3D : 0x49));

				L(original);
				if (a_og)
				{
					// Replay the displaced null check on the first biped.
					Xbyak::Label first;
					test(r15, r15);
					jnz(first);
					JumpTo(a_site + 0x1C);
					L(first);
				}
				else
					mov(rax, ptr[rsp + 0x60]);
				JumpTo(a_site + 5);
			}
		};

		static bool CheckAttachment(uintptr_t a_attach, uintptr_t a_site, uintptr_t a_player, bool a_og) noexcept
		{
			const auto clearPlayer = REL::ID{ 303410, 2698073 }.address();
			if (!RELEX::Validate(a_site - 7, { 0x48, 0x8B, 0x0D }) || RELEX::ResolveRip(a_site - 4) != clearPlayer)
				return false;

			if (a_og)
				return RELEX::Validate(a_attach + 5, { 0x44, 0x89, 0x44, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20 }) &&
					RELEX::Validate(a_attach + 0x9D, { 0x44, 0x8B, 0x44, 0x24, 0x40 }) &&
					RELEX::Validate(a_attach + 0x63, { 0x48, 0x3B, 0x3D }) && RELEX::ResolveRip(a_attach + 0x66) == a_player &&
					RELEX::Validate(a_site - 13, { 0x0F, 0x85, 0x9B, 0x00, 0x00, 0x00 });

			return RELEX::Validate(a_attach + 0x19, { 0x48, 0x8B, 0xF1, 0x41, 0x8B, 0xF8 }) &&
				RELEX::Validate(a_attach + 0x67, { 0x48, 0x3B, 0x35 }) && RELEX::ResolveRip(a_attach + 0x6A) == a_player &&
				RELEX::Validate(a_site - 9, { 0x75, 0x7E });
		}

		static bool CheckCharge(uintptr_t a_useAmmo, uintptr_t a_site, bool a_og) noexcept
		{
			const auto setGraphVar = RE::ID::BipedAnim::SetObjectGraphVariableInt.address();
			if (a_og)
				return RELEX::Validate(a_useAmmo, { 0x44, 0x89, 0x44, 0x24, 0x18, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56,
						0x48, 0x8D, 0xAC, 0x24, 0x58, 0xFF, 0xFF, 0xFF }) &&
					RELEX::Validate(a_useAmmo + 0x27, { 0x48, 0x8B, 0xF9 }) &&
					RELEX::Validate(a_useAmmo + 0x19A, { 0x8B, 0x95, 0xF0, 0x00, 0x00, 0x00 }) &&
					RELEX::Validate(a_site, { 0x4D, 0x85, 0xFF, 0x74, 0x17, 0x4C, 0x8D, 0x05 }) &&
					RELEX::Validate(a_site + 0xC, { 0x44, 0x8B, 0xCE, 0xBA, 0x29, 0x00, 0x00, 0x00, 0x49, 0x8B, 0xCF }) &&
					RELEX::IsCallTo(a_site + 0x17, setGraphVar) &&
					RELEX::Validate(a_site + 0x1C, { 0x4D, 0x85, 0xE4, 0x74, 0x1C, 0x4D, 0x3B, 0xE7, 0x74, 0x17, 0x4C, 0x8D, 0x05 }) &&
					RELEX::ResolveRip(a_site + 8) == RELEX::ResolveRip(a_site + 0x29) &&
					RELEX::Validate(a_site + 0x2D, { 0x44, 0x8B, 0xCE, 0xBA, 0x29, 0x00, 0x00, 0x00, 0x49, 0x8B, 0xCC }) &&
					RELEX::IsCallTo(a_site + 0x38, setGraphVar) &&
					RELEX::Validate(a_site + 0x3D, { 0x45, 0x84, 0xED, 0x74, 0x12 });

			return RELEX::Validate(a_useAmmo + 0x28, { 0x41, 0x8B, 0xD8, 0x4C, 0x89, 0x74, 0x24, 0x50, 0x48, 0x8B, 0xF2, 0x4C, 0x8B, 0xF9 }) &&
				RELEX::Validate(a_site, { 0x48, 0x8B, 0x44, 0x24, 0x60, 0x48, 0x85, 0xC0, 0x74, 0x21, 0x45, 0x8B, 0xCC, 0x4C, 0x8D, 0x05 }) &&
				RELEX::Validate(a_site + 0x14, { 0xBA, 0x29, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xC8 }) &&
				RELEX::IsCallTo(a_site + 0x1C, setGraphVar) &&
				RELEX::Validate(a_site + 0x21, { 0x48, 0x8B, 0x44, 0x24, 0x60, 0x48, 0x8B, 0x4C, 0x24, 0x68,
					0x48, 0x85, 0xC9, 0x74, 0x19, 0x48, 0x3B, 0xC8, 0x74, 0x14, 0x45, 0x8B, 0xCC, 0x4C, 0x8D, 0x05 }) &&
				RELEX::ResolveRip(a_site + 0x10) == RELEX::ResolveRip(a_site + 0x3B) &&
				RELEX::Validate(a_site + 0x3F, { 0xBA, 0x29, 0x00, 0x00, 0x00 }) &&
				RELEX::IsCallTo(a_site + 0x44, setGraphVar) &&
				RELEX::Validate(a_site + 0x49, { 0x45, 0x84, 0xF6, 0x74, 0x0E });
		}
	}

	ModuleWeaponLightFix::ModuleWeaponLightFix() :
		Module("Weapon Light Fix", &bFixesWeaponLightFix)
	{}

	bool ModuleWeaponLightFix::DoQuery() const noexcept
	{
		const auto version = REX::FModule::GetExecutingModule().GetFileVersion();
		if (version != F4SE::RUNTIME_1_10_163 && version != F4SE::RUNTIME_1_10_984 && version != F4SE::RUNTIME_1_11_240)
		{
			Skip("unsupported weapon attachment runtime"sv);
			return false;
		}
		return true;
	}

	bool ModuleWeaponLightFix::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace weaponLightFixDetail;

		const bool og = RELEX::IsRuntimeOG();
		const auto player = RE::ID::PlayerCharacter::Singleton.address();
		const auto attach = REL::ID{ 1555834, 2201111 }.address();
		const auto clear = REL::ID{ 469357, 2233230 }.address();
		const auto site = attach + (og ? 0x7C : 0x7F);
		if (!CheckAttachment(attach, site, player, og) || !RELEX::IsCallTo(site, clear) ||
			!RELEX::Validate(clear, { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0xB1, 0xB0, 0x07, 0x00, 0x00 }))
		{
			Skip("weapon light clear changed or already patched"sv);
			return false;
		}

		const auto useAmmo = REL::ID{ 228455, 2231061 }.address();
		const auto charge = useAmmo + (og ? 0x1DA : 0x25C);
		if (!CheckCharge(useAmmo, charge, og))
		{
			Skip("weapon charge update changed or already patched"sv);
			return false;
		}

		if (!RELEX::XbyakJump<WeaponChargePatch>(charge, charge, player, og))
			return false;

		return RELEX::XbyakCall<WeaponLightCall>(site, clear, og) != 0;
	}
}

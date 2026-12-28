// Thanks to uniwars for finding this bug in Skyrim: https://www.nexusmods.com/skyrimspecialedition/mods/205792
#include <Modules/AdModuleResurrectInvisible.h>
#include <Core/AdUtils.h>

namespace Addictol
{
	namespace resurrectInvisibleDetail
	{
		using Resurrect_t = void(RE::Actor*, bool, bool);

		inline constexpr float kSkipFade = 2.0f;  // SetAlpha adds this to apply the alpha at once

		static Resurrect_t* s_resurrect = nullptr;

		// Resurrect never undoes the zero alpha that the death scripts set.
		static void HKResurrect(RE::Actor* a_actor, bool a_resetInventory, bool a_attach3D) noexcept
		{
			const bool wasDead = a_actor->IsDead(false);
			s_resurrect(a_actor, a_resetInventory, a_attach3D);

			// Actors placed dead in the editor stay dead.
			if (!wasDead || a_actor->IsDead(false))
				return;

			auto* const process = a_actor->currentProcess;
			if (!process || !process->middleHigh)
				return;

			auto& alpha = process->middleHigh->alphaMult;
			if (alpha != 0.0f && alpha != kSkipFade)
				return;

			alpha = 1.0f;
			a_actor->UpdateAlpha();
		}
	}

	ModuleResurrectInvisible::ModuleResurrectInvisible() :
		Module("Resurrect Invisible", &bFixesResurrectInvisible)
	{}

	bool ModuleResurrectInvisible::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace resurrectInvisibleDetail;

		const auto resurrect = RE::ID::Actor::Resurrect.address();

		if (!RELEX::Validate(resurrect, { 0x48, 0x89, 0x6C, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x0F, 0xB6, 0xEA, 0x48, 0x8B, 0xF9 }) ||
			!RELEX::IsCallTo(resurrect + 0x10, RE::ID::TESObjectREFR::GetEditorDead.address()))
			return SkipMismatch("Actor::Resurrect"sv);

		s_resurrect = reinterpret_cast<Resurrect_t*>(RELEX::DetourJump(resurrect, reinterpret_cast<uintptr_t>(&HKResurrect)));
		return s_resurrect != nullptr;
	}
}

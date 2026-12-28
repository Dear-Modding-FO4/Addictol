#include <Modules/AdModuleCrashRemoveRef.h>
#include <Core/AdUtils.h>

#include <RE/T/TESObjectREFR.h>

namespace Addictol
{
	struct BGSObjectVisibilityManager
	{
		// For some reason, the deletion array contains pointers not to REFR, but to some file.

		static void RemoveReference(BGSObjectVisibilityManager* a_this, RE::TESObjectREFR& a_ref) noexcept
		{
			if (a_ref.formType != RE::TESObjectREFR::FORM_ID)
				return;

			RemoveReference_orig(a_this, a_ref);
		}

		inline static decltype(RemoveReference)* RemoveReference_orig{ nullptr };
	};

	ModuleCrashRemoveRef::ModuleCrashRemoveRef() :
		Module("Crash Remove Ref", &bFixesCrashRemoveRefFix)
	{}

	bool ModuleCrashRemoveRef::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		const auto target = RE::ID::BGSObjectVisibilityManager::RemoveReference.address();
		const bool matches = RELEX::Validate(target,
			{ 0x40, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0x82, 0xE0, 0x00, 0x00, 0x00 },
			{ 0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x82, 0xE0, 0x00, 0x00, 0x00 });
		if (!matches)
			return SkipMismatch("the visibility manager removal"sv);

		*((uintptr_t*)&BGSObjectVisibilityManager::RemoveReference_orig) = 
			RELEX::DetourJump(target,
			reinterpret_cast<uintptr_t>(&BGSObjectVisibilityManager::RemoveReference));

		return BGSObjectVisibilityManager::RemoveReference_orig != nullptr;
	}
}

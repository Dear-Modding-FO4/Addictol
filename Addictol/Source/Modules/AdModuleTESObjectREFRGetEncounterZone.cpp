#include <Modules/AdModuleTESObjectREFRGetEncounterZone.h>
#include <Core/AdExtraForm.h>
#include <Core/AdUtils.h>

#include <RE/B/BGSEncounterZone.h>
#include <RE/B/BGSLocation.h>
#include <RE/T/TESObjectREFR.h>

namespace Addictol
{
	ModuleTESObjectREFRGetEncounterZone::ModuleTESObjectREFRGetEncounterZone() :
		Module("TESObjectREFRGetEncounterZone", &bFixesTESObjectREFRGetEncounterZone)
	{}

	bool ModuleTESObjectREFRGetEncounterZone::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		REL::Relocation<uintptr_t> Target{ RE::ID::TESObjectREFR::GetEncounterZone };

		if (!RELEX::ValidateAll({
			{ Target.address() + 0xD, { 0x48, 0x8B, 0x89, 0x00, 0x01, 0x00, 0x00 } },     // mov rcx, [rcx+100h]
			{ Target.address() + 0x91, { 0x48, 0x8B, 0x8F, 0x00, 0x01, 0x00, 0x00 } } }) ||  // mov rcx, [rdi+100h]
			!RELEX::IsCallTo(Target.address() + 0x14, RE::ID::ExtraDataList::GetEncounterZone.address()) ||
			!RELEX::IsCallTo(Target.address() + 0x98, RE::ID::ExtraDataList::GetLocation.address()))
			return SkipMismatch("the encounter zone lookup"sv);

		ExtraFormGetter<RE::TESObjectREFR, RE::BGSEncounterZone>::Install(Target.address() + 0xD, Target.address() + 0x14);
		ExtraFormGetter<RE::TESObjectREFR, RE::BGSLocation>::Install(Target.address() + 0x91, Target.address() + 0x98);

		return true;
	}
}
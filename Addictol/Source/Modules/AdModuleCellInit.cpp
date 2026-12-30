#include <Modules/AdModuleCellInit.h>
#include <Core/AdExtraForm.h>
#include <Core/AdUtils.h>

#include <RE/B/BGSLocation.h>
#include <RE/T/TESObjectCELL.h>

namespace Addictol
{
	ModuleCellInit::ModuleCellInit() :
		Module("Cell Init", &bFixesCellInit)
	{}

	bool ModuleCellInit::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		const auto target = RE::ID::TESObjectCELL::GetLocation.address();

		// mov rcx, [rbx+48h]; call ExtraDataList::GetLocation
		if (!RELEX::Validate(target + 0x3A, { 0x48, 0x8B, 0x4B, 0x48 }) ||
			!RELEX::IsCallTo(target + 0x3E, RE::ID::ExtraDataList::GetLocation.address()))
			return SkipMismatch("the cell location lookup"sv);

		ExtraFormGetter<RE::TESObjectCELL, RE::BGSLocation>::Install(target + 0x3A, target + 0x3E);

		return true;
	}
}

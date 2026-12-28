#include <Modules/AdModuleInitTints.h>
#include <Core/AdUtils.h>
#include <REL/REL.h>
#include <RE/IDs.h>

namespace Addictol
{
	ModuleInitTints::ModuleInitTints() :
		Module("Init Tints", &bFixesInitTints)
	{}

	bool ModuleInitTints::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		if (!RELEX::IsRuntimeOG())
		{
			// NG/AE

			// Removing all checks that block the load for tints by 0x0 plugin and the IsChargenPresent flag.
			auto Target = RE::ID::TESNPC::Load.address();
			const auto freeTints = RE::ID::TESNPC::FreeTintingData.address() + 0xF3;
			if (!RELEX::ValidateAll({
				{ Target + 0x654, { 0x41, 0x8B, 0x47, 0x70, 0xC1, 0xE8, 0x02, 0xA8, 0x01, 0x75, 0x2A } },
				{ Target + 0x89B, { 0x41, 0x8B, 0x47, 0x70, 0xC1, 0xE8, 0x02, 0xA8, 0x01, 0x75, 0x2A } },
				{ freeTints, { 0x8B, 0x4E, 0x70, 0xC1, 0xE9, 0x02, 0xF6, 0xC1, 0x01 } } }))
				return SkipMismatch("the tint loading"sv);

			RELEX::WriteSafeNop(Target + 0x654, 0x35);
			RELEX::WriteSafeNop(Target + 0x89B, 0x35);

			// This function check load CCC plugins
			// Causes error sometimes load game
			//if (RELEX::IsRuntimeNG())
			//	RELEX::WriteSafeNop(REL::ID(2192358).address() + 0x44, 0x19);
			//else
			//	RELEX::WriteSafeNop(REL::ID(2192358).address() + 0x47, 0x3B);

			// Skipping the entire section, can't delete the pointer, otherwise will go back to where started.
			RELEX::WriteSafe(freeTints, { 0xE9, 0x7D, 0x00, 0x00, 0x00, 0x90 });
		}
		else
		{
			// OG

			// Removing all checks that block the load for tints by 0x0 plugin and the IsChargenPresent flag.
			auto Target = RE::ID::TESNPC::Load.address();		
			const auto freeTints = RE::ID::TESNPC::FreeTintingData.address() + 0xF9;
			if (!RELEX::ValidateAll({
				{ Target + 0x63D, { 0x41, 0x8B, 0x47, 0x70, 0xC1, 0xE8, 0x02, 0xA8, 0x01, 0x75, 0x2A } },
				{ Target + 0x850, { 0x41, 0x8B, 0x47, 0x70, 0xC1, 0xE8, 0x02, 0xA8, 0x01, 0x75, 0x2A } },
				{ freeTints, { 0x8B, 0x4F, 0x70, 0xC1, 0xE9, 0x02, 0xF6, 0xC1, 0x01 } } }))
				return SkipMismatch("the tint loading"sv);

			RELEX::WriteSafeNop(Target + 0x63D, 0x35);
			RELEX::WriteSafeNop(Target + 0x850, 0x35);

			// This function check load CCC plugins
			// Causes error sometimes load game
			//RELEX::WriteSafeNop(REL::ID(779416).address() + 0x21, 0x19);		
			//RELEX::WriteSafeNop(REL::ID(1444263).address() + 0x54, 0x19);

			// Skipping the entire section, can't delete the pointer, otherwise will go back to where started.
			RELEX::WriteSafe(freeTints, { 0xE9, 0x9C, 0x00, 0x00, 0x00, 0x90 });
		}

		return true;
	}
}
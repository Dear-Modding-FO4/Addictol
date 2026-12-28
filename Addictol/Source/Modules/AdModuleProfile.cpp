#include <Modules/AdModuleProfile.h>
#include <Core/AdUtils.h>
#include <RE/S/Setting.h>

#define strcasecmp _stricmp

namespace Addictol
{
	static bool hk_nullsub_C30008() noexcept
	{
		auto iniDef = RE::INISettingCollection::GetSingleton();
		auto iniPref = RE::INIPrefSettingCollection::GetSingleton();
		auto& pSettingSrc = iniPref->settings;

		for (auto setting : pSettingSrc)
		{
			auto findSetting = iniDef->GetSetting(setting->GetKey());
			if (!findSetting)
				iniDef->settings.push_front(setting);
		}

		return false;
	}

	ModuleProfile::ModuleProfile() :
		Module("Profile", &bPatchesProfile)
	{}

	bool ModuleProfile::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		// The replaced call goes to a stub that only returns false: xor al, al; ret
		const auto site = REL::Relocation{ RE::ID::Main::StartUp, REL::Offset{ 0x3BE, 0x4A7, 0x538 } }.get();
		if (!RELEX::Validate(site, { 0xE8 }) || !RELEX::Validate(RELEX::ResolveRip(site + 1), { 0x32, 0xC0, 0xC3 }))
			return SkipMismatch("the startup"sv);

		RELEX::DetourCall(site, 
			(uintptr_t)&hk_nullsub_C30008);

		return true;
	}
}
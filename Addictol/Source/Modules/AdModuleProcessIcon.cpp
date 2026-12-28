#include <Modules/AdModuleProcessIcon.h>
#include <Core/AdUtils.h>

#include <windows.h>

namespace Addictol
{
	static ATOM BSGraphics__InitWindows__RegisterClassA(WNDCLASSA* lpWndClass)
	{
		// Assign the loaded icon handles
		lpWndClass->hIcon = LoadIcon(lpWndClass->hInstance, MAKEINTRESOURCE(101));	// Taskbar (Large)
		return RegisterClassA(lpWndClass);
	}

	ModuleProcessIcon::ModuleProcessIcon() :
		Module("Process Icon")
	{}

	bool ModuleProcessIcon::DoQuery() const noexcept
	{
		if (IsModDLLPresent("Fallout4ProcessIconFix.dll"))
		{
			Skip("standalone 'Fallout4ProcessIconFix.dll' is installed"sv);
			return false;
		}

		return true;
	}

	bool ModuleProcessIcon::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		// call [RegisterClassA]
		const auto site = REL::Relocation(REL::ID{ 193854, 2276814 }, REL::Offset{ 0x92, 0x194 }).address();
		const bool matches = RELEX::Validate(site, { 0xFF, 0x15 }) && RELEX::Validate(site + 6,
			{ 0x40, 0x38, 0x2D },
			{ 0x44, 0x8B, 0x35 });
		if (!matches)
			return SkipMismatch("the window setup"sv);

		RELEX::DetourCall(site,
			reinterpret_cast<uintptr_t>(&BSGraphics__InitWindows__RegisterClassA));

		return true;
	}
}
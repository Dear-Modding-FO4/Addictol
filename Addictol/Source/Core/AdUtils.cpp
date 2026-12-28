#include <REX/FModule.h>
#include <REL/Utility.h>
#include <Core/AdUtils.h>
#include <Core/AdIAT.h>
#include <Core/AdAssert.h>
#include <detours/Detours.h>

#include <INI/SimpleIni.h>

#undef ERROR
#undef MEM_RELEASE
#undef MAX_PATH
#undef PAGE_EXECUTE_READWRITE
#undef IMAGE_DOS_SIGNATURE

std::string AdGetRuntimePath() noexcept
{
    static char	appPath[4096] = { 0 };

    if (appPath[0])
        return appPath;

    AdAssert(REX::W32::GetModuleFileNameA(REX::W32::GetModuleHandleA(nullptr), appPath, sizeof(appPath)));
    return appPath;
}

std::string AdGetRuntimeDirectory() noexcept
{
    std::string runtimeDirectory;

    if (runtimeDirectory.empty())
    {
        std::string	runtimePath = AdGetRuntimePath();
        // truncate at last slash
        std::string::size_type	lastSlash = runtimePath.rfind('\\');
        if (lastSlash != std::string::npos)
            // if we don't find a slash something is VERY WRONG
            runtimeDirectory = runtimePath.substr(0, lastSlash + 1);
    }

    return runtimeDirectory;
}

namespace RELEX
{
	ScopeLock::ScopeLock(uintptr_t a_target, uintptr_t a_size) noexcept :
		_unlocked(false), _old(0), _target(a_target), _size(a_size)
	{
		_unlocked = REX::W32::VirtualProtect(reinterpret_cast<void*>(a_target), (size_t)a_size,
			REX::W32::PAGE_EXECUTE_READWRITE, (uint32_t*)&_old);
	}

	ScopeLock::ScopeLock(void* a_target, uintptr_t a_size) noexcept :
		_unlocked(false), _old(0), _target((uintptr_t)a_target), _size(a_size)
	{
		_unlocked = REX::W32::VirtualProtect(a_target, (size_t)a_size, REX::W32::PAGE_EXECUTE_READWRITE, (uint32_t*)&_old);
	}

	ScopeLock::~ScopeLock() noexcept
	{
		if (_unlocked)
		{
			// Ignore if this fails, the memory was copied either way
			REX::W32::VirtualProtect(reinterpret_cast<void*>(_target), (size_t)_size, _old, (uint32_t*)&_old);
			REX::W32::FlushInstructionCache(REX::W32::GetCurrentProcess(), (void*)_target, _size);
			_unlocked = false;
		}
	}

	ScopeEvent::ScopeEvent(bool a_manualReset, bool a_initialState, const std::string_view& a_name) noexcept :
		handle(CreateEventA(nullptr, a_manualReset, a_initialState, a_name.data()))
	{}

	ScopeEvent::~ScopeEvent() noexcept { CloseHandle(handle); }

	ScopeEvent::Result ScopeEvent::WaitFor(uint32_t a_ms, bool a_alertable) const noexcept
	{
		return static_cast<ScopeEvent::Result>(REX::W32::WaitForSingleObjectEx(handle, a_ms, a_alertable));
	}

	void ScopeEvent::Set() const noexcept { if (handle) SetEvent(handle); }
	void ScopeEvent::Reset() const noexcept { if (handle) ResetEvent(handle); }

	void Write(uintptr_t a_target, const std::initializer_list<uint8_t>& a_data) noexcept
	{
		if (!a_target || !a_data.size()) return;
		REL::Write(a_target, (const void*)a_data.begin(), a_data.size());
	}

	void WriteNop(uintptr_t a_target, size_t a_size) noexcept
	{
		if (!a_target || !a_size) return;
		std::fill_n(reinterpret_cast<std::uint8_t*>(a_target), a_size, REL::NOP);
	}

	void WriteSafe(uintptr_t a_target, const std::initializer_list<uint8_t>& a_data) noexcept
	{
		if (!a_target || !a_data.size()) return;

		ScopeLock Lock(a_target, a_data.size());
		if (Lock.HasUnlocked())
			REL::Write(a_target, (const void*)a_data.begin(), a_data.size());
	}

	void WriteSafeNop(uintptr_t a_target, size_t a_size) noexcept
	{
		if (!a_target || !a_size) return;
		ScopeLock Lock(a_target, a_size);
		if (Lock.HasUnlocked())
			std::fill_n(reinterpret_cast<std::uint8_t*>(a_target), a_size, REL::NOP);
	}

	bool IsRuntimeOG() noexcept
	{
		return REX::FModule::IsRuntimeOG();
	}

	bool IsRuntimeNG() noexcept
	{
		return REX::FModule::IsRuntimeNG();
	}

	bool IsRuntimeAE() noexcept
	{
		return REX::FModule::IsRuntimeAE();
	}

	static uintptr_t DetourCheckRel32AndReturnDestAddress(uintptr_t a_target) noexcept
	{
		auto target = reinterpret_cast<const uint8_t*>(a_target);
		if ((target[0] == 0xE8) || (target[0] == 0xE9))
		{
			auto rel32 = reinterpret_cast<const int32_t*>(a_target + 1);
			return a_target + *rel32 + 5;
		}
		else if ((target[0] == 0xFF) && ((target[1] == 0x15) || (target[1] == 0x25)))
		{
			auto rel32 = reinterpret_cast<const int32_t*>(a_target + 2);
			return *reinterpret_cast<uintptr_t*>(a_target + *rel32 + 6);
		}
		return 0;
	}

	uintptr_t DetourJump(uintptr_t a_target, uintptr_t a_function) noexcept
	{
		auto destAddress = DetourCheckRel32AndReturnDestAddress(a_target);
		auto detourAddress = Detours::X64::DetourFunction(a_target, a_function, Detours::X64Option::USE_REL32_JUMP);
		return detourAddress && destAddress ? destAddress : detourAddress;
	}

	uintptr_t DetourCall(uintptr_t a_target, uintptr_t a_function) noexcept
	{
		auto destAddress = DetourCheckRel32AndReturnDestAddress(a_target);
		auto detourAddress = Detours::X64::DetourFunction(a_target, a_function, Detours::X64Option::USE_REL32_CALL);
		return detourAddress && destAddress ? destAddress : detourAddress;
	}

	uintptr_t DetourJump(const REL::Relocation<>& a_target, uintptr_t a_function) noexcept
	{
		return DetourJump(a_target.address(), a_function);
	}

	uintptr_t DetourCall(const REL::Relocation<>& a_target, uintptr_t a_function) noexcept
	{
		return DetourCall(a_target.address(), a_function);
	}

	uintptr_t DetourVTable(uintptr_t a_target, uintptr_t a_function, uint32_t a_index) noexcept
	{
		return Detours::X64::DetourVTable(a_target, a_function, a_index);
	}

	uintptr_t DetourIAT(const char* a_importModule, const char* a_functionName, uintptr_t a_function) noexcept
	{
		return PatchImport(REX::FModule::GetExecutingModule().GetBaseAddress(), a_importModule, a_functionName, a_function);
	}

	uintptr_t DetourIAT(uintptr_t a_targetModule, const char* a_importModule,
		const char* a_functionName, uintptr_t a_function) noexcept
	{
		return PatchImport(a_targetModule, a_importModule, a_functionName, a_function);
	}

	uintptr_t DetourIAT(const char* a_importModule, uint16_t a_ordinal, uintptr_t a_function) noexcept
	{
		return PatchImport(REX::FModule::GetExecutingModule().GetBaseAddress(), a_importModule, a_ordinal, a_function);
	}

	uintptr_t DetourIATDelayed(const char* a_importModule, const char* a_functionName,
		uintptr_t a_function) noexcept
	{
		return Detours::IATDelayedHook(REX::FModule::GetExecutingModule().GetBaseAddress(), a_importModule, a_functionName, a_function);
	}

	uintptr_t DetourIATDelayed(uintptr_t a_targetModule, const char* a_importModule,
		const char* a_functionName, uintptr_t a_function) noexcept
	{
		return Detours::IATDelayedHook(a_targetModule, a_importModule, a_functionName, a_function);
	}

	bool Validate(uintptr_t a_target, const std::initializer_list<uint8_t>& a_expected) noexcept
	{
		return a_expected.size() != 0 && !std::memcmp(reinterpret_cast<const void*>(a_target), a_expected.begin(), a_expected.size());
	}

	bool ValidateUniqueSignature(uintptr_t a_target, std::span<const uint8_t> a_signature) noexcept
	{
		if (!Validate(a_target, a_signature))
			return false;

		const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleA("Fallout4.exe"));
		if (!base)
			return false;
		const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
		const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
		const auto* section = IMAGE_FIRST_SECTION(nt);
		for (uint16_t index = 0; index < nt->FileHeader.NumberOfSections; ++index)
		{
			if (std::memcmp(section[index].Name, ".text", 5) != 0)
				continue;
			const auto* begin = reinterpret_cast<const uint8_t*>(base + section[index].VirtualAddress);
			const auto size = static_cast<size_t>(section[index].Misc.VirtualSize);

			bool matched = false;
			for (size_t offset = 0; offset + a_signature.size() <= size; ++offset)
			{
				if (std::memcmp(begin + offset, a_signature.data(), a_signature.size()) == 0)
				{
					if (matched)
					 	return false;

					matched = true;
				}
			}

			return matched;
		}

		return false;
	}

	bool ValidateAll(std::initializer_list<ExpectedBytes> a_sites) noexcept
	{
		return std::ranges::all_of(a_sites, [](const ExpectedBytes& a_site) { return Validate(a_site.target, a_site.bytes); });
	}

	uintptr_t TryDetourJump(uintptr_t a_target, uintptr_t a_function,
		const std::initializer_list<uint8_t>& a_expected) noexcept
	{
		return Validate(a_target, a_expected) ? DetourJump(a_target, a_function) : 0;
	}

	uintptr_t TryDetourCall(uintptr_t a_target, uintptr_t a_function,
		const std::initializer_list<uint8_t>& a_expected) noexcept
	{
		return Validate(a_target, a_expected) ? DetourCall(a_target, a_function) : 0;
	}

	bool IsCallTo(uintptr_t a_site, uintptr_t a_callee) noexcept
	{
		return Validate(a_site, { 0xE8 }) && DetourCheckRel32AndReturnDestAddress(a_site) == a_callee;
	}

	bool IsJumpTo(uintptr_t a_site, uintptr_t a_callee) noexcept
	{
		return Validate(a_site, { 0xE9 }) && DetourCheckRel32AndReturnDestAddress(a_site) == a_callee;
	}
}

namespace Addictol
{
	StdTimer globalStdTimer{};
	QpcTimer globalQpcTimer{};

	uint32_t LogLimiter::Take() noexcept
	{
		const auto count = m_count.fetch_add(1, std::memory_order_relaxed);
		if (count < m_limit)
			return count + 1;

		if (count == m_limit)
			REX::INFO("{}"sv, m_mutedNotice);
		return 0;
	}

	QpcTimer::QpcTimer() noexcept :
		freq(GetQpcFrequency())
	{}

	double QpcTimer::Now() const noexcept
	{
		LARGE_INTEGER value{};
		return (freq && QueryPerformanceCounter(&value)) ?
			(static_cast<double>(value.QuadPart) * 1000.0) / static_cast<double>(freq) :
			0.0;
	}

	double StdTimer::Now() const noexcept
	{
		auto now = std::chrono::steady_clock::now();
		std::chrono::duration<double, std::milli> time_since_epoch = now.time_since_epoch();
		return time_since_epoch.count();
	}

	uint32_t Extend16(uint32_t a_in) noexcept
	{
		return (a_in & 0x8000) ? (0xFFFF0000 | a_in) : a_in;
	}

	uint32_t Extend8(uint32_t a_in) noexcept
	{
		return (a_in & 0x80) ? (0xFFFFFF00 | a_in) : a_in;
	}

	uint16_t Swap16(uint16_t a_in) noexcept
	{
		return	((a_in >> 8) & 0x00FF) |
			((a_in << 8) & 0xFF00);
	}

	uint32_t Swap32(uint32_t a_in) noexcept
	{
		return	((a_in >> 24) & 0x000000FF) |
			((a_in >> 8) & 0x0000FF00) |
			((a_in << 8) & 0x00FF0000) |
			((a_in << 24) & 0xFF000000);
	}

	uint64_t Swap64(uint64_t a_in) noexcept
	{
		uint64_t temp;

		temp = Swap32((uint32_t)a_in);
		temp <<= 32;
		temp |= Swap32((uint32_t)(a_in >> 32));

		return temp;
	}

	void SwapFloat(float* a_in) noexcept
	{
		auto temp = (uint32_t*)a_in;
		*temp = Swap32(*temp);
	}

	void SwapDouble(double* a_in) noexcept
	{
		auto temp = (uint64_t*)a_in;
		*temp = Swap64(*temp);
	}

	bool IsBigEndian() noexcept
	{
		union
		{
			uint16_t	u16;
			uint8_t		u8[2];
		} temp{};

		temp.u16 = 0x1234;

		return temp.u8[0] == 0x12;
	}

	bool IsLittleEndian() noexcept
	{
		return !IsBigEndian();
	}

	std::string& Trim(std::string& String) noexcept
	{
		constexpr static char whitespaceDelimiters[] = " \t\n\r\f\v";

		if (!String.empty())
		{
			String.erase(String.find_last_not_of(whitespaceDelimiters) + 1);
			String.erase(0, String.find_first_not_of(whitespaceDelimiters));
		}

		return String;
	}

	bool WriteINISettingInt(const wchar_t* a_INIFile, const wchar_t* a_optionName, long a_value) noexcept
	{
		if (!a_INIFile || !a_optionName)
			return false;

		return WriteINISettingString(a_INIFile, a_optionName, std::to_wstring(a_value).c_str());
	}

	bool WriteINISettingFloat(const wchar_t* a_INIFile, const wchar_t* a_optionName, float a_value) noexcept
	{
		if (!a_INIFile || !a_optionName)
			return false;

		return WriteINISettingString(a_INIFile, a_optionName, std::to_wstring(a_value).c_str());
	}

	bool WriteINISettingString(const wchar_t* a_INIFile, const wchar_t* a_optionName, const wchar_t* a_value) noexcept
	{
		if (!a_INIFile || !a_optionName || !a_value)
			return false;

		std::wstring op = a_optionName;
		auto it = op.find_first_of(L':');
		if (it == std::wstring::npos)
			return false;

		std::wstring sec = op.substr(it + 1);
		op = op.substr(0, it);

		auto proc = *(uintptr_t*)REL::GetIATAddr("kernel32.dll"sv, "WritePrivateProfileStringA"sv);
		if (*(uint8_t*)proc == 0xE9)
		{
			// Inject detected, maybe PrivateProfileRedirector F4 mod

			CSimpleIniW ini;
			ini.LoadFile(a_INIFile);
			ini.SetValue(sec.c_str(), op.c_str(), a_value, nullptr, true);
			ini.SaveFile(a_INIFile);
		}

		return WritePrivateProfileStringW(sec.c_str(), op.c_str(), a_value, a_INIFile);
	}

	std::string WideToSysChar(const std::wstring& s) noexcept
	{
		if (s.empty() || !s.length())
			return "";

		auto w2mb = [](const wchar_t* a_src, int32_t a_srcLen, char* a_dst = nullptr, int32_t a_dstLen = 0)
			{
				return REX::W32::WideCharToMultiByte(CP_ACP, 0, a_src, a_srcLen, a_dst, a_dstLen, nullptr, nullptr);
			};

		auto len = w2mb(s.c_str(), static_cast<int32_t>(s.length()));
		if (len > 0)
		{
			auto buf = std::make_unique<char[]>((size_t)len + 1);
			std::fill_n(buf.get(), (size_t)len + 1, 0);
			w2mb(s.c_str(), static_cast<int32_t>(s.length()), buf.get(), len);
			return buf.get();
		}

		return "";
	}

	std::wstring SysCharToWide(const std::string& s) noexcept
	{
		if (s.empty() || !s.length())
			return L"";

		auto mb2w = [](const char* a_src, std::int32_t a_srcLen, wchar_t* a_dst = nullptr, std::int32_t a_dstLen = 0)
			{
				return REX::W32::MultiByteToWideChar(CP_ACP, 0, a_src, a_srcLen, a_dst, a_dstLen);
			};

		int len = mb2w(s.c_str(), static_cast<int32_t>(s.length()));
		if (len > 0)
		{
			auto buf = std::make_unique<wchar_t[]>((size_t)len + 1);
			std::fill_n(buf.get(), (size_t)len + 1, 0);
			mb2w(s.c_str(), static_cast<int32_t>(s.length()), buf.get(), len);
			return buf.get();
		}

		return L"";
	}

	// Added F4SE 0.7.1+
	const char* GetSaveFolderName() noexcept
	{
		return "Fallout4";
	}

	static std::optional<bool> LINUX_DETECT = std::nullopt;

	bool UserUseWine() noexcept
	{
		if (LINUX_DETECT == std::nullopt)
		{
			auto hmod = REX::W32::GetModuleHandleA("kernel32.dll");
			if (hmod && REX::W32::GetProcAddress(hmod, "wine_get_unix_file_name"))
			{
				LINUX_DETECT = true;
				return LINUX_DETECT.value();
			}

			if (getenv("WINEDATADIR") || getenv("WINEPREFIX") || getenv("WINEHOMEDIR"))
			{
				LINUX_DETECT = true;
				return LINUX_DETECT.value();
			}

			LINUX_DETECT = false;
		}

		return LINUX_DETECT.value();
	}

	bool IsWineBuiltinDLL(const char* moduleName) noexcept
	{
		if (!moduleName)
			return false;

		auto hmod = REX::W32::GetModuleHandleA(moduleName);
		if (!hmod)
			return false;

		const auto dos = reinterpret_cast<const REX::W32::IMAGE_DOS_HEADER*>(hmod);
		if (!dos || dos->magic != REX::W32::IMAGE_DOS_SIGNATURE)
			return false;

		static constexpr char wineBuiltinSignature[] = "Wine builtin DLL";
		return !std::memcmp(dos + 1, wineBuiltinSignature, sizeof(wineBuiltinSignature));
	}

	bool IsWineFakeDLL(const char* moduleName) noexcept
	{
		if (!moduleName)
			return false;

		auto hmod = REX::W32::GetModuleHandleA(moduleName);
		if (!hmod)
			return false;

		const auto dos = reinterpret_cast<const REX::W32::IMAGE_DOS_HEADER*>(hmod);
		if (!dos || dos->magic != REX::W32::IMAGE_DOS_SIGNATURE)
			return false;

		static constexpr char wineFakeSignature[] = "Wine placeholder DLL";
		return !std::memcmp(dos + 1, wineFakeSignature, sizeof(wineFakeSignature));
	}

	bool IsModDLLPresent(const char* moduleName) noexcept
	{
		if (!moduleName)
			return false;

		if (REX::W32::GetModuleHandleA(moduleName))
			return true;

		// later plugins are not loaded yet
		char self[4096]{};
		if (!REX::W32::GetModuleFileNameA(REX::W32::GetCurrentModule(), self, sizeof(self)))
			return false;

		const std::string_view path{ self };
		const auto lastSlash = path.rfind('\\');
		if (lastSlash == std::string_view::npos)
			return false;

		std::error_code error;
		return std::filesystem::exists(
			std::format("{}\\{}", path.substr(0, lastSlash), moduleName), error);
	}

	CodeLocation LocateCode(const void* a_address) noexcept
	{
		CodeLocation location;
		location.offset = reinterpret_cast<uintptr_t>(a_address);

		HMODULE module{ nullptr };
		char path[std::size(CodeLocation{}.module)]{};
		if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				static_cast<LPCSTR>(a_address), &module) ||
			!GetModuleFileNameA(module, path, static_cast<DWORD>(std::size(path))))
			return location;

		const std::string_view name{ path };
		const auto file = name.substr(name.find_last_of("\\/") + 1);
		const auto length = std::min(file.size(), std::size(location.module) - 1);
		std::memcpy(location.module, file.data(), length);
		location.module[length] = '\0';
		location.offset -= reinterpret_cast<uintptr_t>(module);
		return location;
	}
}
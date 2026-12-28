#pragma once

#include <atomic>
#include <string>
#include <initializer_list>
#include <span>
#include <string_view>
#include <stdint.h>
#include <Core/AdClock.h>
#include <Core/AdSignature.h>
#include <F4SE/Impl/PCH.h>

#include <ctime>
#include <chrono>

std::string AdGetRuntimePath() noexcept;
std::string AdGetRuntimeDirectory() noexcept;

#define AD_DECLARE_CONSTRUCTOR_HOOK(Class) \
	static Class *__ctor__(void *Instance) \
	{ \
		return new (Instance) Class(); \
	} \
	\
	static Class *__dtor__(Class *Thisptr, unsigned __int8) \
	{ \
		Thisptr->~Class(); \
		return Thisptr; \
	}

namespace RELEX
{
	class ScopeLock
	{
		bool _unlocked;
		uint32_t _old;
		uintptr_t _target, _size;

		ScopeLock(const ScopeLock&) = delete;
		ScopeLock operator=(const ScopeLock&) = delete;
	public:
		ScopeLock(uintptr_t a_target, uintptr_t a_size) noexcept;
		ScopeLock(void* a_target, uintptr_t a_size) noexcept;
		virtual ~ScopeLock() noexcept;

		[[nodiscard]] inline virtual bool HasUnlocked() const noexcept(true) { return _unlocked; }
	};

	class ScopeEvent
	{
		REX::W32::HANDLE handle;

		ScopeEvent(ScopeEvent&&) = delete;
		ScopeEvent(const ScopeEvent&) = delete;
		ScopeEvent operator=(ScopeEvent&&) = delete;
		ScopeEvent operator=(const ScopeEvent&) = delete;
	public:
		enum class Result : uint32_t
		{
			WaitObject0		= 0x0,
			WaitAbandoned	= 0x80,
			WaitTimeout		= 0x102,
			WaitFailed		= 0xFFFFFFFF,
		};

		ScopeEvent(bool a_manualReset, bool a_initialState, const std::string_view& a_name) noexcept;
		~ScopeEvent() noexcept;

		[[nodiscard]] inline bool Empty() const noexcept { return !handle; }
		[[nodiscard]] Result WaitFor(uint32_t a_ms, bool a_alertable = false) const noexcept;

		void Set() const noexcept;
		void Reset() const noexcept;
	};

	template <class T>
	class ScopeValue
	{
		T& _slot;
		T _saved;

		ScopeValue(const ScopeValue&) = delete;
		ScopeValue operator=(const ScopeValue&) = delete;
	public:
		ScopeValue(T& a_slot, T a_value) noexcept :
			_slot{ a_slot },
			_saved{ std::exchange(a_slot, a_value) }
		{}

		~ScopeValue() noexcept { _slot = _saved; }
	};

	void Write(uintptr_t a_target, const std::initializer_list<uint8_t>& a_data) noexcept;
	void WriteNop(uintptr_t a_target, size_t a_size) noexcept;
	void WriteSafe(uintptr_t a_target, const std::initializer_list<uint8_t>& a_data) noexcept;
	void WriteSafeNop(uintptr_t a_target, size_t a_size) noexcept;

	[[nodiscard]] bool IsRuntimeOG() noexcept;
	[[nodiscard]] bool IsRuntimeNG() noexcept;
	[[nodiscard]] bool IsRuntimeAE() noexcept;

	uintptr_t DetourJump(uintptr_t a_target, uintptr_t a_function) noexcept;
	uintptr_t DetourCall(uintptr_t a_target, uintptr_t a_function) noexcept;
	uintptr_t DetourJump(const REL::Relocation<>& a_target, uintptr_t a_function) noexcept;
	uintptr_t DetourCall(const REL::Relocation<>& a_target, uintptr_t a_function) noexcept;

	template<class T>
	inline static uintptr_t DetourClassJump(uintptr_t a_target, T a_function) noexcept
	{
		return DetourJump(a_target, *(uintptr_t*)&a_function);
	}

	template<class T>
	inline static uintptr_t DetourClassCall(uintptr_t a_target, T a_function) noexcept
	{
		return DetourCall(a_target, *(uintptr_t*)&a_function);
	}

	template<class T>
	inline static uintptr_t DetourClassJump(const REL::Relocation<>& a_target, T a_function) noexcept
	{
		return DetourJump(a_target, *(uintptr_t*)&a_function);
	}

	template<class T>
	inline static uintptr_t DetourClassCall(const REL::Relocation<>& a_target, T a_function) noexcept
	{
		return DetourCall(a_target, *(uintptr_t*)&a_function);
	}

	template<class T, class... _Types>
	inline static uintptr_t XbyakJump(uintptr_t a_target, _Types&&... _Args) noexcept
	{
		auto patch = new T(_Args...);
		return DetourJump(a_target, (uintptr_t)patch->getCode());
	}

	template<class T, class... _Types>
	inline static uintptr_t XbyakCall(uintptr_t a_target, _Types&&... _Args) noexcept
	{
		auto patch = new T(_Args...);
		return DetourCall(a_target, (uintptr_t)patch->getCode());
	}

	uintptr_t DetourVTable(uintptr_t a_target, uintptr_t a_function, uint32_t a_index) noexcept;
	uintptr_t DetourIAT(const char* a_importModule, const char* a_functionName, uintptr_t a_function) noexcept;
	uintptr_t DetourIAT(uintptr_t a_targetModule, const char* a_importModule, const char* a_functionName, uintptr_t a_function) noexcept;
	uintptr_t DetourIAT(const char* a_importModule, uint16_t a_ordinal, uintptr_t a_function) noexcept;
	uintptr_t DetourIATDelayed(const char* a_importModule, const char* a_functionName, uintptr_t a_function) noexcept;
	uintptr_t DetourIATDelayed(uintptr_t a_targetModule, const char* a_importModule, const char* a_functionName, uintptr_t a_function) noexcept;

	[[nodiscard]] bool Validate(uintptr_t a_target, const std::initializer_list<uint8_t>& a_expected) noexcept;
	[[nodiscard]] bool ValidateUniqueSignature(uintptr_t a_target, std::span<const uint8_t> a_signature) noexcept;

	[[nodiscard]] __forceinline bool Validate(const REL::Relocation<>& a_target,
		const std::initializer_list<uint8_t>& a_expected) noexcept
	{
		return Validate(a_target.address(), a_expected);
	}

	// For a site whose bytes differ between OG and NG/AE.
	[[nodiscard]] __forceinline bool Validate(uintptr_t a_target, const std::initializer_list<uint8_t>& a_expectedOG,
		const std::initializer_list<uint8_t>& a_expectedNext) noexcept
	{
		return Validate(a_target, IsRuntimeOG() ? a_expectedOG : a_expectedNext);
	}

	struct ExpectedBytes
	{
		uintptr_t target;
		std::initializer_list<uint8_t> bytes;
	};

	// For patches that write several sites and must apply all or none.
	[[nodiscard]] bool ValidateAll(std::initializer_list<ExpectedBytes> a_sites) noexcept;

	uintptr_t TryDetourJump(uintptr_t a_target, uintptr_t a_function,
		const std::initializer_list<uint8_t>& a_expected) noexcept;
	uintptr_t TryDetourCall(uintptr_t a_target, uintptr_t a_function,
		const std::initializer_list<uint8_t>& a_expected) noexcept;

	// Resolves the rel32, which differs per build, to prove the call target.
	[[nodiscard]] bool IsCallTo(uintptr_t a_site, uintptr_t a_callee) noexcept;
	[[nodiscard]] bool IsJumpTo(uintptr_t a_site, uintptr_t a_callee) noexcept;

	// Resolves the rip-relative rel32 at a_field to its absolute target.
	[[nodiscard]] inline uintptr_t ResolveRip(uintptr_t a_field) noexcept
	{
		return a_field + sizeof(int32_t) + *reinterpret_cast<const int32_t*>(a_field);
	}

	// Redirects a class member virtual function (__thiscall) to another
	template<typename T>
	[[nodiscard]] inline static uintptr_t DetourClassVTable(uintptr_t a_target, T a_function, uint32_t a_index) noexcept
	{
		return DetourVTable(a_target, *(uintptr_t*)&a_function, a_index);
	}

	// thread-safe template versions of FastCall()

	template<typename TR>
	__forceinline TR FastCall(size_t a_reloff) noexcept
	{
		return ((TR(__fastcall*)())(a_reloff))();
	}

	template<typename TR, typename T1>
	__forceinline TR FastCall(size_t a_reloff, T1 a1) noexcept
	{
		return ((TR(__fastcall*)(T1))(a_reloff))(a1);
	}

	template<typename TR, typename T1, typename T2>
	__forceinline TR FastCall(size_t a_reloff, T1 a1, T2 a2) noexcept
	{
		return ((TR(__fastcall*)(T1, T2))(a_reloff))(a1, a2);
	}

	template<typename TR, typename T1, typename T2, typename T3>
	__forceinline TR FastCall(size_t a_reloff, T1 a1, T2 a2, T3 a3) noexcept
	{
		return ((TR(__fastcall*)(T1, T2, T3))(a_reloff))(a1, a2, a3);
	}

	template<typename TR, typename T1, typename T2, typename T3, typename T4>
	__forceinline TR FastCall(size_t a_reloff, T1 a1, T2 a2, T3 a3, T4 a4) noexcept
	{
		return ((TR(__fastcall*)(T1, T2, T3, T4))(a_reloff))(a1, a2, a3, a4);
	}

	template<typename TR, typename T1, typename T2, typename T3, typename T4, typename T5>
	__forceinline TR FastCall(size_t a_reloff, T1 a1, T2 a2, T3 a3, T4 a4, T5 a5) noexcept
	{
		return ((TR(__fastcall*)(T1, T2, T3, T4, T5))(a_reloff))(a1, a2, a3, a4, a5);
	}

	template<typename TR, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6>
	__forceinline TR FastCall(size_t a_reloff, T1 a1, T2 a2, T3 a3, T4 a4, T5 a5, T6 a6) noexcept
	{
		return ((TR(__fastcall*)(T1, T2, T3, T4, T5, T6))(a_reloff))(a1, a2, a3, a4, a5, a6);
	}

	template<typename TR, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7>
	__forceinline TR FastCall(size_t a_reloff, T1 a1, T2 a2, T3 a3, T4 a4, T5 a5, T6 a6, T7 a7) noexcept
	{
		return ((TR(__fastcall*)(T1, T2, T3, T4, T5, T6, T7))(a_reloff))(a1, a2, a3, a4, a5, a6, a7);
	}

	template<typename TR, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8>
	__forceinline TR FastCall(size_t a_reloff, T1 a1, T2 a2, T3 a3, T4 a4, T5 a5, T6 a6, T7 a7, T8 a8) noexcept
	{
		return ((TR(__fastcall*)(T1, T2, T3, T4, T5, T6, T7, T8))(a_reloff))(a1, a2, a3, a4, a5, a6, a7, a8);
	}

	// thread-safe template versions of ThisVirtualCall()

	template<typename TR>
	__forceinline TR ThisVirtualCall(size_t a_reloff, const void* a_this) {
		return (*(TR(__fastcall**)(const void*))(*(__int64*)a_this + a_reloff))(a_this);
	}

	template<typename TR, typename T1>
	__forceinline TR ThisVirtualCall(size_t a_reloff, const void* a_this, T1 a1) {
		return (*(TR(__fastcall**)(const void*, T1))(*(__int64*)a_this + a_reloff))(a_this, a1);
	}

	template<typename TR, typename T1, typename T2>
	__forceinline TR ThisVirtualCall(size_t a_reloff, const void* a_this, T1 a1, T2 a2) {
		return (*(TR(__fastcall**)(const void*, T1, T2))(*(__int64*)a_this + a_reloff))(a_this, a1, a2);
	}

	template<typename TR, typename T1, typename T2, typename T3>
	__forceinline TR ThisVirtualCall(size_t a_reloff, const void* a_this, T1 a1, T2 a2, T3 a3) {
		return (*(TR(__fastcall**)(const void*, T1, T2, T3))(*(__int64*)a_this + a_reloff))(a_this, a1, a2, a3);
	}

	template<typename TR, typename T1, typename T2, typename T3, typename T4>
	__forceinline TR ThisVirtualCall(size_t a_reloff, const void* a_this, T1 a1, T2 a2, T3 a3, T4 a4) {
		return (*(TR(__fastcall**)(const void*, T1, T2, T3, T4))(*(__int64*)a_this + a_reloff))(a_this, a1, a2, a3, a4);
	}

	template<typename TR, typename T1, typename T2, typename T3, typename T4, typename T5>
	__forceinline TR ThisVirtualCall(size_t a_reloff, const void* a_this, T1 a1, T2 a2, T3 a3, T4 a4, T5 a5) {
		return (*(TR(__fastcall**)(const void*, T1, T2, T3, T4, T5))(*(__int64*)a_this + a_reloff))(a_this, a1, a2, a3, a4, a5);
	}
}

namespace Addictol
{
	using namespace std::literals;

	class ITimer
	{
		ITimer(const ITimer&) = delete;
		ITimer(ITimer&&) = delete;
		ITimer& operator=(const ITimer&) = delete;
		ITimer& operator=(ITimer&&) = delete;
	public:
		ITimer() noexcept = default;

		[[nodiscard]] virtual double Now() const noexcept = 0;
	};

	class QpcTimer :
		public ITimer
	{
		uint64_t freq{ 0 };

		QpcTimer(const QpcTimer&) = delete;
		QpcTimer(QpcTimer&&) = delete;
		QpcTimer& operator=(const QpcTimer&) = delete;
		QpcTimer& operator=(QpcTimer&&) = delete;
	public:
		QpcTimer() noexcept;

		[[nodiscard]] virtual double Now() const noexcept override;
	};

	class StdTimer :
		public ITimer
	{
		StdTimer(const StdTimer&) = delete;
		StdTimer(StdTimer&&) = delete;
		StdTimer& operator=(const StdTimer&) = delete;
		StdTimer& operator=(StdTimer&&) = delete;
	public:
		StdTimer() noexcept = default;
		[[nodiscard]] virtual double Now() const noexcept override;
	};

	extern StdTimer globalStdTimer;
	extern QpcTimer globalQpcTimer;

	// Lets the first reports of a repeating event through, then mutes the rest.
	class LogLimiter
	{
	public:
		constexpr LogLimiter(uint32_t a_limit, std::string_view a_mutedNotice) noexcept :
			m_limit(a_limit), m_mutedNotice(a_mutedNotice)
		{}

		// The report's 1-based number while it should be logged, otherwise 0.
		[[nodiscard]] uint32_t Take() noexcept;

	private:
		std::atomic_uint32_t m_count{ 0 };
		uint32_t m_limit;
		std::string_view m_mutedNotice;
	};

	[[nodiscard]] uint32_t Extend16(uint32_t a_in) noexcept;
	[[nodiscard]] uint32_t Extend8(uint32_t a_in) noexcept;
	[[nodiscard]] uint16_t Swap16(uint16_t a_in) noexcept;
	[[nodiscard]] uint32_t Swap32(uint32_t a_in) noexcept;
	[[nodiscard]] uint64_t Swap64(uint64_t a_in) noexcept;
	void SwapFloat(float* a_in) noexcept;
	void SwapDouble(double* in) noexcept;
	[[nodiscard]] bool IsBigEndian() noexcept;
	[[nodiscard]] bool IsLittleEndian() noexcept;
	std::string& Trim(std::string& String) noexcept;

	bool WriteINISettingInt(const wchar_t* a_INIFile, const wchar_t* a_optionName, long a_value) noexcept;
	bool WriteINISettingFloat(const wchar_t* a_INIFile, const wchar_t* a_optionName, float a_value) noexcept;
	bool WriteINISettingString(const wchar_t* a_INIFile, const wchar_t* a_optionName, const wchar_t* a_value) noexcept;

	[[nodiscard]] std::string WideToSysChar(const std::wstring& s) noexcept;
	[[nodiscard]] std::wstring SysCharToWide(const std::string& s) noexcept;

	[[nodiscard]] const char* GetSaveFolderName() noexcept;
	[[nodiscard]] bool UserUseWine() noexcept;
	[[nodiscard]] bool IsWineBuiltinDLL(const char* moduleName) noexcept;
	[[nodiscard]] bool IsWineFakeDLL(const char* moduleName) noexcept;
	[[nodiscard]] bool IsModDLLPresent(const char* moduleName) noexcept;

	// A code address as module plus offset, so logged locations survive ASLR.
	struct CodeLocation
	{
		char module[260]{ "unknown" };
		uintptr_t offset{ 0 };
	};

	[[nodiscard]] CodeLocation LocateCode(const void* a_address) noexcept;

	template <class T>
	void emplace_vtable(T* a_ptr)
	{
		reinterpret_cast<std::uintptr_t*>(a_ptr)[0] = T::VTABLE[0].address();
	}
}
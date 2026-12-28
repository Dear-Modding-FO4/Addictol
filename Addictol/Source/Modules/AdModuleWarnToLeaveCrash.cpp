// Thanks to Yuof for finding this bug in Skyrim: https://github.com/Yuof/CrashFixCompendium
#include <Modules/AdModuleWarnToLeaveCrash.h>
#include <Core/AdUtils.h>

namespace Addictol
{
	namespace warnToLeaveCrashDetail
	{
		using SetIndexMode_t = void(void*, void*);
		using PresizeAndNull_t = void(void*, uint32_t);

		inline constexpr size_t kParamsOffset = 0x08;
		inline constexpr size_t kGetParamCount = 0x88;  // vfunc

		static SetIndexMode_t* s_setIndexMode = nullptr;
		static PresizeAndNull_t* s_presizeAndNull = nullptr;

		// Two builders skip the presize, so unmapped parameters read stray memory.
		static void HKSetIndexMode(void* a_params, void* a_packageData) noexcept
		{
			s_setIndexMode(a_params, a_packageData);

			const auto* const procedure = static_cast<std::byte*>(a_params) - kParamsOffset;
			s_presizeAndNull(a_params, RELEX::ThisVirtualCall<uint32_t>(kGetParamCount, procedure));
		}
	}

	ModuleWarnToLeaveCrash::ModuleWarnToLeaveCrash() :
		Module("Warn To Leave Crash", &bFixesWarnToLeaveCrash)
	{}

	bool ModuleWarnToLeaveCrash::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace warnToLeaveCrashDetail;

		// SetIndexMode is the last call before the mapping starts.
		const auto pursue = REL::Relocation<uintptr_t>{ RE::ID::TESCustomPackageData::BuildWarnToLeaveProcedureTree,
			REL::Offset{ 0x10B, 0x77 } }.address();
		const auto travel = REL::Relocation<uintptr_t>{ RE::ID::TESCustomPackageData::BuildWaitForDialogueProcedureTree,
			REL::Offset{ 0x2B5, 0x112 } }.address();
		const auto setIndexMode = RE::ID::BGSProcedureBase::ParameterArray::SetIndexMode.address();

		if (!RELEX::IsCallTo(pursue, setIndexMode) || !RELEX::Validate(pursue - 4, { 0x48, 0x8D, 0x4F, 0x08 }) ||  // lea rcx, [rdi+8]
			!RELEX::IsCallTo(travel, setIndexMode) || !RELEX::Validate(travel - 4, { 0x49, 0x8D, 0x4E, 0x08 }))    // lea rcx, [r14+8]
			return SkipMismatch("the package tree builders"sv);

		s_setIndexMode = reinterpret_cast<SetIndexMode_t*>(setIndexMode);
		s_presizeAndNull = reinterpret_cast<PresizeAndNull_t*>(RE::ID::BGSProcedureBase::ParameterArray::PresizeAndNull.address());

		const auto hook = reinterpret_cast<uintptr_t>(&HKSetIndexMode);
		return RELEX::DetourCall(pursue, hook) && RELEX::DetourCall(travel, hook);
	}
}

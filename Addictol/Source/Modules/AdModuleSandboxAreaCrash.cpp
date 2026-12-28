// Thanks to Yuof for finding this bug in Skyrim: https://github.com/Yuof/CrashFixCompendium
#include <Modules/AdModuleSandboxAreaCrash.h>
#include <Core/AdUtils.h>

#include <RE/H/HighProcessData.h>

namespace Addictol
{
	namespace sandboxAreaCrashDetail
	{
		// First members of the engine's BGSProcessContext.
		struct ProcessContext
		{
			RE::Actor** actor;
			std::byte* execState;
		};

		using InitExecState_t = void(void*, ProcessContext*);

		inline constexpr size_t kAreaOffset = 0x40;
		inline constexpr uint32_t kInitExecState = 9;  // vfunc

		static InitExecState_t* s_initExecState = nullptr;

		// The exec state owns the area and replaces it here once it turns invalid.
		static void HKInitExecState(void* a_procedure, ProcessContext* a_context) noexcept
		{
			const auto& area = *reinterpret_cast<RE::IAIWorldLocation**>(a_context->execState + kAreaOffset);
			const auto* const oldArea = area;

			s_initExecState(a_procedure, a_context);

			auto* const process = (*a_context->actor)->currentProcess;
			if (oldArea && process && process->high && process->high->sandBoxLocation == oldArea)
				process->high->sandBoxLocation = area;
		}
	}

	ModuleSandboxAreaCrash::ModuleSandboxAreaCrash() :
		Module("Sandbox Area Crash", &bFixesSandboxAreaCrash)
	{}

	bool ModuleSandboxAreaCrash::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace sandboxAreaCrashDetail;

		const auto vtable = RE::VTABLE::BGSProcedureSandbox[0].address();
		const auto initExecState = RE::ID::BGSProcedureSandbox::InitExecState.address();

		if (reinterpret_cast<const uintptr_t*>(vtable)[kInitExecState] != initExecState ||
			!RELEX::Validate(initExecState + 0x0C, { 0x48, 0x8B, 0x7A, 0x08 }) ||  // mov rdi, [rdx+8]
			!RELEX::Validate(initExecState + 0x36, { 0x4C, 0x8D, 0x4F, 0x40 }))    // lea r9, [rdi+40h]
			return SkipMismatch("the sandbox exec state setup"sv);

		s_initExecState = reinterpret_cast<InitExecState_t*>(initExecState);
		return RELEX::DetourVTable(vtable, reinterpret_cast<uintptr_t>(&HKInitExecState), kInitExecState) != 0;
	}
}

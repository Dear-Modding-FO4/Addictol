#include <Modules/AdModuleMaxPapyrusOps.h>
#include <Core/AdUtils.h>

#include <RE/B/BSScript_Internal_IVMSaveLoadInterface.h>
#include <RE/B/BSScript_SimpleAllocMemoryPagePolicy.h>
#include <RE/G/GameScript.h>
#include <RE/S/Script.h>

#include <Core/AdXbyak.h>

namespace Addictol
{
	class hkGetLargestAvailablePage :
		public REX::Singleton<hkGetLargestAvailablePage>
	{
	public:
		static void Install()
		{
			static REL::Relocation target{ RE::BSScript::SimpleAllocMemoryPagePolicy::VTABLE[0] };
			_GetLargestAvailablePage = target.write_vfunc(0x04, GetLargestAvailablePage);
		}

	private:
		static RE::BSScript::SimpleAllocMemoryPagePolicy::AllocationStatus GetLargestAvailablePage(RE::BSScript::SimpleAllocMemoryPagePolicy* a_this, RE::BSTSmartPointer<RE::BSScript::MemoryPage, RE::BSTSmartPointerAutoPtr>& a_newPage)
		{
			const RE::BSAutoLock lock{ a_this->dataLock };

			// uint32 subtraction wraps once usage passes the cap, handing out a page instead of OOM.
			const bool overCommitted = a_this->currentMemorySize > a_this->maxAllocatedMemory;
			const auto currentMemorySize = a_this->currentMemorySize;
			if (overCommitted)
			{
				a_this->currentMemorySize = a_this->maxAllocatedMemory;
			}

			auto result = _GetLargestAvailablePage(a_this, a_newPage);
			if (overCommitted)
			{
				a_this->currentMemorySize = currentMemorySize;
			}

			return result;
		}

		inline static REL::Relocation<decltype(&GetLargestAvailablePage)> _GetLargestAvailablePage;
	};

	class hkEndSaveLoad :
		public REX::Singleton<hkEndSaveLoad>
	{
	public:
		static void Install()
		{
			auto& trampoline = REL::GetTrampoline();

			if (RELEX::IsRuntimeOG())
			{
				trampoline.write_call<5>(REL::Relocation{ RE::ID::BGSSaveLoadManager::EndSaveGame, REL::Offset{ 0x05A } }.address(), EndSaveLoad);
				trampoline.write_call<5>(REL::Relocation{ RE::ID::BGSSaveLoadManager::EndLoadGame, REL::Offset{ 0x5CF } }.address(), EndSaveLoad);
				trampoline.write_call<5>(REL::Relocation{ RE::ID::Main::PerformGameReset, REL::Offset{ 0x32F } }.address(), EndSaveLoad);
				trampoline.write_call<5>(REL::Relocation{ RE::ID::GameScript::GameVM::ReloadScripts, REL::Offset{ 0x478 } }.address(), EndSaveLoad);
			}
			else
			{
				trampoline.write_call<5>(REL::Relocation{ RE::ID::BGSSaveLoadManager::EndSaveGame, REL::Offset{ 0x0, 0x030, 0x030 } }.address(), EndSaveLoad);
				trampoline.write_call<5>(REL::Relocation{ RE::ID::BGSSaveLoadManager::EndLoadGame, REL::Offset{ 0x0, 0x69E, 0x6A3 } }.address(), EndSaveLoad);
				trampoline.write_call<5>(REL::Relocation{ RE::ID::Main::PerformGameReset, REL::Offset{ 0x0, 0x30B, 0x310 } }.address(), EndSaveLoad);
			}
		}

	private:
		static void EndSaveLoad(RE::GameVM* a_this)
		{
			if (a_this->saveLoadInterface)
			{
				a_this->saveLoadInterface->CleanupLoad();
				a_this->saveLoadInterface->CleanupSave();
			}

			a_this->RegisterForAllGameEvents();

			a_this->GetRuntimeData().saveLoad = false;

			a_this->handlePolicy.DropSaveLoadRemapData();
			a_this->objectBindPolicy.EndSaveLoad();
			a_this->handlePolicy.UpdatePersistence();

			if (RE::Script::GetProcessScripts())
			{
				auto& data = a_this->GetRuntimeData();
				const RE::BSAutoLock lock{ data.freezeLock };
				data.frozen = false;
			}
		}
	};

	class hkLock :
		public REX::Singleton<hkLock>
	{
	public:
		static void Install()
		{
			auto& trampoline = REL::GetTrampoline();

			// Unnecessary on OG
			if (!RELEX::IsRuntimeOG())
			{
				trampoline.write_call<5>(REL::Relocation{ RE::ID::GameScript::GameVM::ReloadScripts, REL::Offset{ 0x797 } }.address(), Lock);
				static REL::Relocation target{ RE::ID::GameScript::GameVM::ReloadScripts, static_cast<std::ptrdiff_t>(REL::Offset{ 0x79C }.offset()) };
				target.write_fill(REL::NOP, 0x08);
			}
		}

	private:
		static void Lock(void*, void*)
		{
			auto GameVM = RE::GameVM::GetSingleton();
			if (!GameVM)
				return;

			if (RE::Script::GetProcessScripts())
			{
				auto& data = GameVM->GetRuntimeData();
				data.freezeLock.lock();
				data.frozen = false;
			}
		}
	};

	class hkFreeze :
		public REX::Singleton<hkFreeze>
	{
	public:
		static void Install()
		{
			auto& trampoline = REL::GetTrampoline();

			if (RELEX::IsRuntimeOG())
			{
				_Freeze = trampoline.write_call<5>(REL::Relocation{ RE::ID::GameScript::GameVM::DumpPersistenceInformationToLog, REL::Offset{ 0x370 } }.address(), Freeze);
			}
			else
			{
				_Freeze = trampoline.write_call<5>(REL::Relocation{ RE::ID::GameScript::GameVM::DumpRunningStacksToLog, REL::Offset{ 0x119 } }.address(), Freeze);
				trampoline.write_call<5>(REL::Relocation{ RE::ID::GameScript::GameVM::DumpPersistenceInformationToLog, REL::Offset{ 0x370 } }.address(), Freeze);
				trampoline.write_call<5>(REL::Relocation{ RE::ID::GameScript::GameVM::HandleOverflows, REL::Offset{ 0x382 } }.address(), Freeze);
			}
		}

	private:
		static void Freeze(RE::GameVM* a_this, bool a_freeze)
		{
			if (RE::Script::GetProcessScripts())
			{
				return _Freeze(a_this, a_freeze);
			}
		}

		inline static REL::Relocation<decltype(&Freeze)> _Freeze;
	};

	class hkMaxPapyrusOpsPerFrame
	{
	public:
		static void Install()
		{
			// Needs some OG changes
			struct PapyrusOpsPerFrame : RELEX::Stub
			{
				PapyrusOpsPerFrame(std::uintptr_t a_begin, std::uintptr_t a_end)
				{
					if (RELEX::IsRuntimeOG())
					{
						inc(r14d);
						cmp(r14d, MaxOpsPerFrame);
					}
					else
					{
						inc(r12d);
						mov(r8d, 0x1570);
						cmp(r12d, MaxOpsPerFrame);
					}
					jb("Loop");
					mov(rcx, a_end);
					jmp(rcx);
					L("Loop");
					mov(rcx, a_begin);
					jmp(rcx);
				}
			};

			static REL::Relocation target{ RE::ID::BSScript_Internal_CodeTasklet::Process, static_cast<std::ptrdiff_t>(REL::Offset{ 0x4F0, 0xA64 }.offset()) };
			static REL::Relocation loopin{ RE::ID::BSScript_Internal_CodeTasklet::Process, static_cast<std::ptrdiff_t>(REL::Offset{ 0x0A0 }.offset()) };
			static REL::Relocation loopex{ RE::ID::BSScript_Internal_CodeTasklet::Process, static_cast<std::ptrdiff_t>(REL::Offset{ 0x4FD, 0xA77 }.offset()) };

			auto code = PapyrusOpsPerFrame(loopin.address(), loopex.address());
			target.write_fill(REL::NOP, loopex.address() - target.address());

			auto& trampoline = REL::GetTrampoline();
			auto result = trampoline.allocate(code);
			target.write_jmp<5>(result);
		}

		template <typename T>
		static void Update(T a_value)
		{
			MaxOpsPerFrame = static_cast<std::int32_t>(a_value);
		}

	private:
		inline static std::int32_t MaxOpsPerFrame{ 100 };
	};

	namespace maxPapyrusOpsDetail
	{
		[[nodiscard]] static bool SitesMatch() noexcept
		{
			const auto isCall = [](const REL::VariantID& a_function, const REL::Offset& a_offset, const REL::VariantID& a_callee) {
				return RELEX::IsCallTo(REL::Relocation{ a_function, a_offset }.address(), a_callee.address());
			};
			namespace GameVM = RE::ID::GameScript::GameVM;

			const auto ops = REL::Relocation{ RE::ID::BSScript_Internal_CodeTasklet::Process, REL::Offset{ 0x4F0, 0xA64 } }.address();
			if (!isCall(RE::ID::BGSSaveLoadManager::EndSaveGame, REL::Offset{ 0x5A, 0x30 }, GameVM::EndSaveLoad) ||
				!isCall(RE::ID::BGSSaveLoadManager::EndLoadGame, REL::Offset{ 0x5CF, 0x69E, 0x6A3 }, GameVM::EndSaveLoad) ||
				!isCall(RE::ID::Main::PerformGameReset, REL::Offset{ 0x32F, 0x30B, 0x310 }, GameVM::EndSaveLoad) ||
				!isCall(GameVM::DumpPersistenceInformationToLog, REL::Offset{ 0x370 }, GameVM::Freeze))
				return false;

			if (RELEX::IsRuntimeOG())
				return isCall(GameVM::ReloadScripts, REL::Offset{ 0x478 }, GameVM::EndSaveLoad) &&
					RELEX::Validate(ops, { 0x41, 0xFF, 0xC6, 0x41, 0x83, 0xFE, 0x64, 0x0F, 0x82 });  // inc r14d; cmp r14d, 100; jb

			return isCall(GameVM::ReloadScripts, REL::Offset{ 0x797 }, RE::ID::BSSpinLock::lock) &&
				isCall(GameVM::DumpRunningStacksToLog, REL::Offset{ 0x119 }, GameVM::Freeze) &&
				isCall(GameVM::HandleOverflows, REL::Offset{ 0x382 }, GameVM::Freeze) &&
				RELEX::ValidateAll({
					{ GameVM::ReloadScripts.address() + 0x79C, { 0x41, 0xC6, 0x86 } },  // mov byte ptr [r14+frozen], 0
					{ ops, { 0x41, 0xFF, 0xC4, 0x41, 0xB8, 0x70, 0x15, 0x00, 0x00, 0x41, 0x83, 0xFC, 0x64, 0x0F, 0x82 } } });  // inc r12d; cmp r12d, 100; jb
		}
	}

	ModuleMaxPapyrusOps::ModuleMaxPapyrusOps() :
		Module("MaxPapyrusOps", &bFixesBakaMaxPapyrusOps)
	{}

	bool ModuleMaxPapyrusOps::DoQuery() const noexcept
	{
		if (IsModDLLPresent("BakaMaxPapyrusOps.dll"))
		{
			Skip("standalone 'BakaMaxPapyrusOps.dll' is installed"sv);
			return false;
		}

		return true;
	}

	bool ModuleMaxPapyrusOps::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		if (a_msg && a_msg->type == F4SE::MessagingInterface::kPostLoad)
		{
			if (!maxPapyrusOpsDetail::SitesMatch())
				return SkipMismatch("the script engine"sv);

			// FixScriptPageAllocation
			hkGetLargestAvailablePage::Install();

			// FixToggleScriptsCommand
			hkEndSaveLoad::Install();
			hkLock::Install();
			hkFreeze::Install();

			// MaxPapyrusOps
			if (nAdditionalMaxPapyrusOpsPerFrame.GetValue() > 100)
			{
				hkMaxPapyrusOpsPerFrame::Update(nAdditionalMaxPapyrusOpsPerFrame.GetValue());
				hkMaxPapyrusOpsPerFrame::Install();
			}
		}

		return true;
	}
}
#include <Modules/AdModuleCellInit.h>
#include <Core/AdUtils.h>

#include <RE/E/ExtraLocation.h>
#include "RE/T/TESFormUtil.h"

#include <Core/AdXbyak.h>

namespace Addictol
{
	namespace cellInitDetail
	{
		[[nodiscard]] inline static RE::BGSLocation* GetLocation(const RE::TESObjectCELL* a_cell) noexcept
		{
			const auto xLoc =
				a_cell && a_cell->extraList ?
				a_cell->extraList->GetByType<RE::ExtraLocation>() :
				nullptr;
			auto loc = xLoc ? xLoc->location : nullptr;

			if (loc && a_cell && !a_cell->IsInitialized())
			{
				auto id = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(a_cell));
				const auto file = a_cell->GetFile();
				RE::TESForm::AddCompileIndex(id, file);
				loc = RE::TESForm::GetFormByID<RE::BGSLocation>(id);
			}

			return loc;
		}

		struct Patch : RELEX::Stub
		{
			explicit Patch(std::uintptr_t a_target)
			{
				mov(rcx, rbx);  // rbx == TESObjectCELL*
				mov(rdx, a_target);
				jmp(rdx);
			}
		};
	}

	ModuleCellInit::ModuleCellInit() :
		Module("Cell Init", &bFixesCellInit)
	{}

	bool ModuleCellInit::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		REL::Relocation Target{ RE::ID::TESObjectCELL::GetLocation, REL::Offset(0x3E) };

		if (!RELEX::Validate(Target.address() - 4, { 0x48, 0x8B, 0x4B, 0x48 }) ||  // mov rcx, [rbx+48h]
			!RELEX::IsCallTo(Target.address(), RE::ID::ExtraDataList::GetLocation.address()))
			return SkipMismatch("the cell location lookup"sv);

		cellInitDetail::Patch p{ reinterpret_cast<std::uintptr_t>(cellInitDetail::GetLocation) };
		p.ready();

		auto& trampoline = REL::GetTrampoline();
		trampoline.write_call<5>(Target.address(), trampoline.allocate(p));

		return true;
	}
}
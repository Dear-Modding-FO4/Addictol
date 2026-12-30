#pragma once

#include <Core/AdUtils.h>

#include <RE/B/BSTSmartPointer.h>
#include <RE/E/ExtraDataList.h>
#include <RE/T/TESForm.h>
#include <RE/T/TESFormUtil.h>

namespace Addictol
{
	// Until the owner initializes, the extra data pointer is a raw form ID.
	template<class Owner, class T>
	struct ExtraFormGetter
	{
		static T* thunk(const RE::BSTSmartPointer<RE::ExtraDataList>& a_list) noexcept
		{
			const auto& owner = *REX::ADJUST_POINTER<Owner>(&a_list, -static_cast<ptrdiff_t>(offsetof(Owner, extraList)));
			auto form = a_list ? func(*a_list) : nullptr;

			const auto raw = reinterpret_cast<uintptr_t>(form);
			if (!owner.IsInitialized() && raw && (raw >> 32) == 0)
			{
				auto id = static_cast<uint32_t>(raw);
				RE::TESForm::AddCompileIndex(id, owner.GetFile());
				form = RE::TESForm::GetFormByID<T>(id);
			}

			return form;
		}

		// a_mov loads extraList for the getter call at a_call.
		static void Install(uintptr_t a_mov, uintptr_t a_call) noexcept
		{
			RELEX::WriteSafe(a_mov + 1, { 0x8D }); // mov -> lea
			func = REL::GetTrampoline().write_call<5>(a_call, thunk);
		}

		static inline REL::Relocation<T* (const RE::ExtraDataList&)> func;
	};
}

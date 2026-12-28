#include <Modules/AdModuleManyItemsFix.h>
#include <Core/AdUtils.h>
#include <Core/AdAssert.h>

#include <RE/T/TESObjectREFR.h>
#include <RE/E/ExtraDataList.h>
#include <RE/N/NiPoint3.h>
#include <RE/M/MemoryManager.h>

namespace Addictol
{
	using TDropItemIntoWorld = uint32_t* (*)(RE::TESObjectREFR*, uint32_t*, RE::TESBoundObject*, int32_t, RE::TESObjectREFR*,
		RE::NiPoint3*, RE::NiPoint3*, RE::ExtraDataList*);
	using TExtraDataList__Ctor = void (*)(RE::ExtraDataList*);
	using TExtraDataList__CopyExtraList = void (*)(RE::ExtraDataList*, RE::ExtraDataList*);
	using TExtraDataList__SetCount = void (*)(RE::ExtraDataList*, int16_t);

	TDropItemIntoWorld DropItemIntoWorld_orig = nullptr;
	TExtraDataList__Ctor ExtraDataList__Ctor = nullptr;
	TExtraDataList__CopyExtraList ExtraDataList__CopyExtraList_orig = nullptr;
	TExtraDataList__SetCount ExtraDataList__SetCount_orig = nullptr;

	namespace detail
	{
		static uint32_t* HookDropItemIntoWorld(RE::TESObjectREFR* a_refr, uint32_t* a_handle, RE::TESBoundObject* a_item,
			int32_t a_count, RE::TESObjectREFR* a_container, RE::NiPoint3* a_pa, RE::NiPoint3* a_pb, RE::ExtraDataList* a_extra) noexcept
		{
			while (a_count >= 0x8000)
			{
				a_count -= 0x7FFF;

				auto& memMgr = RE::MemoryManager::GetSingleton();
				auto extraList = (RE::ExtraDataList*)memMgr.Allocate(sizeof(RE::ExtraDataList), 16, true);
				if (!extraList)
					break;

				ExtraDataList__Ctor(extraList);
				ExtraDataList__CopyExtraList_orig(a_extra, extraList);
				ExtraDataList__SetCount_orig(extraList, 0x7FFF);
				DropItemIntoWorld_orig(a_refr, a_handle, a_item, 0x7FFF, a_container, a_pa, a_pb, extraList);
			}

			ExtraDataList__SetCount_orig(a_extra, a_count);
			DropItemIntoWorld_orig(a_refr, a_handle, a_item, a_count, a_container, a_pa, a_pb, a_extra);

			return a_handle;
		}
	}

	ModuleManyItemsFix::ModuleManyItemsFix() :
		Module("Many Items", &bFixesManyItems)
	{}

	bool ModuleManyItemsFix::DoQuery() const noexcept
	{
		if (IsModDLLPresent("AddFFFFFix.dll"))
		{
			Skip("standalone 'AddFFFFFix.dll' is installed"sv);
			return false;
		}

		if (IsModDLLPresent("Drop7FFFPatch.dll"))
		{
			Skip("standalone 'Drop7FFFPatch.dll' is installed"sv);
			return false;
		}

		return true;
	}

	bool ModuleManyItemsFix::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		*(uintptr_t*)&DropItemIntoWorld_orig = RE::ID::TESObjectREFR::DropItemIntoWorld.address();
		*(uintptr_t*)&ExtraDataList__Ctor = RE::ID::ExtraDataList::Ctor.address();
		*(uintptr_t*)&ExtraDataList__CopyExtraList_orig = RE::ID::ExtraDataList::CopyList.address();
		*(uintptr_t*)&ExtraDataList__SetCount_orig = RE::ID::ExtraDataList::SetCount.address();

		const auto drop = REL::Relocation{ RE::ID::TESObjectREFR::RemoveItem, REL::Offset{ 0x3BB, 0x541 } }.get();
		const auto add = REL::Relocation{ RE::ID::TESObjectREFR::AddInventoryItem, REL::Offset{ 0x43E, 0x531 } }.get();
		const bool addMatches = RELEX::Validate(add,
			{ 0x44, 0x0F, 0xB7, 0x44, 0x24, 0x74 },   // movzx r8d, word ptr [rsp+74h]
			{ 0x44, 0x0F, 0xB7, 0x44, 0x24, 0x70 });  // movzx r8d, word ptr [rsp+70h]
		if (!addMatches || !RELEX::IsCallTo(drop, RE::ID::TESObjectREFR::DropItemIntoWorld.address()))
			return SkipMismatch("the inventory functions"sv);

		// Drop many items fix
		RELEX::DetourCall(drop,
			(uintptr_t)&detail::HookDropItemIntoWorld);

		// Many items fix to container
		if (!RELEX::IsRuntimeOG())
			RELEX::WriteSafe(add, { 0x44, 0x8B, 0x44, 0x24, 0x70, 0x90 });
		else
			RELEX::WriteSafe(add, { 0x44, 0x8B, 0x44, 0x24, 0x74, 0x90 });

		return true;
	}
}
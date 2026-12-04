#include <Modules/AdModulePipBoyInventory.h>
#include <Core/AdUtils.h>

#include <RE/P/PipboyInventoryMenu.h>
#include <RE/P/PipboyObject.h>
#include <RE/P/PipboyPrimitiveValue.h>
#include <Scaleform/G/GFx_Movie.h>

// Rebuilds each reused entry the vanilla way and logs any member that differs.
#define AD_SELFCHECK_PIPBOYINVENTORY 0

namespace Addictol
{
	namespace pipBoyInventoryDetail
	{
		// UpdateData's per-item callback captures, in capture order
		struct AddItemClosure
		{
			Scaleform::GFx::Movie** movie;
			Scaleform::GFx::Value*  favorites;
			uint32_t*               count;
			Scaleform::GFx::Value*  items;
		};

		using ForEachResult = RE::BSContainer::ForEachResult;
		using AddItem_t = ForEachResult (*)(AddItemClosure*, RE::PipboyObject*);
		using UpdateData_t = void (*)(RE::PipboyInventoryMenu*);
		using ProcessEvent_t = RE::BSEventNotifyControl (*)(RE::PipboyInventoryMenu*,
			const RE::PipboyValueChangedEvent&, RE::BSTEventSource<RE::PipboyValueChangedEvent>*);

		static AddItem_t      s_addItem{};
		static UpdateData_t   s_updateData{};
		static ProcessEvent_t s_processEvent{};

		// Dispatch runs on the main thread and UI jobs; held across UpdateData.
		static std::mutex                                           s_lock;
		static std::unordered_map<uint32_t, Scaleform::GFx::Value> s_previous;  // nodeID -> entry
		static bool                                                 s_reuse{};
		static bool                                                 s_valid{};

		static thread_local bool t_fromDispatch{};
		static thread_local bool t_updateRan{};

		// Favorites are cleared every call, so favorited items must be rebuilt.
		static bool IsFavorited(RE::PipboyObject* a_item) noexcept
		{
			static const RE::BSFixedString key{ "favorite" };
			const auto slot = a_item->GetMember<RE::PipboyPrimitiveValue<int32_t>*>(key);
			return slot && slot->m_value >= 0;
		}

		// Each entry carries its item's PipboyValue id as nodeID.
		static bool CapturePrevious(RE::PipboyInventoryMenu* a_menu) noexcept
		{
			Scaleform::GFx::Value items;
			if (!a_menu->dataObj || !a_menu->dataObj->GetMember("InvItems"sv, &items) || !items.IsArray())
				return false;

			const auto size = items.GetArraySize();
			s_previous.reserve(size);
			for (uint32_t i = 0; i < size; ++i)
			{
				Scaleform::GFx::Value entry;
				Scaleform::GFx::Value nodeID;
				if (items.GetElement(i, &entry) && entry.GetMember("nodeID"sv, &nodeID) && nodeID.IsUInt())
					s_previous.emplace(nodeID.GetUInt(), std::move(entry));
			}

			return !s_previous.empty();
		}

#if AD_SELFCHECK_PIPBOYINVENTORY
		static bool SameValue(const Scaleform::GFx::Value& a_lhs, const Scaleform::GFx::Value& a_rhs) noexcept
		{
			using enum Scaleform::GFx::Value::ValueType;
			if (a_lhs.GetType() != a_rhs.GetType())
				return false;

			switch (a_lhs.GetType())
			{
			case kBoolean:
				return a_lhs.GetBoolean() == a_rhs.GetBoolean();
			case kInt:
				return a_lhs.GetInt() == a_rhs.GetInt();
			case kUInt:
				return a_lhs.GetUInt() == a_rhs.GetUInt();
			case kNumber:
				return a_lhs.GetNumber() == a_rhs.GetNumber();
			case kString:
				return std::strcmp(a_lhs.GetString(), a_rhs.GetString()) == 0;
			default:
				return true;
			}
		}

		static void CheckReused(AddItemClosure* a_closure, RE::PipboyObject* a_item, const Scaleform::GFx::Value& a_reused) noexcept
		{
			Scaleform::GFx::Value items;
			Scaleform::GFx::Value favorites;
			(*a_closure->movie)->CreateArray(&items);
			(*a_closure->movie)->CreateArray(&favorites);

			uint32_t        count = 0;
			AddItemClosure scratch{ a_closure->movie, &favorites, &count, &items };
			s_addItem(&scratch, a_item);

			Scaleform::GFx::Value fresh;
			if (!items.GetElement(0, &fresh))
				return;

			fresh.VisitMembers([&](const char* a_name, const Scaleform::GFx::Value& a_value) {
				Scaleform::GFx::Value reused;
				if (!a_reused.GetMember(a_name, &reused) || !SameValue(reused, a_value))
					REX::WARN("PipBoyInventory: reused entry {} differs in '{}'"sv, a_item->m_id, a_name);
			});
		}
#endif

		static ForEachResult HKAddItem(AddItemClosure* a_closure, RE::PipboyObject* a_item) noexcept
		{
			if (s_reuse && !a_item->m_isDirtyGame && !IsFavorited(a_item))
			{
				const auto it = s_previous.find(a_item->m_id);
				if (it != s_previous.end() && a_closure->items->PushBack(it->second))
				{
					++*a_closure->count;
#if AD_SELFCHECK_PIPBOYINVENTORY
					CheckReused(a_closure, a_item, it->second);
#endif
					return ForEachResult::kContinue;
				}
			}

			return s_addItem(a_closure, a_item);
		}

		static void HKUpdateData(RE::PipboyInventoryMenu* a_menu) noexcept
		{
			std::scoped_lock lock{ s_lock };
			t_updateRan = true;

			// Dirty flags are only valid during a dispatch; direct calls rebuild all.
			s_reuse = t_fromDispatch && s_valid && CapturePrevious(a_menu);
			s_updateData(a_menu);

			s_previous.clear();
			s_reuse = false;
			s_valid = true;
		}

		static RE::BSEventNotifyControl HKProcessEvent(RE::PipboyInventoryMenu* a_menu,
			const RE::PipboyValueChangedEvent& a_event, RE::BSTEventSource<RE::PipboyValueChangedEvent>* a_source) noexcept
		{
			t_fromDispatch = true;
			t_updateRan = false;
			const auto result = s_processEvent(a_menu, a_event, a_source);
			t_fromDispatch = false;

			// Dirty flags are cleared after this dispatch even if UpdateData skipped.
			if (!t_updateRan)
			{
				std::scoped_lock lock{ s_lock };
				s_valid = false;
			}

			return result;
		}
	}

	ModulePipBoyInventory::ModulePipBoyInventory() :
		Module("PipBoy Inventory", &bPatchesPipBoyInventory)
	{}

	bool ModulePipBoyInventory::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace pipBoyInventoryDetail;

		REL::Relocation vtable{ RE::VTABLE::PipboyInventoryMenu[0] };
		REL::Relocation processEvent{ RE::ID::PipboySubMenu::ProcessEvent };
		REL::Relocation updateData{ RE::ID::PipboyInventoryMenu::UpdateData };
		REL::Relocation addItem{ RE::ID::PipboyInventoryMenu::UpdateDataAddItem };
		REL::Relocation callSite{ RE::ID::PipboyInventoryMenu::UpdateData, REL::Offset{ 0x188, 0x179 } };

		const auto* slots = reinterpret_cast<const uintptr_t*>(vtable.address());
		if (slots[1] != processEvent.address() || slots[2] != updateData.address())
		{
			Skip("PipboyInventoryMenu's update slots are already redirected"sv);
			return false;
		}

		if (!RELEX::IsCallTo(callSite.address(), addItem.address()))
		{
			Skip("UpdateData's per-item call is not the vanilla callback"sv);
			return false;
		}

		s_addItem = reinterpret_cast<AddItem_t>(RELEX::DetourCall(callSite.address(), reinterpret_cast<uintptr_t>(&HKAddItem)));
		s_updateData = reinterpret_cast<UpdateData_t>(RELEX::DetourVTable(vtable.address(), reinterpret_cast<uintptr_t>(&HKUpdateData), 2));
		s_processEvent = reinterpret_cast<ProcessEvent_t>(RELEX::DetourVTable(vtable.address(), reinterpret_cast<uintptr_t>(&HKProcessEvent), 1));

		return s_addItem && s_updateData && s_processEvent;
	}
}

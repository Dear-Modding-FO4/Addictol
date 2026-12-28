// Thanks to Yuof for finding this bug in Skyrim: https://github.com/Yuof/CrashFixCompendium
#include <Modules/AdModuleUnequipAllFreeze.h>
#include <Core/AdUtils.h>

#include <RE/A/Actor.h>
#include <RE/A/ActorEquipManager.h>
#include <RE/B/BGSInventoryList.h>
#include <RE/B/BGSObjectInstance.h>
#include <RE/T/TESBoundObject.h>

#include <algorithm>
#include <vector>

namespace Addictol
{
	namespace unequipAllFreezeDetail
	{
		using Stack = RE::BGSInventoryItem::Stack;
		using GetEquipSlot_t = RE::BGSEquipSlot*(const RE::BGSObjectInstance*, uint32_t);
		using WriteData_t = void(RE::BGSInventoryItem::StackDataWriteFunctor*, RE::TESBoundObject*, Stack*);

		inline constexpr uint32_t kSlotCount = 3;

		static GetEquipSlot_t* s_getEquipSlot = nullptr;
		static WriteData_t* s_writeData = nullptr;

		struct EquippedStack
		{
			RE::BSTSmartPointer<Stack> stack;
			RE::BGSObjectInstance instance;
			uint16_t flags;
		};

		static void CollectEquipped(RE::BGSInventoryList& a_inventory, RE::TESBoundObject* a_object, std::vector<EquippedStack>& a_equipped) noexcept
		{
			const RE::BSAutoReadLock lock{ a_inventory.rwLock };

			// Unequipping can remove an item, so indices do not hold.
			const auto item = std::ranges::find(a_inventory.data, a_object, &RE::BGSInventoryItem::object);
			if (item == a_inventory.data.end())
				return;

			for (auto* stack = item->stackData.get(); stack; stack = stack->nextStack.get())
			{
				if (stack->IsEquipped())
					a_equipped.emplace_back(RE::BSTSmartPointer<Stack>{ stack },
						RE::BGSObjectInstance{ a_object, stack->extra->GetInstanceData() }, stack->flags.underlying());
			}
		}

		// Removing Syringer ammo waits forever while this thread holds the read lock.
		static void HKUnequipAll(RE::Actor* a_actor) noexcept
		{
			auto* const inventory = a_actor->inventoryList;
			if (!inventory)
				return;

			std::vector<RE::TESBoundObject*> objects;
			{
				const RE::BSAutoReadLock lock{ inventory->rwLock };
				objects.reserve(inventory->data.size());
				for (const auto& item : inventory->data)
					objects.push_back(item.object);
			}

			std::vector<EquippedStack> equipped;
			for (auto* const object : objects)
			{
				CollectEquipped(*inventory, object, equipped);
				for (const auto& [stack, instance, flags] : equipped)
				{
					for (uint32_t index = 0; index < kSlotCount; ++index)
					{
						if (flags & (1u << index))
							RE::ActorEquipManager::GetSingleton()->UnequipObject(a_actor, &instance, 1, s_getEquipSlot(&instance, index),
								static_cast<uint32_t>(-1), false, false, true, false, nullptr);
					}

					RE::BGSInventoryItem::ClearEquipFlagsFunctor clearFlags;
					const RE::BSAutoWriteLock lock{ inventory->rwLock };
					s_writeData(&clearFlags, object, stack.get());
				}
				equipped.clear();
			}

			const RE::BSAutoWriteLock lock{ inventory->rwLock };
			for (auto& item : inventory->data)
				item.MergeStacks();
		}
	}

	ModuleUnequipAllFreeze::ModuleUnequipAllFreeze() :
		Module("Unequip All Freeze", &bFixesUnequipAllFreeze)
	{}

	bool ModuleUnequipAllFreeze::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace unequipAllFreezeDetail;

		const auto target = RE::ID::Actor::UnequipAll.address();
		const auto lockCall = target + REL::Offset{ 0x2D, 0x35 }.offset();

		if (!RELEX::Validate(target,
				{ 0x40, 0x55, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xA9, 0xF8, 0x00, 0x00, 0x00 },
				{ 0x40, 0x57, 0x41, 0x55, 0x48, 0x81, 0xEC, 0x98, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xB9, 0xF8, 0x00, 0x00, 0x00 }) ||
			!RELEX::IsCallTo(lockCall, RE::ID::BSSpinLock::BSReadWriteLock::lock_read.address()))
			return SkipMismatch("the unequip all walk"sv);

		s_getEquipSlot = reinterpret_cast<GetEquipSlot_t*>(RE::ID::BGSEquipType::GetEquipSlot.address());
		s_writeData = reinterpret_cast<WriteData_t*>(RE::ID::BGSInventoryItem::StackDataWriteFunctor::WriteData.address());

		return RELEX::DetourJump(target, reinterpret_cast<uintptr_t>(&HKUnequipAll)) != 0;
	}
}

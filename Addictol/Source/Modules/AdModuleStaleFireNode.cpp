#include <Modules/AdModuleStaleFireNode.h>
#include <Core/AdUtils.h>

#include <RE/A/Actor.h>
#include <RE/E/EquippedWeaponData.h>
#include <RE/T/TESObjectWEAP.h>

namespace Addictol
{
	namespace staleFireNodeDetail
	{
		using RunBiped3DDetach_t = void(const RE::ObjectRefHandle&, RE::NiAVObject*, bool);

		static RunBiped3DDetach_t* s_runBiped3DDetach = nullptr;

		// GetFireNode finds the node again on its next call.
		static void ClearFireNodes(RE::Actor& a_actor) noexcept
		{
			auto* const process = a_actor.currentProcess;
			if (!process || !process->middleHigh)
				return;

			const RE::BSAutoLock lock{ process->middleHigh->equippedItemsLock };
			for (auto& equipped : process->middleHigh->equippedItems)
				if (equipped.data && equipped.item.object && equipped.item.object->Is<RE::TESObjectWEAP>())
					static_cast<RE::EquippedWeaponData*>(equipped.data.get())->fireNode = nullptr;
		}

		// Only Set3D and RemoveWeapon clear the node, a 3D reset does not.
		static void HKRunBiped3DDetach(const RE::ObjectRefHandle& a_owner, RE::NiAVObject* a_object, bool a_retarget) noexcept
		{
			// The trampoline copies the null check's je without relocating it.
			if (!a_object)
				return;

			// After the detach, or a lookup could find the old node again.
			s_runBiped3DDetach(a_owner, a_object, a_retarget);

			if (const auto owner = a_owner.get())
				if (auto* const actor = owner->As<RE::Actor>())
					ClearFireNodes(*actor);
		}
	}

	ModuleStaleFireNode::ModuleStaleFireNode() :
		Module("Stale Fire Node", &bFixesStaleFireNode)
	{}

	bool ModuleStaleFireNode::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace staleFireNodeDetail;

		const auto detach = RE::ID::BipedAnim::RunBiped3DDetach.address();

		if (!RELEX::Validate(detach,
				{ 0x48, 0x85, 0xD2, 0x0F, 0x84, 0x00, 0x01, 0x00, 0x00, 0x53, 0x57, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x30 },
				{ 0x48, 0x85, 0xD2, 0x0F, 0x84, 0xEE, 0x00, 0x00, 0x00, 0x53, 0x55, 0x57, 0x48, 0x83, 0xEC, 0x30 }))
			return SkipMismatch("BipedAnim::RunBiped3DDetach"sv);

		s_runBiped3DDetach = reinterpret_cast<RunBiped3DDetach_t*>(RELEX::DetourJump(detach, reinterpret_cast<uintptr_t>(&HKRunBiped3DDetach)));
		return s_runBiped3DDetach != nullptr;
	}
}

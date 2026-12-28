// Thanks to Yuof for finding this bug in Skyrim: https://github.com/Yuof/CrashFixCompendium
#include <Modules/AdModuleSkinnedDecalCrash.h>
#include <Core/AdUtils.h>

#include <mutex>

namespace Addictol
{
	namespace skinnedDecalCrashDetail
	{
		using Traverse_t = uint32_t(void*, void*);
		using ManagerFunc_t = void(void*);

		static Traverse_t* s_traverse = nullptr;
		static ManagerFunc_t* s_updateDecals = nullptr;
		static ManagerFunc_t* s_processQueued = nullptr;

		// Recursive because UpdateDecals runs emitters, which reach AddDecal again.
		static std::recursive_mutex s_lock;

		// Projectile updates run as parallel BSJobs, and each impact reaches AddDecal. For a skinned hit
		// the walk finds or creates the root's BGSDecalNode, whose constructor attaches it to the root,
		// appends it to the manager's node array, and attaches the decal's node to it, all unlocked.
		// Two pellets hitting one actor in a frame race NiNode child-array and manager-array growth.
		static uint32_t HKTraverse(void* a_root, void* a_visitor) noexcept
		{
			const std::scoped_lock lock{ s_lock };
			return s_traverse(a_root, a_visitor);
		}

		// Trims the node array that projectile jobs append to.
		static void HKUpdateDecals(void* a_manager) noexcept
		{
			const std::scoped_lock lock{ s_lock };
			s_updateDecals(a_manager);
		}

		// A render job attaches queued decals to the same nodes.
		static void HKProcessQueuedSkinnedDecals(void* a_manager) noexcept
		{
			const std::scoped_lock lock{ s_lock };
			s_processQueued(a_manager);
		}
	}

	ModuleSkinnedDecalCrash::ModuleSkinnedDecalCrash() :
		Module("Skinned Decal Crash", &bFixesSkinnedDecalCrash)
	{}

	bool ModuleSkinnedDecalCrash::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace skinnedDecalCrashDetail;

		// AddDecal's only call of the skinned-decal walk; NG/AE inline the per-shape find-or-create into it.
		const auto site = REL::Relocation<uintptr_t>{ RE::ID::BGSDecalManager::AddDecal, REL::Offset{ 0x118, 0x11F } }.address();
		const auto traverse = REL::Relocation<uintptr_t>{ RE::ID::BSVisit::TraverseScenegraphAVObjects_DoAddDecal }.address();

		if (!RELEX::IsCallTo(site, traverse))
			return SkipMismatch("the AddDecal walk call"sv);

		const auto update = RE::ID::BGSDecalManager::UpdateDecals.address();
		const auto processQueued = RE::ID::BGSDecalManager::ProcessQueuedSkinnedDecals.address();

		const bool updateMatches = RELEX::Validate(update,
			{ 0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x33, 0xC0, 0x48, 0x8B, 0xD9 },
			{ 0x40, 0x57, 0x48, 0x83, 0xEC, 0x50, 0x48, 0x8B, 0xF9, 0x48, 0xC7, 0x41, 0x04 });
		if (!updateMatches || !RELEX::Validate(processQueued, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x18,
			0x48, 0x89, 0x74, 0x24, 0x20, 0x57, 0x48, 0x83, 0xEC, 0x40 }))
			return SkipMismatch("the decal manager updates"sv);

		s_updateDecals = reinterpret_cast<ManagerFunc_t*>(RELEX::DetourJump(update, reinterpret_cast<uintptr_t>(&HKUpdateDecals)));
		s_processQueued = reinterpret_cast<ManagerFunc_t*>(RELEX::DetourJump(processQueued, reinterpret_cast<uintptr_t>(&HKProcessQueuedSkinnedDecals)));
		s_traverse = reinterpret_cast<Traverse_t*>(RELEX::DetourCall(site, reinterpret_cast<uintptr_t>(&HKTraverse)));
		return s_updateDecals && s_processQueued && s_traverse;
	}
}

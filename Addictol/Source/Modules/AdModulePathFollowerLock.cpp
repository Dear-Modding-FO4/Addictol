// Thanks to Yuof for finding this bug in Skyrim: https://github.com/Yuof/CrashFixCompendium
#include <Modules/AdModulePathFollowerLock.h>
#include <Core/AdUtils.h>

#include <RE/M/MovementAgentPathFollowerVirtual.h>

namespace Addictol
{
	namespace pathFollowerLockDetail
	{
		using UpdateLargeDelta_t = void(RE::IMovementPlannerAgent*, const void*);

		inline constexpr uint32_t kUpdateLargeDelta = 3;  // vfunc
		inline constexpr size_t kFlightLockOffset = 0x90;

		static UpdateLargeDelta_t* s_updateVirtual = nullptr;
		static UpdateLargeDelta_t* s_updateFlight = nullptr;

		// Papyrus can clear the path from the VM job while a process list job walks it.
		static void HKUpdateLargeDeltaVirtual(RE::IMovementPlannerAgent* a_this, const void* a_updateData) noexcept
		{
			const RE::BSAutoWriteLock lock{ static_cast<RE::MovementAgentPathFollowerVirtual*>(a_this)->lock };
			s_updateVirtual(a_this, a_updateData);
		}

		static void HKUpdateLargeDeltaFlight(RE::IMovementPlannerAgent* a_this, const void* a_updateData) noexcept
		{
			const RE::BSAutoWriteLock lock{ reinterpret_cast<RE::BSReadWriteLock*>(reinterpret_cast<std::byte*>(a_this) + kFlightLockOffset) };
			s_updateFlight(a_this, a_updateData);
		}
	}

	ModulePathFollowerLock::ModulePathFollowerLock() :
		Module("Path Follower Lock", &bFixesPathFollowerLock)
	{}

	bool ModulePathFollowerLock::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace pathFollowerLockDetail;

		// The IMovementPlannerAgent tables.
		const auto virtualTable = RE::VTABLE::MovementAgentPathFollowerVirtual[1].address();
		const auto flightTable = RE::VTABLE::MovementAgentPathFollowerFlight[3].address();

		if (reinterpret_cast<const uintptr_t*>(virtualTable)[kUpdateLargeDelta] != RE::ID::MovementAgentPathFollowerVirtual::UpdateLargeDelta.address() ||
			reinterpret_cast<const uintptr_t*>(flightTable)[kUpdateLargeDelta] != RE::ID::MovementAgentPathFollowerFlight::UpdateLargeDelta.address())
			return SkipMismatch("the path follower tables"sv);

		s_updateVirtual = reinterpret_cast<UpdateLargeDelta_t*>(
			RELEX::DetourVTable(virtualTable, reinterpret_cast<uintptr_t>(&HKUpdateLargeDeltaVirtual), kUpdateLargeDelta));
		s_updateFlight = reinterpret_cast<UpdateLargeDelta_t*>(
			RELEX::DetourVTable(flightTable, reinterpret_cast<uintptr_t>(&HKUpdateLargeDeltaFlight), kUpdateLargeDelta));
		return s_updateVirtual && s_updateFlight;
	}
}

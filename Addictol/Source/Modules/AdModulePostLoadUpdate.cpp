#include <Modules/AdModulePostLoadUpdate.h>
#include <Core/AdClock.h>
#include <Core/AdUtils.h>

#include <RE/B/BSScript_Internal_Stack.h>
#include <RE/B/BSScript_Internal_VirtualMachine.h>
#include <RE/G/GameScript.h>
#include <RE/G/GameScriptTimerEventHandler.h>

#include <algorithm>
#include <array>
#include <format>
#include <string>

namespace Addictol
{
	namespace postLoadUpdateDetail
	{
		using ForceFullUpdateFn = void(RE::GameVM*, float);
		using FunctorQueue = RE::BSTCommonLLMessageQueue<RE::BSTSmartPointer<RE::GameScript::DelayFunctor>>;

		using FunctorNode = RE::BSTFreeListElem<RE::BSTSmartPointer<RE::GameScript::DelayFunctor>>;
		using SpinGuard = RE::BSAutoLock<RE::BSSpinLock>;

		constexpr float kSliceMs{ 1.0f };
		constexpr uint32_t kIdleSlices{ 2 };
		// A longer functor queue is not idle.
		constexpr size_t kMaxDeferred{ 64 };

		inline ForceFullUpdateFn* s_original{ nullptr };
		// Report not done until a frame attaches 3D, which this loop never does.
		inline std::array<uintptr_t, 6> s_deferrableVTables{};

		// Cheap proxies for script activity that leaves no queued trace.
		struct Snapshot
		{
			uint32_t nextStackID{ 0 };
			std::array<uint32_t, 5> heapSizes{};
			// Read, write of the render-safe pair, then of the post-render pair.
			std::array<std::array<const FunctorNode*, kMaxDeferred>, 4> deferred{};
			uint32_t deferredCount{ 0 };

			[[nodiscard]] bool operator==(const Snapshot&) const noexcept = default;
		};

		[[nodiscard]] bool IsDeferrable(const FunctorNode& a_node) noexcept
		{
			const auto* functor = *reinterpret_cast<RE::GameScript::DelayFunctor* const*>(a_node.rawElem);
			if (!functor)
				return false;
			const auto vtable = *reinterpret_cast<const uintptr_t*>(functor);
			return std::ranges::find(s_deferrableVTables, vtable) != s_deferrableVTables.end();
		}

		// False when the queue holds any other functor, or more than the bound.
		[[nodiscard]] bool CollectDeferred(const FunctorQueue& a_queue, std::array<const FunctorNode*, kMaxDeferred>& a_out,
			uint32_t& a_count) noexcept
		{
			size_t index = 0;
			for (const auto* node = a_queue.head; node; node = node->next)
			{
				if (index == kMaxDeferred || !IsDeferrable(*node))
					return false;
				a_out[index++] = node;
			}
			a_count += static_cast<uint32_t>(index);
			return true;
		}

		[[nodiscard]] bool QueuesIdle(RE::BSSpinLock& a_lock, const FunctorQueue* a_read, const FunctorQueue* a_write,
			Snapshot& a_snapshot, size_t a_pair) noexcept
		{
			const SpinGuard lock{ a_lock };
			return a_read && a_write &&
				CollectDeferred(*a_read, a_snapshot.deferred[a_pair * 2], a_snapshot.deferredCount) &&
				CollectDeferred(*a_write, a_snapshot.deferred[a_pair * 2 + 1], a_snapshot.deferredCount);
		}

		// Unsigned compare, as the engine pops on expiry <= clock.
		template <class Heap, class Expiry>
		[[nodiscard]] bool NoneDue(const Heap& a_heap, uint32_t a_clock, Expiry a_expiry) noexcept
		{
			return a_heap.size() == 0 || a_expiry(a_heap.front()) > a_clock;
		}

		// Returns the first failed condition, or nullptr when idle.
		[[nodiscard]] const char* FindBlocker(RE::GameVM& a_gameVM, Snapshot& a_snapshot) noexcept
		{
			auto& runtime = a_gameVM.GetRuntimeData();
			if (runtime.frozen)
				return nullptr;

			const auto vm = static_cast<RE::BSScript::Internal::VirtualMachine*>(a_gameVM.impl.get());
			const auto timers = RE::GameScript::TimerEventHandler::GetSingleton();
			if (!vm || !timers)
				return "VM unavailable";

			{
				const SpinGuard lock{ vm->funcQueueLock };
				if (vm->uiWaitingFunctionMessages != 0 || vm->vmTasks.size() != 0)
					return "queued calls or tasklets";
			}
			if (vm->pendingLatentReturns.size() != 0)
				return "pending latent returns";
			{
				const SpinGuard lock{ vm->runningStacksLock };
				using State = RE::BSScript::Stack::State;
				for (const auto& entry : vm->allRunningStacks)
				{
					const auto stack = entry.second.get();
					if (!stack || (stack->state != State::kFinished && stack->state != State::kWaitingOnLatentFunction))
						return "runnable stack";
				}
				a_snapshot.nextStackID = vm->nextStackID;
			}
			if (!QueuesIdle(runtime.renderSafeQueueLock, runtime.renderSafeQueueToReadFrom, runtime.renderSafeQueueToWriteTo, a_snapshot, 0) ||
				!QueuesIdle(runtime.postRenderQueueLock, runtime.postRenderQueueToReadFrom, runtime.postRenderQueueToWriteTo, a_snapshot, 1))
				return "queued functors";

			constexpr auto waitExpiry = [](const auto& a_timer) { return a_timer.expiry; };
			// A null entry reads as due, which blocks the exit.
			constexpr auto scriptExpiry = [](const auto* a_timer) { return a_timer ? a_timer->expiry : 0u; };
			bool due = false;
			{
				const SpinGuard lock{ timers->waitingTimerLock };
				due |= !NoneDue(timers->realTimeWaits, runtime.currentTime, waitExpiry);
				due |= !NoneDue(timers->menuTimeWaits, runtime.currentMenuModeTime, waitExpiry);
				due |= !NoneDue(timers->gameTimeWaits, runtime.currentGameTime, waitExpiry);
				a_snapshot.heapSizes[0] = timers->realTimeWaits.size();
				a_snapshot.heapSizes[1] = timers->menuTimeWaits.size();
				a_snapshot.heapSizes[2] = timers->gameTimeWaits.size();
			}
			{
				const SpinGuard lock{ timers->scriptTimerLock };
				due |= !NoneDue(timers->realTimeScriptTimers, runtime.currentTime, scriptExpiry);
				due |= !NoneDue(timers->gameTimeScriptTimers, runtime.currentGameTime, scriptExpiry);
				a_snapshot.heapSizes[3] = timers->realTimeScriptTimers.size();
				a_snapshot.heapSizes[4] = timers->gameTimeScriptTimers.size();
			}
			return due ? "due timer" : nullptr;
		}

		// Runs the vanilla loop in short slices so idleness can end it early.
		void HKForceFullUpdate(RE::GameVM* a_gameVM, float a_budgetMs)
		{
			if (!a_gameVM || !(a_budgetMs > 0.0f))
			{
				s_original(a_gameVM, a_budgetMs);
				return;
			}

			const auto start = ReadQpc();
			const auto frequency = GetQpcFrequency();
			const auto elapsedMs = [&] { return static_cast<float>(QpcToMilliseconds(ReadQpc() - start, frequency)); };

			Snapshot previous{};
			Snapshot current{};
			uint32_t idleRun = 0;
			uint32_t slices = 0;
			float elapsed = 0.0f;
			const char* blocker = "activity";
			bool idle = false;
			do
			{
				s_original(a_gameVM, std::min(a_budgetMs - elapsed, kSliceMs));
				++slices;
				elapsed = elapsedMs();

				current = {};
				blocker = FindBlocker(*a_gameVM, current);
				idleRun = blocker ? 0 : idleRun + 1;
				if (!blocker && idleRun >= kIdleSlices && current != previous)
					blocker = "activity";
				idle = !blocker && idleRun >= kIdleSlices;
				previous = current;
			} while (!idle && elapsed < a_budgetMs);

			const auto deferred = previous.deferredCount;
			const auto outcome = !idle ? std::string{ blocker ? blocker : "waiting for a second idle slice" } :
				deferred ? std::format("idle, {} deferred functor{}", deferred, deferred == 1 ? ""sv : "s"sv) : std::string{ "idle" };
			REX::DEBUG("Post Load Update: {:.1f} ms of {:.1f}, {} slices, {}"sv, elapsed, a_budgetMs, slices, outcome);
		}
	}

	ModulePostLoadUpdate::ModulePostLoadUpdate() :
		Module("Post Load Update", &bPatchesPostLoadUpdate)
	{}

	bool ModulePostLoadUpdate::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace postLoadUpdateDetail;

		const auto address = RE::ID::GameScript::GameVM::ForceFullUpdate.address();
		const auto vanilla = RELEX::IsRuntimeOG() ?
			RELEX::Validate(address, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x0F }) :
			RELEX::Validate(address, { 0x40, 0x55, 0x41, 0x54, 0x41, 0x55, 0x48, 0x81, 0xEC, 0x90, 0x00, 0x00, 0x00, 0x0F, 0x29, 0x74 });
		if (!vanilla)
		{
			Skip("ForceFullUpdate prologue mismatch"sv);
			return false;
		}

		// The done-flag byte is 0x1E for the MoveTo family, 0x20 for WaitFor3D.
		const auto reportsDone = [](uintptr_t a_vtable, uint8_t a_flag) noexcept
		{
			const auto function = *reinterpret_cast<const uintptr_t*>(a_vtable + 3 * sizeof(uintptr_t));
			return RELEX::IsRuntimeOG() ?
				RELEX::Validate(function, { 0x33, 0xC0, 0x38, 0x41, a_flag, 0x0F, 0x94, 0xC0, 0xC3 }) :
				RELEX::Validate(function, { 0x80, 0x79, a_flag, 0x00, 0x0F, 0x94, 0xC0, 0xC3 });
		};
		const std::array vtables{
			std::pair{ RE::VTABLE::GameScript____MoveToFunctor[0].address(), uint8_t{ 0x1E } },
			std::pair{ RE::VTABLE::GameScript____MoveToOwnEditorLocFunctor[0].address(), uint8_t{ 0x1E } },
			std::pair{ RE::VTABLE::GameScript____MoveToNearestNavmeshLocFunctor[0].address(), uint8_t{ 0x1E } },
			std::pair{ RE::VTABLE::GameScript____SetPositionFunctor[0].address(), uint8_t{ 0x1E } },
			std::pair{ RE::VTABLE::GameScript____SetAngleFunctor[0].address(), uint8_t{ 0x1E } },
			std::pair{ RE::VTABLE::GameScript____WaitFor3DFunctor[0].address(), uint8_t{ 0x20 } }
		};
		for (size_t i = 0; i < vtables.size(); ++i)
		{
			if (!reportsDone(vtables[i].first, vtables[i].second))
			{
				Skip("a deferrable functor's WantsRequeue bytes mismatch"sv);
				return false;
			}
			s_deferrableVTables[i] = vtables[i].first;
		}

		const auto original = RELEX::DetourJump(address, reinterpret_cast<uintptr_t>(&HKForceFullUpdate));
		if (!original)
		{
			Skip("ForceFullUpdate detour failed"sv);
			return false;
		}
		s_original = reinterpret_cast<ForceFullUpdateFn*>(original);
		return true;
	}
}

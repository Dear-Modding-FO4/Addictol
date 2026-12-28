// Thanks to Yuof for finding this bug in Skyrim: https://github.com/Yuof/CrashFixCompendium
#include <Modules/AdModuleDetectionListenerCrash.h>
#include <Core/AdUtils.h>

#include <algorithm>

#include <Core/AdXbyak.h>

namespace RE
{
	class ActorKnowledge;
}

namespace Addictol
{
	namespace detectionListenerCrashDetail
	{
		struct DetectionListener :
			public RE::NiRefObject
		{
			virtual int32_t DetectionUpdated(RE::ActorKnowledge* a_knowledge) = 0;       // 02, priority, 0 to remove
			virtual void DetectionListenerAdded(RE::ActorKnowledge* a_knowledge) = 0;    // 03
			virtual void DetectionListenerRemoved(RE::ActorKnowledge* a_knowledge) = 0;  // 04
		};

		using ListenerArray = RE::BSTArray<RE::NiPointer<DetectionListener>>;

		// Captures of the NG/AE removal predicate.
		struct UpdateContext
		{
			RE::NiPointer<RE::ActorKnowledge>* knowledgePointer;  // 00
			const bool* forceRemove;                              // 08
			RE::ActorKnowledge* knowledge;                        // 10
			int32_t* highestPriority;                             // 18
		};

		// The caller holds the knowledge's lock; it is recursive.
		static int32_t UpdateListeners(ListenerArray& a_listeners, RE::ActorKnowledge* a_knowledge, bool a_forceRemove) noexcept
		{
			int32_t highestPriority = 0;

			for (uint32_t index = 0; index < a_listeners.size();)
			{
				const RE::NiPointer<DetectionListener> listener{ a_listeners[index] };
				const auto priority = listener->DetectionUpdated(a_knowledge);
				const bool keep = priority != 0 && !a_forceRemove;

				if (keep)
					highestPriority = std::max(highestPriority, priority);
				else
					listener->DetectionListenerRemoved(a_knowledge);

				// Entering combat inside the callback adds listeners to this array.
				const auto current = std::find(a_listeners.begin(), a_listeners.end(), listener);
				if (current == a_listeners.end())
					continue;

				index = static_cast<uint32_t>(current - a_listeners.begin());
				if (keep)
					++index;
				else
					a_listeners.erase(current);
			}

			return highestPriority;
		}

		static void HKConditionalRemove(ListenerArray& a_listeners, const UpdateContext& a_context, [[maybe_unused]] bool a_unordered) noexcept
		{
			*a_context.highestPriority = std::max(*a_context.highestPriority,
				UpdateListeners(a_listeners, a_context.knowledge, *a_context.forceRemove));
		}

		// OG inlines the walk. r14 = knowledge, r13b = force, r12d = highest.
		struct UpdateListenersPatch : RELEX::Stub
		{
			explicit UpdateListenersPatch(uintptr_t a_resume)
			{
				lea(rcx, ptr[r14 + 0x30]);
				mov(rdx, r14);
				movzx(r8d, r13b);
				CallTo(reinterpret_cast<uintptr_t>(&UpdateListeners));
				mov(r12d, eax);
				JumpTo(a_resume);
			}
		};
	}

	ModuleDetectionListenerCrash::ModuleDetectionListenerCrash() :
		Module("Detection Listener Crash", &bFixesDetectionListenerCrash)
	{}

	bool ModuleDetectionListenerCrash::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace detectionListenerCrashDetail;

		if (RELEX::IsRuntimeOG())
		{
			const auto update = RE::ID::ActorKnowledge::UpdateDetectionListeners.address();
			const auto walk = update + 0x88;
			const auto resume = update + 0x149;

			if (!RELEX::ValidateAll({
				{ update + 0x6D, { 0x45, 0x0F, 0xB6, 0x6E, 0x48, 0x49, 0x8D, 0x7E, 0x50, 0x33, 0xD2, 0x41, 0x80, 0xE5, 0x01 } },  // r13b = flags & 1
				{ walk, { 0x33, 0xC9, 0x8B, 0xD9, 0x41, 0x39, 0x6E, 0x40, 0x74, 0x04, 0x49, 0x8B, 0x5E, 0x30 } },                 // rbx = array data
				{ update + 0xD4, { 0x48, 0x8B, 0x0B, 0x49, 0x8B, 0xD6, 0x48, 0x8B, 0x01, 0xFF, 0x50, 0x10 } },                    // DetectionUpdated
				{ update + 0xF9, { 0x48, 0x8B, 0x0B, 0x49, 0x8B, 0xD6, 0x48, 0x8B, 0x01, 0xFF, 0x50, 0x20 } },                    // DetectionListenerRemoved
				{ resume, { 0x4C, 0x8B, 0x7C, 0x24, 0x38, 0x4C, 0x8B, 0x6C, 0x24, 0x40, 0x48, 0x8B, 0x5C, 0x24, 0x60,
					0x44, 0x89, 0xA4, 0x24, 0x88, 0x00, 0x00, 0x00, 0x45, 0x85, 0xE4 } } }))                                      // test r12d, r12d
				return SkipMismatch("the detection listener walk"sv);

			return RELEX::XbyakJump<UpdateListenersPatch>(walk, resume) != 0;
		}

		// Called only by the two listener updates.
		const auto conditionalRemove = RE::ID::ActorKnowledge::ConditionalRemoveListener.address();

		if (!RELEX::ValidateAll({
			{ conditionalRemove, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x57 } },
			{ conditionalRemove + 0x5F, { 0x48, 0x8B, 0x0B, 0x83, 0xE5, 0xFE, 0x49, 0x8B, 0x04, 0x24, 0x4C, 0x8B, 0x01, 0x48, 0x8B, 0x10,
				0x41, 0xFF, 0x50, 0x10, 0x85, 0xC0 } },                                                                           // DetectionUpdated
			{ conditionalRemove + 0x77, { 0x49, 0x8B, 0x4C, 0x24, 0x08, 0x80, 0x39, 0x00 } },                                     // force remove
			{ conditionalRemove + 0x81, { 0x49, 0x8B, 0x4C, 0x24, 0x18, 0x3B, 0x01, 0x7E, 0x02, 0x89, 0x01 } },                   // highest priority
			{ conditionalRemove + 0x96, { 0x48, 0x8B, 0x0B, 0x49, 0x8B, 0x54, 0x24, 0x10, 0x48, 0x8B, 0x01, 0xFF, 0x50, 0x20 } } }))  // DetectionListenerRemoved
			return SkipMismatch("the detection listener removal"sv);

		return RELEX::DetourJump(conditionalRemove, reinterpret_cast<uintptr_t>(&HKConditionalRemove)) != 0;
	}
}

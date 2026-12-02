#include <Modules/AdModuleLoadQueueWait.h>
#include <Core/AdUtils.h>

namespace Addictol
{
	namespace loadQueueWaitDetail
	{
		constexpr uint8_t kPollMs{ 1 };
		constexpr size_t kPollMsOffset{ 3 };
	}

	ModuleLoadQueueWait::ModuleLoadQueueWait() :
		Module("Load Queue Wait", &bPatchesLoadQueueWait)
	{}

	bool ModuleLoadQueueWait::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace loadQueueWaitDetail;

		const auto site = REL::Relocation<uintptr_t>{ RE::ID::IOManager::LoadQueuedPriority, REL::Offset{ 0x14F, 0x153 } }.address();

		// lea r13d, [r14+32h] loads the 50 ms poll; OG adds mov edi, r15d.
		const auto vanilla = RELEX::IsRuntimeOG() ?
			RELEX::Validate(site, { 0x45, 0x8D, 0x6E, 0x32, 0x41, 0x8B, 0xFF, 0x85, 0xFF, 0x75, 0x09, 0x40, 0x84, 0xED, 0x0F, 0x85, 0xFA, 0x00, 0x00, 0x00 }) :
			RELEX::Validate(site, { 0x45, 0x8D, 0x6E, 0x32, 0x85, 0xFF, 0x75, 0x09, 0x40, 0x84, 0xED, 0x0F, 0x85, 0xFA, 0x00, 0x00, 0x00 });
		if (!vanilla)
		{
			Skip("LoadQueuedPriority poll interval bytes mismatch"sv);
			return false;
		}

		// Finished work attaches only after each sleep; 50 ms is dead time.
		RELEX::WriteSafe(site + kPollMsOffset, { kPollMs });
		return true;
	}
}

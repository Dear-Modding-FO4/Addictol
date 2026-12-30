#include <Modules/AdModuleTextureUploadWait.h>
#include <Core/AdUtils.h>

#include <RE/B/BSGraphics.h>
#include <REL/REL.h>

#include <atomic>
#include <chrono>
#include <thread>

namespace Addictol
{
	namespace textureUploadWaitDetail
	{
		using Texture = RE::BSGraphics::Texture;

		static_assert(offsetof(Texture, pad30) == 0x30);

		// Set once at plugin load before installing the hook, read by loader threads.
		static std::chrono::milliseconds s_pollInterval{ 1 };
		static void (*s_wait)(Texture*){ nullptr };
		static LogLimiter s_earlyWakes{ 16, "Texture Upload Wait: further early wakes will not be logged"sv };

		// LoadTextureData lends stack-backed mip descriptors to the resource worker.
		// The creator reuses 4096 events. Another upload can signal ours while the
		// worker still needs those descriptors. Both upload paths wait at this call.
		static void HKWaitForUpload(Texture* a_texture) noexcept
		{
			s_wait(a_texture);
			if (!a_texture)
				return;

			// OG: the submitter increments +30h before enqueueing. The worker uses
			// lock dec after consuming the data. Only the loading thread waits here.
			const std::atomic_ref pending{ *reinterpret_cast<uint32_t*>(a_texture->pad30) };
			if (!pending.load(std::memory_order_acquire))
				return;

			// A recycled event cannot tell us when this texture finishes. Poll only
			// on an early wake, less often on Wine to limit timer wakeups.
			const auto start = std::chrono::steady_clock::now();
			do
			{
				std::this_thread::sleep_for(s_pollInterval);
				if (std::chrono::steady_clock::now() - start >= 10s && pending.load(std::memory_order_acquire))
				{
					// Bound the extra wait if the creator drops a request.
					REX::ERROR("Texture Upload Wait: still pending after 10 seconds, falling back to the engine wait result"sv);
					return;
				}
			} while (pending.load(std::memory_order_acquire));

			if (const auto report = s_earlyWakes.Take())
				REX::INFO("Texture Upload Wait: early wake #{} held for {} ms"sv, report,
					std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
		}
	}

	ModuleTextureUploadWait::ModuleTextureUploadWait() :
		Module("Texture Upload Wait", &bFixesTextureUploadWait)
	{}

	bool ModuleTextureUploadWait::DoQuery() const noexcept
	{
		if (!RELEX::IsRuntimeOG())
		{
			Skip("only supported on Fallout 4 1.10.163"sv);
			return false;
		}

		return true;
	}

	bool ModuleTextureUploadWait::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace textureUploadWaitDetail;

		const auto site = REL::Relocation<uintptr_t>{ RE::ID::BSGraphics::LoadTextureData, REL::Offset{ 0x364 } }.address();
		const auto wait = REL::ID{ 1057917 }.address();

		// OG: mov rcx, rbx; call Wait. Wait checks the texture's pending count
		// before dereferencing its event slot. Leave a replaced call or wait alone.
		if (!RELEX::IsCallTo(site, wait) ||
			!RELEX::Validate(site - 3, { 0x48, 0x8B, 0xCB }) ||
			!RELEX::Validate(wait, { 0x48, 0x85, 0xC9, 0x74, 0x1A, 0x83, 0x79, 0x30, 0x00, 0x76, 0x14, 0x48, 0x8B, 0x49, 0x20 }))
			return SkipMismatch("the LoadTextureData wait"sv);

		s_pollInterval = UserUseWine() ? 2ms : 1ms;
		s_wait = reinterpret_cast<decltype(s_wait)>(wait);
		if (!RELEX::DetourCall(site, reinterpret_cast<uintptr_t>(&HKWaitForUpload)))
		{
			REX::ERROR("Texture Upload Wait: could not hook the LoadTextureData wait"sv);
			return false;
		}

		return true;
	}
}

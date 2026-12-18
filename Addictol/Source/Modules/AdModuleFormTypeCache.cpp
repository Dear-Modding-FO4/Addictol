#include <Modules/AdModuleFormTypeCache.h>
#include <Core/AdUtils.h>

#include <array>
#include <atomic>
#include <cstddef>

#include <windows.h>

namespace Addictol
{
	namespace formTypeCacheDetail
	{
		// The engine's table: 159 entries of six dwords, the signature first.
		constexpr size_t kEntryCount{ 159 };
		constexpr size_t kEntrySize{ 24 };

		// Record loads on every thread call this, so counts are sharded by thread.
		constexpr size_t kShards{ 8 };
		struct alignas(64) Shard
		{
			std::atomic<uint64_t> lookups{ 0 };
		};

		// One entry per thread, in place of the engine's shared two-word cache.
		struct ThreadCache
		{
			uint32_t signature{ 0 };
			uint32_t type{ 0 };
			bool valid{ false };
		};

		inline uintptr_t s_table{ 0 };
		inline std::atomic<uint32_t>* s_gameKey{ nullptr };
		inline std::atomic<uint32_t>* s_gameValue{ nullptr };
		// Observe mode returns the game's own answer so a crash can be correlated.
		inline bool s_returnTrueAnswer{ false };
		inline std::array<Shard, kShards> s_shards{};
		inline std::atomic<uint64_t> s_mismatches{ 0 };
		inline std::atomic_flag s_mismatchLogged{};
		inline thread_local ThreadCache t_cache{};

		struct Layout
		{
			uintptr_t key{ 0 };
			uintptr_t value{ 0 };
			uintptr_t table{ 0 };
		};

		// The same body proved on NG and AE, which only differ in the rel32s.
		[[nodiscard]] bool ReadLayoutNext(uintptr_t a_function, Layout& a_layout) noexcept
		{
			if (!RELEX::Validate(a_function, { 0x3B, 0x0D }) ||
				!RELEX::Validate(a_function + 0x06, { 0x8B, 0xD1, 0x75, 0x07, 0x8B, 0x05 }) ||
				!RELEX::Validate(a_function + 0x10, { 0xC3, 0x33, 0xC0, 0x48, 0x8D, 0x0D }) ||
				!RELEX::Validate(a_function + 0x1A, {
					0x66, 0x0F, 0x1F, 0x44, 0x00, 0x00, 0x39, 0x11, 0x74, 0x10, 0xFF, 0xC0, 0x48, 0x83, 0xC1, 0x18,
					0x3D, 0x9F, 0x00, 0x00, 0x00, 0x72, 0xEF, 0x33, 0xC0, 0xC3, 0x89, 0x05 }) ||
				!RELEX::Validate(a_function + 0x3A, { 0x89, 0x15 }) ||
				!RELEX::Validate(a_function + 0x40, { 0xC3 }))
				return false;

			a_layout = { RELEX::ResolveRip(a_function + 0x02), RELEX::ResolveRip(a_function + 0x0C), RELEX::ResolveRip(a_function + 0x16) };
			// The stores must hit the words the lookup reads.
			return RELEX::ResolveRip(a_function + 0x36) == a_layout.value && RELEX::ResolveRip(a_function + 0x3C) == a_layout.key;
		}

		[[nodiscard]] bool ReadLayoutOG(uintptr_t a_function, Layout& a_layout) noexcept
		{
			if (!RELEX::Validate(a_function, { 0x3B, 0x0D }) ||
				!RELEX::Validate(a_function + 0x06, { 0x8B, 0xD1, 0x75, 0x07, 0x8B, 0x05 }) ||
				!RELEX::Validate(a_function + 0x10, { 0xC3, 0x33, 0xC9, 0x48, 0x8D, 0x05 }) ||
				!RELEX::Validate(a_function + 0x1A, { 0x4C, 0x8D, 0x05 }) ||
				!RELEX::Validate(a_function + 0x21, {
					0x39, 0x10, 0x74, 0x0E, 0x48, 0x83, 0xC0, 0x18, 0xFF, 0xC1, 0x49, 0x3B, 0xC0, 0x7C, 0xF1,
					0x33, 0xC0, 0xC3, 0x89, 0x0D }) ||
				!RELEX::Validate(a_function + 0x39, { 0x89, 0x15 }) ||
				!RELEX::Validate(a_function + 0x3F, { 0x8B, 0xC1, 0xC3 }))
				return false;

			a_layout = { RELEX::ResolveRip(a_function + 0x02), RELEX::ResolveRip(a_function + 0x0C), RELEX::ResolveRip(a_function + 0x16) };
			// OG ends the scan at a pointer instead of a count.
			return RELEX::ResolveRip(a_function + 0x35) == a_layout.value && RELEX::ResolveRip(a_function + 0x3B) == a_layout.key &&
				RELEX::ResolveRip(a_function + 0x1D) == a_layout.table + kEntryCount * kEntrySize;
		}

		// Returns the table index of the signature, or 0 when it is absent.
		[[nodiscard]] uint32_t Scan(uint32_t a_signature) noexcept
		{
			for (uint32_t index = 0; index < kEntryCount; ++index)
			{
				if (*reinterpret_cast<const uint32_t*>(s_table + index * kEntrySize) == a_signature)
				{
					t_cache = { a_signature, index, true };
					return index;
				}
			}
			return 0;
		}

		// The game's lookup: two shared words, stored value first and key second.
		[[nodiscard]] uint32_t GameLookup(uint32_t a_signature, uint32_t a_type) noexcept
		{
			if (s_gameKey->load(std::memory_order_relaxed) == a_signature)
				return s_gameValue->load(std::memory_order_relaxed);
			if (a_type)
			{
				s_gameValue->store(a_type, std::memory_order_relaxed);
				s_gameKey->store(a_signature, std::memory_order_relaxed);
			}
			return a_type;
		}

		uint32_t HKGetFormTypeFromFormString(uint32_t a_signature)
		{
			const auto& cache = t_cache;
			return cache.valid && cache.signature == a_signature ? cache.type : Scan(a_signature);
		}

		// The shared cache can return another thread's type for this signature.
		uint32_t AuditFormType(uint32_t a_signature)
		{
			const auto type = HKGetFormTypeFromFormString(a_signature);
			// The prologue is RIP-relative, so its relocated copy cannot be called.
			const auto cached = GameLookup(a_signature, type);

			s_shards[(GetCurrentThreadId() >> 2) % kShards].lookups.fetch_add(1, std::memory_order_relaxed);
			if (cached != type)
			{
				s_mismatches.fetch_add(1, std::memory_order_relaxed);
				if (!s_mismatchLogged.test_and_set(std::memory_order_relaxed))
					REX::DEBUG("Form Type Cache: the game's cache returned {} for signature {:#010x}, the table has {}"sv,
						cached, a_signature, type);
			}
			return s_returnTrueAnswer ? type : cached;
		}
	}

	// Two settings can install the hook, so the module owns its own gate.
	ModuleFormTypeCache::ModuleFormTypeCache() :
		Module("Form Type Cache")
	{}

	bool ModuleFormTypeCache::DoQuery() const noexcept
	{
		if (!bFixesFormTypeCache.GetValue() &&
			!(bTelemetryEnabled.GetValue() && bTelemetryFormTypeAudit.GetValue()))
		{
			Skip("form type fix and audit are inactive"sv);
			return false;
		}
		return true;
	}

	bool ModuleFormTypeCache::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace formTypeCacheDetail;

		const auto function = RE::ID::TESForm::GetFormTypeFromFormString.address();
		Layout layout{};
		if (!(RELEX::IsRuntimeOG() ? ReadLayoutOG(function, layout) : ReadLayoutNext(function, layout)))
		{
			Skip("GetFormTypeFromFormString does not match this runtime"sv);
			return false;
		}

		s_table = layout.table;
		const bool telemetry = bTelemetryEnabled.GetValue();
		if (telemetry)
		{
			s_gameKey = reinterpret_cast<std::atomic<uint32_t>*>(layout.key);
			s_gameValue = reinterpret_cast<std::atomic<uint32_t>*>(layout.value);
			s_returnTrueAnswer = bFixesFormTypeCache.GetValue();
		}
		const auto lookup = telemetry ? &AuditFormType : &HKGetFormTypeFromFormString;
		if (!RELEX::DetourJump(function, reinterpret_cast<uintptr_t>(lookup)))
		{
			Skip("GetFormTypeFromFormString could not be hooked"sv);
			return false;
		}
		if (telemetry)
			m_installed.store(true, std::memory_order_release);
		return true;
	}

	void ModuleFormTypeCache::Drain(std::span<MetricValue> a_out) noexcept
	{
		using namespace formTypeCacheDetail;
		if (a_out.size() != kFormTypeCacheMetricSchema.size())
			return;

		const auto valid = m_installed.load(std::memory_order_acquire);
		uint64_t lookups{ 0 };
		for (auto& shard : s_shards)
			lookups += shard.lookups.exchange(0, std::memory_order_relaxed);
		a_out[0] = { static_cast<double>(lookups), valid };
		a_out[1] = { static_cast<double>(s_mismatches.exchange(0, std::memory_order_relaxed)), valid };
	}
}

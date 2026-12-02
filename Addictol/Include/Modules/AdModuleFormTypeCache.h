#pragma once

#include <Core/AdModule.h>
#include <Telemetry/AdTelemetry.h>

#include <array>
#include <atomic>
#include <span>

namespace Addictol
{
	inline constexpr std::array kFormTypeCacheMetricSchema{
		MetricDescriptor{ "formtype.lookups", Unit::kCount },
		MetricDescriptor{ "formtype.cache_mismatches", Unit::kCount }
	};

	class ModuleFormTypeCache :
		public Module,
		public MetricSource
	{
	public:
		ModuleFormTypeCache();
		virtual ~ModuleFormTypeCache() = default;

		[[nodiscard]] virtual bool DoQuery() const noexcept override;
		[[nodiscard]] virtual bool DoInstall(
			[[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;

		[[nodiscard]] std::span<const MetricDescriptor> Schema() const noexcept override
		{
			return kFormTypeCacheMetricSchema;
		}

	private:
		void Drain(std::span<MetricValue> a_out) noexcept override;

		std::atomic<bool> m_installed{ false };
	};
}

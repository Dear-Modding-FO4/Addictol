#include <Core/AdClock.h>
#include <Core/AdModuleManager.h>
#include <Telemetry/AdTelemetryHub.h>
#include <Telemetry/AdVideoMemory.h>
#include <Core/AdUtils.h>

#include <REX/REX.h>
#include <Windows.h>
#include <resource_version2.h>

#undef ERROR

namespace Addictol
{
	namespace
	{
		std::atomic<FrameMetricSource*> s_frameSource{ nullptr };
		const ModuleManager* s_moduleManager{ nullptr };

		[[nodiscard]] uint32_t CurrentThreadId() noexcept
		{
			return GetCurrentThreadId();
		}

		[[nodiscard]] bool ReadModuleOutcomes(
			ModuleOutcomeMetricSource::Values& a_values) noexcept
		{
			if (!s_moduleManager)
				return false;
			a_values = ModuleOutcomeMetricValues(s_moduleManager->ModuleOutcomeCounts());
			return true;
		}

		[[nodiscard]] std::string_view RuntimeLabel() noexcept
		{
			if (RELEX::IsRuntimeOG())
				return "OG";
			if (RELEX::IsRuntimeNG())
				return "NG";
			if (RELEX::IsRuntimeAE())
				return "AE";
			return "unknown";
		}
	}

	void Telemetry::Initialize(const ModuleManager& a_modules) noexcept
	{
		if (!bTelemetryEnabled.GetValue())
			return;

		static std::once_flag once;
		std::call_once(once, [&a_modules] {
			auto& hub = Hub();
			s_moduleManager = &a_modules;
			auto frameSource = std::make_shared<FrameMetricSource>(
				hub, Addictol::GetQpcFrequency(),
				(std::max)(uTelemetryFrameRecordMs.GetValue(), 1u));
			const auto processMemoryRegistration =
				hub.Register(std::make_shared<ProcessMemoryMetricSource>());
			const auto gpuMemoryRegistration = hub.Register(
				std::make_shared<GpuVideoMemoryMetricSource>(&ReadVideoMemory));
			const auto systemMemoryRegistration =
				hub.Register(std::make_shared<SystemMemoryMetricSource>());
			const auto moduleOutcomeRegistration = hub.Register(
				std::make_shared<ModuleOutcomeMetricSource>(
					kModuleOutcomeMetricSchema, &ReadModuleOutcomes));
			const auto frameRegistration = hub.Register(frameSource);
			if (processMemoryRegistration != TelemetryRegistration::kAccepted ||
				gpuMemoryRegistration != TelemetryRegistration::kAccepted ||
				systemMemoryRegistration != TelemetryRegistration::kAccepted ||
				moduleOutcomeRegistration != TelemetryRegistration::kAccepted ||
				frameRegistration != TelemetryRegistration::kAccepted)
			{
				REX::ERROR("Telemetry: source registration failed; collection is disabled"sv);
				return;
			}
			s_frameSource.store(frameSource.get(), std::memory_order_release);
			if (!hub.Freeze())
			{
				REX::ERROR("Telemetry: freeze failed; collection is disabled"sv);
				return;
			}

			TelemetryStartOptions options{};
			options.cadenceMs =
				(std::max)(uTelemetrySampleMs.GetValue(), 1u);
			options.ordinaryTelemetryEnabled = true;
			if (bTelemetryCsv.GetValue())
			{
				options.csvPath =
					AdGetRuntimeDirectory() + "Data\\F4SE\\Plugins\\AddictolTelemetry.csv";
				options.seriesCsvPath =
					AdGetRuntimeDirectory() + "Data\\F4SE\\Plugins\\AddictolSeries.csv";
			}
			if (bTelemetryOperationProfiling.GetValue())
			{
				options.captureRoot =
					AdGetRuntimeDirectory() +
					"Data\\F4SE\\Plugins\\Addictol\\Captures";
				options.productVersion = VER_PRODUCT_VERSION_STR;
				options.runtime = RuntimeLabel();
			}
			if (!hub.Start(std::move(options)))
				REX::ERROR("Telemetry: worker failed to start"sv);
		});
	}

	void Telemetry::ObserveFrame() noexcept
	{
		TelemetryDetail::CaptureRenderThread(&CurrentThreadId);
		TelemetryDetail::ObserveFrame(
			s_frameSource.load(std::memory_order_acquire),
			&Addictol::ReadQpc);
	}
}

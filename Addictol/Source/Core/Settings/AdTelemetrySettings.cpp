#include <Core/Settings/AdSettings.h>

namespace Addictol
{
	using namespace std::literals;

	static constexpr SettingText lsTelemetryEnabled{
		"$Setting_TelemetryEnabled",
		"Enables telemetry. Turning this off also disables profiling, plugin timing and slow-plugin warnings."
	};
	static constexpr SettingText lsTelemetryOperationProfiling{
		"$Setting_TelemetryOperationProfiling",
		"Enables sampled operation profiling captures on the next launch."
	};
	static constexpr SettingText lsTelemetrySampleMs{
		"$Setting_TelemetrySampleMs",
		"Sets the telemetry sampling cadence in milliseconds."
	};
	static constexpr SettingText lsTelemetryFrameRecordMs{
		"$Setting_TelemetryFrameRecordMs",
		"Sets the threshold above which individual frames are recorded."
	};
	static constexpr SettingText lsTelemetryCsv{
		"$Setting_TelemetryCsv",
		"Exports sampled telemetry to AddictolTelemetry.csv and AddictolSeries.csv."
	};
	static constexpr SettingText lsTelemetryPluginTiming{
		"$Setting_TelemetryPluginTiming",
		"Times F4SE plugin exports and callbacks."
	};
	static constexpr SettingText lsTelemetryFormLoadTiming{
		"$Setting_TelemetryFormLoadTiming",
		"Times form compilation and construction."
	};
	static constexpr SettingText lsTelemetrySaveLoadTiming{
		"$Setting_TelemetrySaveLoadTiming",
		"Times save loading: the native load steps, Papyrus restore, and the loading screen."
	};
	static constexpr SettingText lsTelemetryFormTypeAudit{
		"$Setting_TelemetryFormTypeAudit",
		"Counts record type lookups where the game's shared cache returned the wrong type, without changing the result."
	};
	static constexpr SettingText lsTelemetryImageMemory{
		"$Setting_TelemetryImageMemory",
		"Attributes allocation flow and live blocks of at least 64 KiB to non-system DLLs."
	};
	static constexpr SettingText lsTelemetryImageSampling{
		"$Setting_TelemetryImageSampling",
		"Samples active thread stacks to estimate CPU time by DLL; unavailable under Wine."
	};
	static constexpr SettingText lsTelemetryImageSampleHz{
		"$Setting_TelemetryImageSampleHz",
		"Sets image CPU samples per second; higher rates increase diagnostic overhead (needs bImageSampling)."
	};

	BoolSetting bTelemetryEnabled{
		"Telemetry"sv,
		"bEnabled"sv,
		SettingDisplayCategory::kDiagnostics,
		false,
		std::addressof(lsTelemetryEnabled),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bTelemetryOperationProfiling{
		"Telemetry"sv,
		"bOperationProfiling"sv,
		SettingDisplayCategory::kDiagnostics,
		false,
		std::addressof(lsTelemetryOperationProfiling),
		SettingApplyTiming::kNextLaunch
	};

	U32Setting uTelemetrySampleMs{
		"Telemetry"sv,
		"uSampleMs"sv,
		SettingDisplayCategory::kDiagnostics,
		1000,
		std::addressof(lsTelemetrySampleMs),
		SettingApplyTiming::kNextLaunch,
		SettingNumericRange{ 1.0, std::nullopt }
	};

	U32Setting uTelemetryFrameRecordMs{
		"Telemetry"sv,
		"uFrameRecordMs"sv,
		SettingDisplayCategory::kDiagnostics,
		50,
		std::addressof(lsTelemetryFrameRecordMs),
		SettingApplyTiming::kNextLaunch,
		SettingNumericRange{ 1.0, std::nullopt }
	};

	BoolSetting bTelemetryCsv{
		"Telemetry"sv,
		"bCsv"sv,
		SettingDisplayCategory::kDiagnostics,
		false,
		std::addressof(lsTelemetryCsv),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bTelemetryPluginTiming{
		"Telemetry"sv,
		"bPluginTiming"sv,
		SettingDisplayCategory::kDiagnostics,
		false,
		std::addressof(lsTelemetryPluginTiming),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bTelemetryFormLoadTiming{
		"Telemetry"sv,
		"bFormLoadTiming"sv,
		SettingDisplayCategory::kDiagnostics,
		false,
		std::addressof(lsTelemetryFormLoadTiming),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bTelemetrySaveLoadTiming{
		"Telemetry"sv,
		"bSaveLoadTiming"sv,
		SettingDisplayCategory::kDiagnostics,
		false,
		std::addressof(lsTelemetrySaveLoadTiming),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bTelemetryFormTypeAudit{
		"Telemetry"sv,
		"bFormTypeAudit"sv,
		SettingDisplayCategory::kDiagnostics,
		false,
		std::addressof(lsTelemetryFormTypeAudit),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bTelemetryImageMemory{
		"Telemetry"sv,
		"bImageMemory"sv,
		SettingDisplayCategory::kDiagnostics,
		false,
		std::addressof(lsTelemetryImageMemory),
		SettingApplyTiming::kNextLaunch
	};

	BoolSetting bTelemetryImageSampling{
		"Telemetry"sv,
		"bImageSampling"sv,
		SettingDisplayCategory::kDiagnostics,
		false,
		std::addressof(lsTelemetryImageSampling),
		SettingApplyTiming::kNextLaunch
	};

	U32Setting uTelemetryImageSampleHz{
		"Telemetry"sv,
		"uImageSampleHz"sv,
		SettingDisplayCategory::kDiagnostics,
		100,
		std::addressof(lsTelemetryImageSampleHz),
		SettingApplyTiming::kNextLaunch,
		SettingNumericRange{ 10.0, 1000.0 }
	};
}

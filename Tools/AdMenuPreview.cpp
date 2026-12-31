// Shows Addictol's menu in dmui-preview, with stand-ins for the game.

#include <Core/AdLogControl.h>
#include <Core/AdPlugin.h>
#include <Core/Settings/AdSettingPersistence.h>
#include <Core/Settings/AdSettings.h>
#include <Menu/AdMenu.h>
#include <Modules/AdFacegenExceptions.h>
#include <Telemetry/AdTelemetryHub.h>
#include <Telemetry/AdVideoMemory.h>

#include <Windows.h>

#include <algorithm>

#undef ERROR

namespace Addictol
{
	using namespace std::literals;

	namespace
	{
		struct SampleModule final : Module
		{
			SampleModule(const char* a_name, const REX::TOML::Bool<>* a_option, ModuleOutcome a_outcome) :
				Module(a_name, a_option), outcome(a_outcome)
			{}

			[[nodiscard]] bool DoQuery() const noexcept override
			{
				if (outcome == ModuleOutcome::kSkipped)
					return SkipMismatch("the vertex buffer writes"sv);
				return outcome != ModuleOutcome::kFailedQuery;
			}

			[[nodiscard]] bool DoInstall(F4SE::MessagingInterface::Message*) noexcept override
			{
				return outcome != ModuleOutcome::kFailedInstall;
			}

			ModuleOutcome outcome;
		};

		// One reading per sample, enough to fill every telemetry page.
		class SampleMetrics final : public MetricSource, public SeriesSource
		{
		public:
			[[nodiscard]] std::span<const MetricDescriptor> Schema() const noexcept override
			{
				static constexpr std::array schema{
					MetricDescriptor{ "allocator.committed_bytes", Unit::kBytes },
					MetricDescriptor{ "allocator.live_blocks", Unit::kCount },
					MetricDescriptor{ "zlib.whole_count", Unit::kCount },
					MetricDescriptor{ "zlib.streaming_count", Unit::kCount },
					MetricDescriptor{ "zlib.bytes_out", Unit::kBytes },
					MetricDescriptor{ "zlib.bytes_in", Unit::kBytes },
					MetricDescriptor{ "references.handle_count", Unit::kCount },
					MetricDescriptor{ "references.handle_usage", Unit::kPercent },
					MetricDescriptor{ "audio.glitches", Unit::kCount },
					MetricDescriptor{ "audio.active_voices", Unit::kCount },
					MetricDescriptor{ "audio.total_voices", Unit::kCount },
					MetricDescriptor{ "audio.latency_samples", Unit::kCount },
					MetricDescriptor{ "audio.memory_bytes", Unit::kBytes }
				};
				return schema;
			}

			[[nodiscard]] size_t SeriesCapacity() const noexcept override { return kSeries.size(); }

		private:
			void Drain(std::span<MetricValue> a_out) noexcept override
			{
				static constexpr std::array values{ 734003200.0, 1204417.0, 412.0, 38.0, 96468992.0,
					31457280.0, 837210.0, 79.84, 3.0, 41.0, 96.0, 1056.0, 5242880.0 };
				for (size_t index = 0; index < a_out.size(); ++index)
					a_out[index] = { values[index], true };
			}

			[[nodiscard]] size_t DrainSeries(std::span<SeriesSample> a_out) noexcept override
			{
				return static_cast<size_t>(std::ranges::copy(kSeries, a_out.begin()).out - a_out.begin());
			}

			static constexpr std::array kSeries{
				SeriesSample{ "zlib.served.whole", "4096-16383", 188, 91220, 1887436 },
				SeriesSample{ "zlib.served.whole", "65536-262143", 97, 402118, 12582912 },
				SeriesSample{ "zlib.served.streaming", "262144+", 38, 911004, 81788928 },
				SeriesSample{ "zlib.served.thread", "main", 21, 18220, 720896 }
			};
		};

		std::vector<FacegenExceptionDraft> g_exceptions{
			{ "AnnoyingMarcyLong", "0x19FDC", std::nullopt },
			{ "OldLongfellow", "0x6E5B", "DLCCoast.esm" },
			{ "RemovedFollower", "0x800", "MissingFollower.esp" }
		};
		uint64_t g_exceptionRevision{ 1 };

		void AddSampleModules(ModuleManager& a_modules)
		{
			using enum ModuleOutcome;
			bFixesGreyMovie.SetValue(false);
			bPatchesHighResBloom.SetValue(false);
			for (const auto& [name, option, outcome] : {
					 std::tuple{ "Unaligned Load", &bFixesUnalignedLoad, kInstalled },
					 std::tuple{ "Escape Freeze", &bFixesEscapeFreeze, kInstalled },
					 std::tuple{ "Facegen", &bPatchesFacegen, kInstalled },
					 std::tuple{ "Grey Movie", &bFixesGreyMovie, kDisabled },
					 std::tuple{ "High Res Bloom", &bPatchesHighResBloom, kDisabled },
					 std::tuple{ "LibDeflate", &bPatchesLibDeflate, kInstalled },
					 std::tuple{ "Cell Init", &bFixesCellInit, kInstalled },
					 std::tuple{ "Memory Manager", &bPatchesMemoryManager, kFailedInstall },
					 std::tuple{ "Moon Rotation", &bFixesMoonRotation, kSkipped },
					 std::tuple{ "Safe Exit", &bFixesSafeExit, kInstalled } })
				a_modules.Register(std::make_shared<SampleModule>(name, option, outcome));
			a_modules.QueryLoadAll();
			a_modules.InstallLoadAll();
		}
	}

	bool Plugin::Init(const F4SE::LoadInterface*) { return true; }
	REL::Version Plugin::GameVersion() { return { 1, 11, 240, 0 }; }
	bool Plugin::PreloadInit(const F4SE::PreLoadInterface*) { return true; }

	std::vector<std::string> LoadedPluginNames()
	{
		return { "Fallout4.esm", "DLCRobot.esm", "DLCCoast.esm", "DLCNukaWorld.esm" };
	}

	// The preview has no game renderer to ask.
	bool Telemetry::ReadVideoMemory(uint64_t& a_used, uint64_t& a_budget) noexcept
	{
		a_used = 6871947674;
		a_budget = 15032385536;
		return true;
	}

	FacegenExceptionValidation ValidateFacegenException(
		const FacegenExceptionDraft& a_entry,
		std::span<const FacegenExceptionDraft> a_entries,
		std::optional<size_t> a_ignoredIndex) noexcept
	{
		using enum FacegenExceptionStatus;
		const auto fields = ValidateFacegenExceptionFields(a_entry, a_entries, a_ignoredIndex);
		if (!fields.Valid())
			return { false, kMalformedFormID, std::nullopt, "Check the name and the FormID." };
		if (!a_entry.pluginName)
			return { true, kResolved, fields.parsedFormID, "Resolved runtime FormID." };
		const auto plugins = LoadedPluginNames();
		const auto plugin = std::ranges::find_if(plugins, [&](const std::string& a_name) {
			return FacegenExceptionKeysEqual(a_name, *a_entry.pluginName);
		});
		if (plugin == plugins.end())
			return { false, kPluginNotFound, std::nullopt, "Plugin not loaded: " + *a_entry.pluginName };
		const auto index = static_cast<uint32_t>(plugin - plugins.begin());
		return { true, kResolved, (index << 24) | *fields.parsedFormID, "Resolved runtime FormID." };
	}

	FacegenExceptionSnapshot GetFacegenExceptionSnapshot()
	{
		FacegenExceptionSnapshot snapshot{ true, true, true, kFacegenPrimaryExceptions.size(), g_exceptionRevision, {} };
		for (size_t index = 0; index < g_exceptions.size(); ++index)
		{
			const auto& entry = g_exceptions[index];
			const auto validation = ValidateFacegenException(entry, g_exceptions, index);
			snapshot.effectiveExceptionCount += validation.valid;
			snapshot.entries.push_back({ entry.key, SerializeFacegenExceptionValue(entry.formID, entry.pluginName),
				entry.pluginName, validation.resolvedFormID, validation.status });
		}
		return snapshot;
	}

	FacegenExceptionOperationResult SaveFacegenExceptions(std::span<const FacegenExceptionDraft> a_entries) noexcept
	{
		g_exceptions.assign(a_entries.begin(), a_entries.end());
		++g_exceptionRevision;
		return { true, {} };
	}

	FacegenExceptionOperationResult ReloadFacegenExceptions() noexcept
	{
		++g_exceptionRevision;
		return { true, {} };
	}
}

// The preview calls this in place of F4SE's kPostPostLoad.
extern "C" __declspec(dllexport) void DMUI_LoadPreview()
{
	using namespace Addictol;
	InitializeSettings();
	LogControl::Install();
	bTelemetryEnabled.SetValue(true);
	uTelemetrySampleMs.SetValue(20);

	auto& modules = Plugin::GetSingleton()->GetModules();
	AddSampleModules(modules);
	(void)Telemetry::Hub().Register(std::make_shared<SampleMetrics>());
	Telemetry::Initialize(modules);
	// Pages read the first samples at once, so make some before they draw.
	for (uint32_t frame = 0; frame < 90; ++frame)
	{
		Telemetry::ObserveFrame();
		Sleep(frame % 30 == 0 ? 40 : 8 + frame % 5);
	}
	(void)Menu::Install();
}

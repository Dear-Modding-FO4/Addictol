#include <Core/AdClock.h>
#include <Menu/AdMenu.h>
#include <Menu/AdMenuPages.h>
#include <Menu/AdMenuTargets.h>
#include <Telemetry/AdTelemetryHub.h>

#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <vector>

namespace Addictol::Menu
{
	namespace
	{
		enum class TelemetryPanel : uint8_t
		{
			kOverview,
			kMemory,
			kDecompression,
			kStability,
			kAudio
		};

		struct TelemetryMetricGroup
		{
			// Literals: the prefix is also the table's id.
			const char* prefix;
			const char* heading;
			TelemetryPanel panel;
		};

		constexpr std::array kMetricGroups{
			TelemetryMetricGroup{ "process.", "$Menu_Telemetry_Group_Process", TelemetryPanel::kMemory },
			TelemetryMetricGroup{ "system.", "$Menu_Telemetry_Group_System", TelemetryPanel::kMemory },
			TelemetryMetricGroup{ "gpu.", "$Menu_Telemetry_Group_Gpu", TelemetryPanel::kMemory },
			TelemetryMetricGroup{ "allocator.", "$Menu_Telemetry_Group_Allocator", TelemetryPanel::kMemory },
			TelemetryMetricGroup{ "zlib.", "$Menu_Telemetry_Group_Zlib", TelemetryPanel::kDecompression },
			TelemetryMetricGroup{ "escape.", "$Menu_Telemetry_Group_Escape", TelemetryPanel::kStability },
			TelemetryMetricGroup{ "references.", "$Menu_Telemetry_Group_References", TelemetryPanel::kStability },
			TelemetryMetricGroup{ "modules.", "$Menu_Telemetry_Group_Modules", TelemetryPanel::kStability },
			TelemetryMetricGroup{ "plugin.", "$Menu_Telemetry_Group_Plugin", TelemetryPanel::kStability },
			TelemetryMetricGroup{ "esp.", "$Menu_Telemetry_Group_Esp", TelemetryPanel::kStability },
			TelemetryMetricGroup{ "audio.", "$Menu_Telemetry_Group_Audio", TelemetryPanel::kAudio }
		};

		constexpr std::array kOverviewMetrics{
			"frame.mean_ms"sv, "frame.max_ms"sv, "frame.min_ms"sv, "frame.max_offset_ms"sv,
			"process.working_set_bytes"sv, "gpu.vram_used_bytes"sv,
			"references.handle_usage"sv, "modules.install_failures"sv, "audio.glitches"sv
		};

		struct TelemetryMenuCache
		{
			TelemetrySnapshot current{};
			TelemetrySnapshot previous{};
			TelemetrySnapshot candidate{};
			TelemetryStats stats{};
			TelemetryCaptureStatus capture{};
			std::array<MetricValue, 120> history{};
			std::array<float, 120> frameTimes{};
			std::array<FrameRecord, 16> frameRecords{};
			size_t frameTimeCount{ 0 };
			size_t frameRecordCount{ 0 };
			uint64_t refreshedAtQpc{ 0 };
			uint64_t refreshTicks{ 0 };
			bool attempted{ false };
			bool hasData{ false };
		};

		TelemetryMenuCache& MenuCache()
		{
			static TelemetryMenuCache cache;
			return cache;
		}

		[[nodiscard]] size_t FindColumn(
			std::span<const MetricDescriptor> a_columns,
			std::string_view a_key) noexcept
		{
			for (size_t index = 0; index < a_columns.size(); ++index)
			{
				if (a_columns[index].key == a_key)
					return index;
			}
			return a_columns.size();
		}

		void RefreshCache() noexcept
		{
			auto& cache = MenuCache();
			const auto frequency = GetQpcFrequency();
			const auto now = ReadQpc();
			if (!ShouldRefreshPanel(
					cache.attempted,
					now,
					cache.refreshedAtQpc,
					frequency,
					RefreshMs()))
				return;

			const auto start = ReadQpc();
			const auto& hub = Telemetry::Hub();
			if (hub.CopyLatest(cache.candidate) &&
				(!cache.hasData ||
					cache.candidate.sequence != cache.current.sequence))
			{
				std::swap(cache.previous, cache.current);
				std::swap(cache.current, cache.candidate);
				cache.hasData = true;

				const auto columns = hub.Columns();
				const auto frameColumn = FindColumn(columns, "frame.mean_ms"sv);
				cache.frameTimeCount = 0;
				if (frameColumn < columns.size())
				{
					const auto count =
						hub.CopyMetricHistory(frameColumn, cache.history);
					for (size_t index = 0; index < count; ++index)
					{
						if (cache.history[index].valid)
						{
							cache.frameTimes[cache.frameTimeCount++] =
								static_cast<float>(cache.history[index].value);
						}
					}
				}
			}
			cache.stats = hub.Stats();
			cache.capture = {};
			(void)hub.CopyCaptureStatus(cache.capture);
			cache.frameRecordCount = hub.CopyFrameRecords(cache.frameRecords);

			const auto finish = ReadQpc();
			cache.refreshedAtQpc = finish;
			cache.refreshTicks = finish > start ? finish - start : 0;
			cache.attempted = true;
		}

		[[nodiscard]] constexpr bool IsCumulative(std::string_view a_key) noexcept
		{
			return a_key.starts_with("escape."sv) ||
				a_key.starts_with("modules."sv) ||
				a_key.starts_with("profile."sv) ||
				a_key == "audio.glitches"sv;
		}

		[[nodiscard]] MetricValue IntervalDelta(
			size_t a_index,
			std::string_view a_key) noexcept
		{
			const auto& cache = MenuCache();
			if (!IsCumulative(a_key) ||
				!cache.previous.sequence ||
				cache.previous.sequence + 1 != cache.current.sequence ||
				a_index >= cache.previous.values.size() ||
				a_index >= cache.current.values.size())
				return {};

			const auto current = cache.current.values[a_index];
			const auto previous = cache.previous.values[a_index];
			if (!current.valid || !previous.valid || current.value < previous.value)
				return {};
			return { current.value - previous.value, true };
		}

		[[nodiscard]] std::string FormatBytes(double a_bytes)
		{
			static constexpr std::array units{ "B"sv, "KiB"sv, "MiB"sv, "GiB"sv, "TiB"sv };
			size_t unit{ 0 };
			while (a_bytes >= 1024.0 && unit + 1 < units.size())
			{
				a_bytes /= 1024.0;
				++unit;
			}
			return std::format("{:.{}f} {}", a_bytes, unit ? 2 : 0, units[unit]);
		}

		[[nodiscard]] std::string FormatValue(double a_value, Unit a_unit)
		{
			switch (a_unit)
			{
			case Unit::kBytes:
				return FormatBytes(a_value);
			case Unit::kPercent:
				return std::format("{:.2f}%", a_value);
			case Unit::kMilliseconds:
				return std::format("{:.3f} ms", a_value);
			default:
				return std::format("{:.0f}", a_value);
			}
		}

		struct MetricRow
		{
			std::string_view label;
			// Empty while there is no valid sample.
			std::string value;
			std::optional<double> usagePercent;
			std::string change;
		};

		[[nodiscard]] MetricRow MakeRow(size_t a_index, const MetricDescriptor& a_column, std::string_view a_label)
		{
			const auto& values = MenuCache().current.values;
			MetricRow row{ .label = a_label };
			if (a_index >= values.size() || !values[a_index].valid)
				return row;
			row.value = FormatValue(values[a_index].value, a_column.unit);
			if (a_column.unit == Unit::kPercent)
				row.usagePercent = values[a_index].value;
			else if (const auto delta = IntervalDelta(a_index, a_column.key); delta.valid)
				row.change = std::format("+{:.0f}", delta.value);
			return row;
		}

		[[nodiscard]] MetricRow MakeFpsRow(std::span<const MetricDescriptor> a_columns)
		{
			const auto& current = MenuCache().current;
			const auto index = FindColumn(a_columns, "frame.count"sv);
			MetricRow row{ .label = "frame.fps"sv };
			if (index < current.values.size() && current.values[index].valid && current.intervalMs > 0.0)
				row.value = std::format("{:.2f} fps", current.values[index].value * 1000.0 / current.intervalMs);
			return row;
		}

		void DrawOptionalText(std::string_view a_text)
		{
			ui::Text(a_text.empty() ? "-"sv : a_text, { .tone = a_text.empty() ? Tone::kMuted : Tone::kInherit });
		}

		void DrawMetricTable(dmui::CStr a_id, std::span<const MetricRow> a_rows)
		{
			if (ui::Table table{ a_id, { .columns = {
					{ .label = "$Menu_Telemetry_Column_Metric", .cell = ui::Fill(3) },
					{ .label = "$Menu_Telemetry_Column_Value", .cell = ui::Fill(2) },
					{ .label = "$Menu_Telemetry_Column_ChangeUsage", .cell = ui::Fill(2) } } } })
			{
				for (const auto& row : a_rows)
				{
					table.Next();
					ui::Text(row.label);
					table.Next();
					DrawOptionalText(row.value);
					table.Next();
					if (!row.usagePercent)
					{
						ui::Text(row.change);
						continue;
					}
					const auto tone = *row.usagePercent >= 90.0 ? Tone::kError :
						*row.usagePercent >= 75.0 ? Tone::kWarning : Tone::kAccentMuted;
					ui::ProgressBar(static_cast<float>(std::clamp(*row.usagePercent / 100.0, 0.0, 1.0)), { .tone = tone });
				}
			}
		}

		void DrawOverviewMetrics()
		{
			const auto columns = Telemetry::Hub().Columns();
			std::vector rows{ MakeFpsRow(columns) };
			for (size_t index = 0; index < columns.size(); ++index)
			{
				if (std::ranges::contains(kOverviewMetrics, columns[index].key))
					rows.push_back(MakeRow(index, columns[index], columns[index].key));
			}
			if (ui::Section section{ "metrics", { .title = "$Menu_Telemetry_KeyMetricsHeader", .icon = "gauge" } })
				DrawMetricTable("overview", rows);
		}

		// False when no source of the group is running.
		bool DrawMetricGroup(const TelemetryMetricGroup& a_group)
		{
			const std::string_view prefix{ a_group.prefix };
			const auto columns = Telemetry::Hub().Columns();
			std::vector<MetricRow> rows;
			for (size_t index = 0; index < columns.size(); ++index)
			{
				if (columns[index].key.starts_with(prefix))
					rows.push_back(MakeRow(index, columns[index], columns[index].key.substr(prefix.size())));
			}
			if (rows.empty())
				return false;
			if (ui::Section section{ a_group.prefix, { .title = a_group.heading, .icon = "none" } })
				DrawMetricTable("metrics", rows);
			return true;
		}

		void DrawFrameHistory()
		{
			const auto& cache = MenuCache();
			if (ui::Section section{ "history", { .title = "$Menu_Telemetry_FrameHistoryHeader", .icon = "chart-line" } })
			{
				const std::span samples{ cache.frameTimes.data(), cache.frameTimeCount };
				if (samples.empty())
				{
					ui::Text("$Menu_Telemetry_NoFrameSamples", { .tone = Tone::kMuted });
					return;
				}
				// The headroom keeps the tallest frame off the overlay text.
				ui::Plot("frame-time", samples,
					{ .max = std::ranges::max(samples) * 1.25f, .heightUnits = 6, .overlayText = "$Menu_Telemetry_MeanFrameTimeLabel" });
			}
		}

		void DrawFrameRecords()
		{
			const auto& cache = MenuCache();
			if (ui::Section section{ "records", { .title = "$Menu_Telemetry_FrameRecordsHeader", .icon = "timer" } })
			{
				if (!cache.frameRecordCount)
				{
					ui::Text("$Menu_Telemetry_NoFrameRecords", { .tone = Tone::kMuted });
					return;
				}
				if (ui::Table table{ "records", { .columns = {
						{ .label = "$Menu_Telemetry_Column_QpcTime" },
						{ .label = "$Menu_Telemetry_Column_FrameTime" } } } })
				{
					const auto frequency = static_cast<double>(GetQpcFrequency());
					for (const auto& record : std::span{ cache.frameRecords.data(), cache.frameRecordCount })
					{
						table.Next();
						ui::Text(std::format("{:.3f} s", frequency > 0.0 ? static_cast<double>(record.qpc) / frequency : 0.0));
						table.Next();
						ui::Text(FormatValue(static_cast<double>(record.durationUs) / 1000.0, Unit::kMilliseconds));
					}
				}
			}
		}

		void SortSeries(std::vector<const SeriesSample*>& a_rows, uint32_t a_column, bool a_descending)
		{
			const auto sortBy = [&](auto a_member) {
				if (a_descending)
					std::ranges::stable_sort(a_rows, std::ranges::greater{}, a_member);
				else
					std::ranges::stable_sort(a_rows, std::ranges::less{}, a_member);
			};
			switch (a_column)
			{
			case 0:
				return sortBy(&SeriesSample::series);
			case 1:
				return sortBy(&SeriesSample::bucket);
			case 2:
				return sortBy(&SeriesSample::calls);
			case 3:
				return sortBy(&SeriesSample::ticks);
			default:
				return sortBy(&SeriesSample::bytes);
			}
		}

		bool DrawSeries()
		{
			std::vector<const SeriesSample*> rows;
			for (const auto& sample : MenuCache().current.series)
			{
				if (sample.calls || sample.ticks || sample.bytes)
					rows.push_back(&sample);
			}
			if (rows.empty())
				return false;
			if (ui::Section section{ "series", { .title = "$Menu_Telemetry_SeriesHeader", .icon = "none" } })
			{
				if (ui::Table table{ "series", { .sortable = true, .sortClearable = true, .columns = {
						{ .label = "$Menu_Telemetry_Column_Series", .cell = ui::Fill(2) },
						{ .label = "$Menu_Telemetry_Column_Bucket", .cell = ui::Fill(2) },
						{ .label = "$Menu_Telemetry_Column_Calls", .descending = true },
						{ .label = "$Menu_Telemetry_Column_Ticks", .descending = true },
						{ .label = "$Menu_Telemetry_Column_Bytes", .descending = true } } } })
				{
					if (const auto column = table.SortColumn())
						SortSeries(rows, *column, table.SortDescending());
					for (const auto* const row : rows)
					{
						table.Next();
						ui::Text(row->series);
						table.Next();
						ui::Text(row->bucket);
						table.Next();
						ui::Text(std::to_string(row->calls));
						table.Next();
						ui::Text(std::to_string(row->ticks));
						table.Next();
						ui::Text(FormatBytes(static_cast<double>(row->bytes)));
					}
				}
			}
			return true;
		}

		[[nodiscard]] const char* CaptureLabel(TelemetryCaptureState a_state) noexcept
		{
			switch (a_state)
			{
			case TelemetryCaptureState::kActive:
				return "$Menu_Telemetry_CaptureActive";
			case TelemetryCaptureState::kComplete:
				return "$Menu_Telemetry_CaptureComplete";
			case TelemetryCaptureState::kIncomplete:
				return "$Menu_Telemetry_CaptureIncomplete";
			default:
				return "$Menu_Telemetry_CaptureDisabled";
			}
		}

		void DrawOverviewStatus()
		{
			const auto& cache = MenuCache();
			const auto& stats = cache.stats;
			ui::Text(Format("$Menu_Telemetry_StatusSample", cache.current.sequence,
				std::format("{:.3f}", cache.current.intervalMs), std::format("{:.3f}", cache.current.latenessMs)));
			ui::Text(Format("$Menu_Telemetry_StatusRing",
				stats.overwrittenSamples, stats.skippedSamples, stats.frameRecordOverflows));
			if (!stats.operationProfilingEnabled)
				return;

			const auto state = [](bool a_on) {
				return Client().Translate(a_on ? "$Menu_Common_On" : "$Menu_Common_Off");
			};
			const auto& profile = stats.operationProfile;
			ui::Text(Format("$Menu_Telemetry_StatusMode", state(stats.ordinaryTelemetryEnabled),
				state(stats.operationProfilingEnabled), Client().Translate(CaptureLabel(cache.capture.state))));
			ui::Text(Format("$Menu_Telemetry_StatusProfile1",
				profile[OperationProfileQuality::kAcceptedRecords],
				profile[OperationProfileQuality::kCapacityDrops],
				profile[OperationProfileQuality::kAdmissionContentionDrops] +
					profile[OperationProfileQuality::kPublicationContentionDrops],
				profile[OperationProfileQuality::kStaleTokens],
				profile[OperationProfileQuality::kUnfinishedOperations]));
			ui::Text(Format("$Menu_Telemetry_StatusProfile2",
				profile[OperationProfileQuality::kInvalidResults],
				profile[OperationProfileQuality::kProducerCapacityDrops]));
		}

		void DrawOverview()
		{
			DrawOverviewStatus();
			DrawFrameHistory();
			DrawOverviewMetrics();
			DrawFrameRecords();
		}

		void DrawGroups(TelemetryPanel a_panel)
		{
			auto drawn = false;
			for (const auto& group : kMetricGroups)
			{
				if (group.panel == a_panel)
					drawn |= DrawMetricGroup(group);
			}
			if (a_panel == TelemetryPanel::kDecompression)
				drawn |= DrawSeries();
			if (!drawn)
				ui::Text("$Menu_Telemetry_NoSources", { .tone = Tone::kMuted, .wrap = true });
		}

		template <TelemetryPanel Panel>
		void DrawPanel()
		{
			RefreshCache();
			if (!MenuCache().hasData)
				ui::Text("$Menu_Telemetry_WaitingFirstSample", { .tone = Tone::kMuted });
			else if constexpr (Panel == TelemetryPanel::kOverview)
				DrawOverview();
			else
				DrawGroups(Panel);
			DrawRefreshFooter(MenuCache().refreshTicks);
		}
	}

	void AddTelemetryPages()
	{
		// The hub has no columns when telemetry is off or failed to start.
		if (Telemetry::Hub().Columns().empty())
			return;
		if (!Client().AddFrameObserver(&Telemetry::ObserveFrame))
			LogRefused("telemetry frame observer"sv);
		AddPage({ .id = "overview", .name = "$Menu_Telemetry_Page_Overview", .category = kDiagnosticsCategory,
			.summary = "$Menu_Telemetry_Page_OverviewSummary", .icon = "chart-line" },
			&DrawPanel<TelemetryPanel::kOverview>);
		AddPage({ .id = "memory", .name = "$Menu_Telemetry_Page_Memory", .category = kDiagnosticsCategory,
			.summary = "$Menu_Telemetry_Page_MemorySummary", .icon = "memory", .sortKey = 10 },
			&DrawPanel<TelemetryPanel::kMemory>);
		AddPage({ .id = "decompression", .name = "$Menu_Telemetry_Page_Decompression", .category = kDiagnosticsCategory,
			.summary = "$Menu_Telemetry_Page_DecompressionSummary", .icon = "archive", .sortKey = 20 },
			&DrawPanel<TelemetryPanel::kDecompression>);
		AddPage({ .id = "stability", .name = "$Menu_Telemetry_Page_Stability", .category = kDiagnosticsCategory,
			.summary = "$Menu_Telemetry_Page_StabilitySummary", .icon = "shield-check", .sortKey = 30 },
			&DrawPanel<TelemetryPanel::kStability>);
		AddPage({ .id = "audio", .name = "$Menu_Telemetry_Page_Audio", .category = kDiagnosticsCategory,
			.summary = "$Menu_Telemetry_Page_AudioSummary", .icon = "speaker-high", .sortKey = 40 },
			&DrawPanel<TelemetryPanel::kAudio>);
	}
}

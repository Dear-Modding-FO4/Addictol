#include <Core/AdClock.h>
#include <Menu/AdMenu.h>
#include <Telemetry/AdTelemetryHub.h>
#include <Menu/AdMenuTelemetry.h>
#include <Menu/AdMenuFormatting.h>
#include <Menu/AdMenuTable.h>

#include <DearModdingUI/UI.h>

#include <array>
#include <cfloat>

namespace Addictol
{
	namespace
	{
		using namespace MenuUi;
		using Menu::FormatTranslated;
		using Menu::ReportPresentationResult;
		using Menu::Translate;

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
			auto& s_cache = MenuCache();
			const auto frequency = Addictol::GetQpcFrequency();
			const auto now = Addictol::ReadQpc();
			if (!ShouldRefreshPanel(
					s_cache.attempted,
					now,
					s_cache.refreshedAtQpc,
					frequency,
					Menu::RefreshMs()))
				return;

			const auto start = Addictol::ReadQpc();
			const auto& hub = Telemetry::Hub();
			if (hub.CopyLatest(s_cache.candidate) &&
				(!s_cache.hasData ||
					s_cache.candidate.sequence != s_cache.current.sequence))
			{
				std::swap(s_cache.previous, s_cache.current);
				std::swap(s_cache.current, s_cache.candidate);
				s_cache.hasData = true;

				const auto columns = hub.Columns();
				const auto frameColumn = FindColumn(columns, "frame.mean_ms"sv);
				s_cache.frameTimeCount = 0;
				if (frameColumn < columns.size())
				{
					const auto count =
						hub.CopyMetricHistory(frameColumn, s_cache.history);
					for (size_t index = 0; index < count; ++index)
					{
						if (s_cache.history[index].valid)
						{
							s_cache.frameTimes[s_cache.frameTimeCount++] =
								static_cast<float>(s_cache.history[index].value);
						}
					}
				}
			}
			s_cache.stats = hub.Stats();
			s_cache.capture = {};
			(void)hub.CopyCaptureStatus(s_cache.capture);
			s_cache.frameRecordCount = hub.CopyFrameRecords(s_cache.frameRecords);

			const auto finish = Addictol::ReadQpc();
			s_cache.refreshedAtQpc = finish;
			s_cache.refreshTicks = finish > start ? finish - start : 0;
			s_cache.attempted = true;
		}

		[[nodiscard]] MetricValue IntervalDelta(
			size_t a_index,
			std::string_view a_key) noexcept
		{
			const auto& s_cache = MenuCache();
			if (!IsCumulativeTelemetryMetric(a_key) ||
				!s_cache.previous.sequence ||
				s_cache.previous.sequence + 1 != s_cache.current.sequence ||
				a_index >= s_cache.previous.values.size() ||
				a_index >= s_cache.current.values.size())
				return {};

			const auto current = s_cache.current.values[a_index];
			const auto previous = s_cache.previous.values[a_index];
			if (!current.valid || !previous.valid || current.value < previous.value)
				return {};
			return { current.value - previous.value, true };
		}

		void DrawDisplay(const TelemetryValueDisplay& a_display) noexcept
		{
			ReportPresentationResult(dmui::DrawStyledText(
				Menu::Client(), a_display.Text(),
				a_display.valid ? Menu::kBodyText : Menu::kMutedText));
		}

		void DrawMetricRow(
			size_t a_index,
			std::string_view a_label,
			std::span<const MetricDescriptor> a_columns) noexcept
		{
			const auto& s_cache = MenuCache();
			const auto& descriptor = a_columns[a_index];
			const auto value = a_index < s_cache.current.values.size() ?
				s_cache.current.values[a_index] : MetricValue{};
			const auto display = FormatTelemetryValue(value, descriptor.unit);

			dmui::ui::TableNextRow();
			(void)dmui::ui::TableNextColumn();
			dmui::ui::TextUnformatted(a_label.data(), a_label.data() + a_label.size());
			(void)dmui::ui::TableNextColumn();
			DrawDisplay(display);
			(void)dmui::ui::TableNextColumn();
			if (display.progress)
			{
				const auto color = display.fraction >= 0.9f ?
					dmui::ToUIVec4(Menu::ThemeColors().error) :
					display.fraction >= 0.75f ?
						dmui::ToUIVec4(Menu::ThemeColors().warning) :
						dmui::ToUIVec4(Menu::ThemeColors().accentMuted);
				dmui::ui::PushStyleColor(dmui::ui::Color::kPlotHistogram, color);
				dmui::ui::ProgressBar(display.fraction, dmui::ui::Vec2(-FLT_MIN, 0.0f), "");
				dmui::ui::PopStyleColor();
			}
			else if (IsCumulativeTelemetryMetric(descriptor.key))
			{
				const auto delta = IntervalDelta(a_index, descriptor.key);
				if (delta.valid)
					ReportPresentationResult(dmui::DrawStyledText(
						Menu::Client(), Print("+%.0f", delta.value), Menu::kBodyText));
				else
					ReportPresentationResult(dmui::DrawStyledText(Menu::Client(), "-", Menu::kMutedText));
			}
		}

		void DrawFpsRow(std::span<const MetricDescriptor> a_columns) noexcept
		{
			const auto& s_cache = MenuCache();
			const auto index = FindColumn(a_columns, "frame.count"sv);
			const auto valid = index < a_columns.size() &&
				index < s_cache.current.values.size() &&
				s_cache.current.values[index].valid &&
				s_cache.current.intervalMs > 0.0;

			dmui::ui::TableNextRow();
			(void)dmui::ui::TableNextColumn();
			dmui::ui::TextUnformatted("frame.fps");
			(void)dmui::ui::TableNextColumn();
			if (valid)
			{
				ReportPresentationResult(dmui::DrawStyledText(Menu::Client(), Print(
					"%.2f fps",
					s_cache.current.values[index].value * 1000.0 /
						s_cache.current.intervalMs), Menu::kBodyText));
			}
			else
				ReportPresentationResult(dmui::DrawStyledText(Menu::Client(), "-", Menu::kMutedText));
			(void)dmui::ui::TableNextColumn();
		}

		template<class Label>
		void DrawMetricTable(const char* a_id, Label&& a_label, bool a_fps = false) noexcept
		{
			constexpr auto flags =
				dmui::ui::TableFlags::kResizable | dmui::ui::TableFlags::kRowBg |
				dmui::ui::TableFlags::kBordersInner | dmui::ui::TableFlags::kBordersOuter;
			if (!dmui::ui::BeginTable(a_id, 3, flags))
				return;

			dmui::ui::TableSetupColumn(
				Translate("$Menu_Telemetry_Column_Metric", "Metric"),
				dmui::ui::TableColumnFlags::kWidthStretch,
				0.52f);
			dmui::ui::TableSetupColumn(
				Translate("$Menu_Telemetry_Column_Value", "Value"),
				dmui::ui::TableColumnFlags::kWidthFixed,
				150.0f);
			dmui::ui::TableSetupColumn(
				Translate("$Menu_Telemetry_Column_ChangeUsage", "Change / usage"),
				dmui::ui::TableColumnFlags::kWidthStretch,
				0.30f);
			dmui::ui::TableHeadersRow();
			const auto columns = Telemetry::Hub().Columns();
			if (a_fps)
				DrawFpsRow(columns);
			for (size_t index = 0; index < columns.size(); ++index)
			{
				const auto label = a_label(columns[index].key);
				if (!label.empty())
					DrawMetricRow(index, label, columns);
			}
			dmui::ui::EndTable();
		}

		void DrawOverviewMetrics() noexcept
		{
			ReportPresentationResult(dmui::DrawStyledText(
				Menu::Client(),
				Translate("$Menu_Telemetry_KeyMetricsHeader", "Key metrics"),
				Menu::kHeadingText));
			DrawMetricTable(
				"TelemetryOverviewMetrics",
				[](std::string_view a_key) noexcept {
					for (const auto key : kTelemetryOverviewMetrics)
					{
						if (a_key == key)
							return key;
					}
					return ""sv;
				},
				true);
		}

		void DrawMetricGroup(const TelemetryMetricGroup& a_group) noexcept
		{
			const auto heading = a_group.headingKey ?
				Translate(a_group.headingKey, a_group.heading) :
				a_group.heading.data();
			ReportPresentationResult(dmui::DrawStyledText(
				Menu::Client(), heading, Menu::kHeadingText));
			DrawMetricTable(
				a_group.prefix.data(),
				[&a_group](std::string_view a_key) noexcept {
					return a_key.starts_with(a_group.prefix) ?
						TelemetryMetricLabel(a_key) : ""sv;
				});
		}

		void DrawFrameHistory() noexcept
		{
			const auto& s_cache = MenuCache();
			ReportPresentationResult(dmui::DrawStyledText(
				Menu::Client(),
				Translate("$Menu_Telemetry_FrameHistoryHeader", "Frame time history"),
				Menu::kHeadingText));
			if (!s_cache.frameTimeCount)
			{
				ReportPresentationResult(dmui::DrawStyledText(
					Menu::Client(),
					Translate("$Menu_Telemetry_NoFrameSamples", "No valid frame-time samples are available."),
					Menu::kMutedText));
				return;
			}
			dmui::ui::PlotLines(
				"##TelemetryFrameTime",
				s_cache.frameTimes.data(),
				static_cast<int>(s_cache.frameTimeCount),
				0,
				Translate("$Menu_Telemetry_MeanFrameTimeLabel", "Mean frame time (ms)"),
				FLT_MAX,
				FLT_MAX,
				dmui::ui::Vec2(0.0f, 100.0f));
		}

		void DrawFrameRecords() noexcept
		{
			const auto& s_cache = MenuCache();
			ReportPresentationResult(dmui::DrawStyledText(
				Menu::Client(),
				Translate("$Menu_Telemetry_FrameRecordsHeader", "Recent frame records"),
				Menu::kHeadingText));
			if (!s_cache.frameRecordCount)
			{
				ReportPresentationResult(dmui::DrawStyledText(
					Menu::Client(),
					Translate("$Menu_Telemetry_NoFrameRecords", "No frame has crossed the recording threshold."),
					Menu::kMutedText));
				return;
			}
			const auto style = Menu::StyleMetrics();
			if (!style)
				return;
			const auto tableHeight =
				dmui::ui::GetTextLineHeightWithSpacing() *
					static_cast<float>(s_cache.frameRecords.size() + 1) +
				style->cellPadding.y * 2.0f;
			if (!dmui::ui::BeginTable(
					"TelemetryFrameRecords",
					2,
					Menu::kDiagnosticTableFlags,
					dmui::ui::Vec2(0.0f, tableHeight)))
				return;
			dmui::ui::TableSetupColumn(
				Translate("$Menu_Telemetry_Column_QpcTime", "QPC time"),
				dmui::ui::TableColumnFlags::kWidthStretch);
			dmui::ui::TableSetupColumn(
				Translate("$Menu_Telemetry_Column_FrameTime", "Frame time"),
				dmui::ui::TableColumnFlags::kWidthFixed);
			dmui::ui::TableHeadersRow();
			const auto frequency = Addictol::GetQpcFrequency();
			for (size_t index = 0; index < s_cache.frameRecordCount; ++index)
			{
				const auto& record = s_cache.frameRecords[index];
				const auto seconds = frequency ?
					static_cast<double>(record.qpc) / static_cast<double>(frequency) : 0.0;
				dmui::ui::TableNextRow();
				(void)dmui::ui::TableNextColumn();
				ReportPresentationResult(dmui::DrawStyledText(
					Menu::Client(), Print("%.3f s", seconds), Menu::kBodyText));
				(void)dmui::ui::TableNextColumn();
				ReportPresentationResult(dmui::DrawStyledText(
					Menu::Client(), FormatMs(static_cast<double>(record.durationUs) / 1000.0),
					Menu::kBodyText));
			}
			dmui::ui::EndTable();
		}

		void DrawSeries() noexcept
		{
			const auto& s_cache = MenuCache();
			dmui::ui::PanelScope panel{
				"TelemetrySeriesPanel", { 0.0f, 260.0f }, dmui::ui::PanelFlags::kScrollable };
			if (!panel)
				return;
			ReportPresentationResult(dmui::DrawStyledText(
				Menu::Client(),
				Translate("$Menu_Telemetry_SeriesHeader", "Series"),
				Menu::kHeadingText));
			if (!dmui::ui::BeginTable(
					"TelemetrySeries", 5, Menu::SortableTableFlags(Menu::kStaticDiagnosticTableFlags)))
				return;
			constexpr auto kCountColumn =
				dmui::ui::TableColumnFlags::kWidthFixed |
				dmui::ui::TableColumnFlags::kPreferSortDescending;
			dmui::ui::TableSetupColumn(
				Translate("$Menu_Telemetry_Column_Series", "Series"),
				dmui::ui::TableColumnFlags::kWidthStretch);
			dmui::ui::TableSetupColumn(
				Translate("$Menu_Telemetry_Column_Bucket", "Bucket"),
				dmui::ui::TableColumnFlags::kWidthStretch);
			dmui::ui::TableSetupColumn(
				Translate("$Menu_Telemetry_Column_Calls", "Calls"),
				kCountColumn);
			dmui::ui::TableSetupColumn(
				Translate("$Menu_Telemetry_Column_Ticks", "Ticks"),
				kCountColumn);
			dmui::ui::TableSetupColumn(
				Translate("$Menu_Telemetry_Column_Bytes", "Bytes"),
				kCountColumn);
			dmui::ui::TableHeadersRow();

			std::vector<const SeriesSample*> rows;
			for (const auto& sample : s_cache.current.series)
			{
				if (sample.calls || sample.ticks || sample.bytes)
					rows.push_back(&sample);
			}
			Menu::SortTableRows(rows, [](int32_t a_column, const SeriesSample& a_lhs, const SeriesSample& a_rhs) -> std::weak_ordering {
				switch (a_column)
				{
				case 1:
					return a_lhs.bucket <=> a_rhs.bucket;
				case 2:
					return a_lhs.calls <=> a_rhs.calls;
				case 3:
					return a_lhs.ticks <=> a_rhs.ticks;
				case 4:
					return a_lhs.bytes <=> a_rhs.bytes;
				default:
					return a_lhs.series <=> a_rhs.series;
				}
			});
			for (const auto* row : rows)
			{
				const auto& sample = *row;
				dmui::ui::TableNextRow();
				(void)dmui::ui::TableNextColumn();
				dmui::ui::TextUnformatted(
					sample.series.data(), sample.series.data() + sample.series.size());
				(void)dmui::ui::TableNextColumn();
				dmui::ui::TextUnformatted(
					sample.bucket.data(), sample.bucket.data() + sample.bucket.size());
				(void)dmui::ui::TableNextColumn();
				ReportPresentationResult(dmui::DrawStyledText(
					Menu::Client(), FormatCount(sample.calls), Menu::kBodyText));
				(void)dmui::ui::TableNextColumn();
				ReportPresentationResult(dmui::DrawStyledText(
					Menu::Client(), FormatCount(sample.ticks), Menu::kBodyText));
				(void)dmui::ui::TableNextColumn();
				ReportPresentationResult(dmui::DrawStyledText(
					Menu::Client(), FormatBytes(sample.bytes), Menu::kBodyText));
			}
			dmui::ui::EndTable();
		}

		void DrawOverviewStatus() noexcept
		{
			const auto& s_cache = MenuCache();
			if (s_cache.stats.operationProfilingEnabled)
			{
				const auto captureState = [&]() noexcept -> const char* {
					switch (s_cache.capture.state)
					{
					case TelemetryCaptureState::kActive:
						return Translate("$Menu_Telemetry_CaptureActive", "active");
					case TelemetryCaptureState::kComplete:
						return Translate("$Menu_Telemetry_CaptureComplete", "complete");
					case TelemetryCaptureState::kIncomplete:
						return Translate("$Menu_Telemetry_CaptureIncomplete", "incomplete");
					default:
						return Translate("$Menu_Telemetry_CaptureDisabled", "disabled");
					}
				}();
				const auto modeText = FormatTranslated(
					"$Menu_Telemetry_StatusMode",
					"Mode telemetry {}  profiling {}  capture {}",
					{
						s_cache.stats.ordinaryTelemetryEnabled ?
							Translate("$Menu_Common_On", "on") :
							Translate("$Menu_Common_Off", "off"),
						s_cache.stats.operationProfilingEnabled ?
							Translate("$Menu_Common_On", "on") :
							Translate("$Menu_Common_Off", "off"),
						captureState
					});
				dmui::ui::TextUnformatted(modeText.c_str());
			}

			const auto sampleText = FormatTranslated(
				"$Menu_Telemetry_StatusSample",
				"Sample {}  interval {} ms  late {} ms",
				{
					FormatCount(s_cache.current.sequence),
					Print("%.3f", s_cache.current.intervalMs),
					Print("%.3f", s_cache.current.latenessMs)
				});
			dmui::ui::TextUnformatted(sampleText.c_str());

			const auto ringText = FormatTranslated(
				"$Menu_Telemetry_StatusRing",
				"Ring overwrites {}  skipped {}  frame-record overflows {}",
				{
					FormatCount(s_cache.stats.overwrittenSamples),
					FormatCount(s_cache.stats.skippedSamples),
					FormatCount(s_cache.stats.frameRecordOverflows)
				});
			dmui::ui::TextUnformatted(ringText.c_str());

			if (s_cache.stats.operationProfilingEnabled)
			{
				const auto& profile = s_cache.stats.operationProfile;
				const auto profileLine1 = FormatTranslated(
					"$Menu_Telemetry_StatusProfile1",
					"Profile accepted {}  capacity {}  contention {}  stale {}  unfinished {}",
					{
						FormatCount(profile[OperationProfileQuality::kAcceptedRecords]),
						FormatCount(profile[OperationProfileQuality::kCapacityDrops]),
						FormatCount(
							profile[OperationProfileQuality::kAdmissionContentionDrops] +
							profile[OperationProfileQuality::kPublicationContentionDrops]),
						FormatCount(profile[OperationProfileQuality::kStaleTokens]),
						FormatCount(profile[OperationProfileQuality::kUnfinishedOperations])
					});
				dmui::ui::TextUnformatted(profileLine1.c_str());

				const auto profileLine2 = FormatTranslated(
					"$Menu_Telemetry_StatusProfile2",
					"Profile invalid results {}  producer-capacity drops {}",
					{
						FormatCount(profile[OperationProfileQuality::kInvalidResults]),
						FormatCount(profile[OperationProfileQuality::kProducerCapacityDrops])
					});
				dmui::ui::TextUnformatted(profileLine2.c_str());
			}
		}
	}

	void DrawMenuTelemetryPanel(void* a_context) noexcept
	{
		const auto& panel = *static_cast<const TelemetryPanelDefinition*>(a_context);
		RefreshCache();
		const auto& s_cache = MenuCache();

		// КАКОЙ В ЭТОМ СМЫСЛ? ВЕРОЯТНО ДРЕВНИЙ КОД
		// 
		//ReportPresentationResult(dmui::DrawStyledText(
		//	Menu::Client(), Translate(panel.page.displayName, panel.page.displayName), { .fontRole = DMUI_FONT_ROLE_TITLE }));
		//ReportPresentationResult(dmui::DrawStyledText(
		//	Menu::Client(), Translate(panel.page.summary, panel.page.summary), Menu::kMutedText));
		//dmui::ui::Separator();
		if (!s_cache.hasData)
		{
			ReportPresentationResult(dmui::DrawStyledText(
				Menu::Client(),
				Translate("$Menu_Telemetry_WaitingFirstSample", "Waiting for the first sample."),
				Menu::kMutedText));
			Menu::DrawRefreshFooter(s_cache.refreshTicks);
			return;
		}

		if (panel.panel == TelemetryPanel::kOverview)
		{
			DrawOverviewStatus();
			dmui::ui::Spacing();
			DrawFrameHistory();
			dmui::ui::Spacing();
			DrawOverviewMetrics();
			dmui::ui::Spacing();
			DrawFrameRecords();
		}
		else
		{
			for (const auto& group : kTelemetryMetricGroups)
			{
				if (group.panel != panel.panel)
					continue;
				DrawMetricGroup(group);
				dmui::ui::Spacing();
			}
			if (panel.panel == TelemetryPanel::kDecompression)
				DrawSeries();
		}
		Menu::DrawRefreshFooter(s_cache.refreshTicks);
	}
}

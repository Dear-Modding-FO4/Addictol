#include <Core/AdClock.h>
#include <Core/AdLogControl.h>
#include <Menu/AdMenu.h>
#include <Menu/AdMenuPages.h>
#include <Menu/AdMenuTargets.h>

#include <array>

namespace Addictol::Menu
{
	namespace
	{
		struct LogControlCache
		{
			LogControl::Level level{ LogControl::Level::kInfo };
			LogControl::Level flushLevel{ LogControl::Level::kInfo };
			LogControl::Stats stats;
			uint64_t refreshedAtQpc{ 0 };
			uint64_t refreshTicks{ 0 };
			bool hasData{ false };
		};

		LogControlCache s_cache;

		void Refresh() noexcept
		{
			const auto start = ReadQpc();
			if (!ShouldRefreshPanel(s_cache.hasData, start, s_cache.refreshedAtQpc, GetQpcFrequency(), RefreshMs()))
				return;

			s_cache.level = LogControl::GetLevel();
			s_cache.flushLevel = LogControl::GetFlushLevel();
			s_cache.stats = LogControl::CopyStats();
			const auto finish = ReadQpc();

			s_cache.refreshedAtQpc = finish;
			s_cache.refreshTicks = finish > start ? finish - start : 0;
			s_cache.hasData = true;
		}

		void DrawLevelRow(dmui::CStr a_id, dmui::CStr a_label, dmui::CStr a_help,
			LogControl::Level& a_level, void (*a_apply)(LogControl::Level) noexcept)
		{
			static const auto choices = [] {
				std::array<ui::ChoiceOption<LogControl::Level>, kMenuLogLevels.size()> result;
				// The names are literals, so data() is null-terminated.
				std::ranges::transform(kMenuLogLevels, result.begin(), [](LogControl::Level a_option) {
					return ui::ChoiceOption<LogControl::Level>{ .value = a_option, .label = LogControl::LevelName(a_option).data() };
				});
				return result;
			}();
			if (ui::Field row{ a_id, { .label = a_label, .help = a_help } })
			{
				if (ui::Choice("level", a_level, choices, { .unmatchedLabel = "$Menu_LogControl_UnknownLevel" }))
					a_apply(a_level);
			}
		}

		void DrawLogControl()
		{
			Refresh();

			ui::Text("$Menu_LogControl_SessionNote", { .tone = Tone::kMuted, .wrap = true });
			ui::Text("$Menu_LogControl_TomlNote", { .tone = Tone::kMuted, .wrap = true });
			if (ui::Section section{ "levels", { .title = "$Menu_LogControl_LevelsHeader", .icon = "sliders-horizontal" } })
			{
				DrawLevelRow("log-control.record", "$Menu_LogControl_RecordLevelLabel", "$Menu_LogControl_RecordLevelDesc",
					s_cache.level, &LogControl::SetLevel);
				DrawLevelRow("log-control.flush", "$Menu_LogControl_FlushLevelLabel", "$Menu_LogControl_FlushLevelDesc",
					s_cache.flushLevel, &LogControl::SetFlushLevel);
			}
			if (ui::Section section{ "output", { .title = "$Menu_LogControl_OutputHeader", .icon = "terminal" } })
			{
				const std::array rows{
					ValueRow{ "$Menu_LogControl_RecentOutputLabel",
						Format("$Menu_LogControl_RecentOutputValue", std::format("{:.0f}", s_cache.stats.linesPerMinute)) },
					ValueRow{ "$Menu_LogControl_LinesWrittenLabel", std::to_string(s_cache.stats.written) },
					ValueRow{ "$Menu_LogControl_FlushesLabel", std::to_string(s_cache.stats.flushed) }
				};
				DrawValues("output", rows);
			}
			DrawRefreshFooter(s_cache.refreshTicks);
		}
	}

	void AddLogControlPage()
	{
		AddPage({ .id = "log-control", .name = "$Menu_Page_LogControl", .category = kDiagnosticsCategory,
			.summary = "$Menu_Page_LogControlSummary", .icon = "terminal", .sortKey = 1000 }, &DrawLogControl);
	}
}

#include <Core/AdPlugin.h>
#include <Core/Settings/AdSetting.h>
#include <Menu/AdMenu.h>
#include <Menu/AdMenuPages.h>

#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <vector>

namespace Addictol::Menu
{
	namespace
	{
		struct OutcomePresentation
		{
			ModuleOutcome outcome;
			const char* label;
			Tone tone;
			// Sorts the outcomes that need attention together.
			uint32_t severity;
		};

		constexpr std::array kOutcomes{
			OutcomePresentation{ ModuleOutcome::kPending, "$Menu_Modules_Outcome_Pending", Tone::kInfo, 2 },
			OutcomePresentation{ ModuleOutcome::kInstalled, "$Menu_Modules_Outcome_Installed", Tone::kInherit, 0 },
			OutcomePresentation{ ModuleOutcome::kDisabled, "$Menu_Modules_Outcome_Disabled", Tone::kDisabled, 1 },
			OutcomePresentation{ ModuleOutcome::kSkipped, "$Menu_Modules_Outcome_Skipped", Tone::kWarning, 3 },
			OutcomePresentation{ ModuleOutcome::kFailedQuery, "$Menu_Modules_Outcome_FailedQuery", Tone::kError, 4 },
			OutcomePresentation{ ModuleOutcome::kFailedInstall, "$Menu_Modules_Outcome_FailedInstall", Tone::kError, 4 }
		};

		using OutcomeFilter = std::optional<ModuleOutcome>;

		dmui::TextInputValue g_search;
		OutcomeFilter g_filter;

		[[nodiscard]] const OutcomePresentation& Present(ModuleOutcome a_outcome) noexcept
		{
			const auto found = std::ranges::find(kOutcomes, a_outcome, &OutcomePresentation::outcome);
			return found != kOutcomes.end() ? *found : kOutcomes.front();
		}

		[[nodiscard]] bool ContainsIgnoringCase(std::string_view a_text, std::string_view a_part) noexcept
		{
			const auto lower = [](char a_character) {
				return a_character >= 'A' && a_character <= 'Z' ? static_cast<char>(a_character - 'A' + 'a') : a_character;
			};
			return !std::ranges::search(a_text, a_part, {}, lower, lower).empty() || a_part.empty();
		}

		[[nodiscard]] uint32_t RowBackground(Tone a_tone, const ui::ThemeTokens& a_theme) noexcept
		{
			constexpr uint32_t kAlpha{ 0x2E };
			if (a_tone != Tone::kError && a_tone != Tone::kWarning)
				return 0;
			return ((a_tone == Tone::kError ? a_theme.error : a_theme.warning) & 0xFFFFFF00u) | kAlpha;
		}

		void DrawFilters()
		{
			static const auto options = [] {
				std::vector<ui::ChoiceOption<OutcomeFilter>> result{ { std::nullopt, "$Menu_Modules_Filter_All" } };
				for (const auto& outcome : kOutcomes)
					result.push_back({ outcome.outcome, outcome.label });
				return result;
			}();
			if (ui::Layout line{ "filters", { ui::Fill(3), ui::Fill(1) } })
			{
				line.Next();
				ui::TextInput("search", g_search,
					{ .hint = "$Menu_Modules_SearchPlaceholder", .style = ui::TextInputStyle::kSearch });
				line.Next();
				ui::Choice("outcome", g_filter, options);
			}
		}

		void DrawDetail(const ModuleStatusSnapshot& a_status)
		{
			if (a_status.outcome == ModuleOutcome::kSkipped)
				ui::Text(a_status.skipReason, { .tone = Tone::kWarning, .wrap = true });
			else if (a_status.outcome != ModuleOutcome::kDisabled)
				ui::Text("");
			else if (a_status.settingKey.empty())
				ui::Text("$Menu_Modules_DisabledByConfig");
			else
				ui::Text(Format("$Menu_Modules_DisabledBySetting", a_status.settingSection, a_status.settingKey));
		}

		void DrawRow(const ui::Table& a_table, const ModuleStatusSnapshot& a_status, const ui::ThemeTokens& a_theme)
		{
			const auto& outcome = Present(a_status.outcome);
			const ui::CellOptions cell{ .background = RowBackground(outcome.tone, a_theme) };
			a_table.Next(cell);
			ui::Text(a_status.stage.empty() ? a_status.name : std::format("{} ({})", a_status.name, a_status.stage));
			a_table.Next(cell);
			ui::Text(outcome.label, { .tone = outcome.tone });
			a_table.Next(cell);
			DrawDetail(a_status);
			a_table.Next(cell);
			const auto* const setting = a_status.outcome == ModuleOutcome::kDisabled ?
				SettingRegistry::GetSingleton().Find(a_status.settingSection, a_status.settingKey) : nullptr;
			if (!setting)
				ui::Text("");
			else if (ui::Button({ .icon = "sliders-horizontal", .id = "open", .tooltip = "$Menu_Modules_OpenSetting",
						 .style = ui::ButtonStyle::kSubtle }))
				RevealSetting(*setting);
		}

		void DrawTable(std::vector<ModuleStatusSnapshot> a_statuses)
		{
			std::erase_if(a_statuses, [](const auto& a_status) {
				return (g_filter && a_status.outcome != *g_filter) || !ContainsIgnoringCase(a_status.name, g_search.Text());
			});
			if (a_statuses.empty())
			{
				ui::Text("$Menu_Modules_EmptyFilterResult", { .tone = Tone::kMuted });
				return;
			}
			if (ui::Table table{ "modules", { .sortable = true, .sortClearable = true, .columns = {
					{ .label = "$Menu_Modules_Column_Module", .cell = ui::Fill(2) },
					{ .label = "$Menu_Modules_Column_Outcome", .cell = ui::Fill(1), .descending = true },
					{ .label = "$Menu_Modules_Column_Reason", .cell = ui::Fill(3) },
					{ .cell = ui::Fit() } } } })
			{
				// The names arrive sorted.
				if (table.SortColumn() == 1u)
					std::ranges::stable_sort(a_statuses, {}, [](const auto& a_status) { return Present(a_status.outcome).severity; });
				if (table.SortColumn() && table.SortDescending())
					std::ranges::reverse(a_statuses);

				const auto theme = ui::Theme();
				for (const auto& status : a_statuses)
				{
					const ui::Id name{ status.name };
					const ui::Id stage{ status.stage };
					DrawRow(table, status, theme);
				}
			}
		}

		void DrawModules()
		{
			if (ui::Layout page{ "page", ui::kVertical, { ui::Fit(), ui::Fill() } })
			{
				page.Next();
				DrawModuleSummary();
				DrawFilters();
				page.Next();
				DrawTable(Plugin::GetSingleton()->GetModules().ModuleStatuses());
			}
		}
	}

	void DrawModuleSummary()
	{
		const auto counts = Plugin::GetSingleton()->GetModules().ModuleOutcomeCounts();
		const auto total = counts[0] + counts[1] + counts[2] + counts[3] + counts[4];
		ui::Text(Format("$Menu_Home_ModulesSummary", counts[0], counts[1], counts[2]));
		ui::Text(Format("$Menu_Home_ModulesFailures", counts[3], counts[4], total),
			{ .tone = counts[3] + counts[4] == 0 ? Tone::kSuccess : Tone::kError });
	}

	void ReportModuleFailures()
	{
		for (const auto& status : Plugin::GetSingleton()->GetModules().ModuleStatuses())
		{
			if (status.outcome == ModuleOutcome::kFailedQuery || status.outcome == ModuleOutcome::kFailedInstall)
				ReportOnce(Severity::kError, "Addictol.log",
					Format("$Menu_Modules_HealthSummary", status.name, Client().Translate(Present(status.outcome).label)));
		}
	}

	void AddModulesPage()
	{
		AddPage({ .id = "modules", .name = "$Menu_Page_Modules", .category = kGeneralCategory,
			.summary = "$Menu_Page_ModulesSummary", .icon = "puzzle-piece", .sortKey = 200 }, &DrawModules);
	}
}

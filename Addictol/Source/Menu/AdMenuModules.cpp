#include <Menu/AdMenuModules.h>

#include <Core/AdPlugin.h>
#include <DearModdingUI/IconGlyphs.h>
#include <Menu/AdMenu.h>
#include <Menu/AdMenuFormatting.h>
#include <Menu/AdMenuTable.h>

#include <DearModdingUI/UI.h>

#include <algorithm>
#include <string>
#include <vector>

namespace Addictol::Menu
{
	namespace
	{
		struct ModulesPageState
		{
			std::string search;
			ModuleOutcomeFilter filter{ ModuleOutcomeFilter::kAll };
		};

		[[nodiscard]] const char* TranslateOutcome(
			ModuleOutcome a_outcome,
			std::string_view a_fallback) noexcept
		{
			switch (a_outcome)
			{
			case ModuleOutcome::kInstalled:
				return Translate("$Menu_Modules_Outcome_Installed", a_fallback);
			case ModuleOutcome::kDisabled:
				return Translate("$Menu_Modules_Outcome_Disabled", a_fallback);
			case ModuleOutcome::kSkipped:
				return Translate("$Menu_Modules_Outcome_Skipped", a_fallback);
			case ModuleOutcome::kFailedQuery:
				return Translate("$Menu_Modules_Outcome_FailedQuery", a_fallback);
			case ModuleOutcome::kFailedInstall:
				return Translate("$Menu_Modules_Outcome_FailedInstall", a_fallback);
			case ModuleOutcome::kPending:
				return Translate("$Menu_Modules_Outcome_Pending", a_fallback);
			}
			return Translate("$Menu_Modules_Outcome_Pending", a_fallback);
		}

		[[nodiscard]] const char* TranslateFilterOption(
			const ModuleOutcomeFilterOption& a_option) noexcept
		{
			switch (a_option.filter)
			{
			case ModuleOutcomeFilter::kAll:
				return Translate("$Menu_Modules_Filter_All", a_option.label);
			case ModuleOutcomeFilter::kPending:
				return Translate("$Menu_Modules_Outcome_Pending", a_option.label);
			case ModuleOutcomeFilter::kInstalled:
				return Translate("$Menu_Modules_Outcome_Installed", a_option.label);
			case ModuleOutcomeFilter::kDisabled:
				return Translate("$Menu_Modules_Outcome_Disabled", a_option.label);
			case ModuleOutcomeFilter::kSkipped:
				return Translate("$Menu_Modules_Outcome_Skipped", a_option.label);
			case ModuleOutcomeFilter::kFailedQuery:
				return Translate("$Menu_Modules_Outcome_FailedQuery", a_option.label);
			case ModuleOutcomeFilter::kFailedInstall:
				return Translate("$Menu_Modules_Outcome_FailedInstall", a_option.label);
			}
			return a_option.label.data();
		}

		[[nodiscard]] dmui::ui::Vec4 OutcomeColor(
			ModuleOutcomeSeverity a_severity) noexcept
		{
			using enum ModuleOutcomeSeverity;
			switch (a_severity)
			{
			case kDisabled:
				return dmui::ToUIVec4(ThemeColors().statusDisable);
			case kInfo:
				return dmui::ToUIVec4(ThemeColors().statusInfo);
			case kWarning:
				return dmui::ToUIVec4(ThemeColors().statusWarning);
			case kError:
				return dmui::ToUIVec4(ThemeColors().statusError);
			case kNormal:
				return dmui::ui::GetStyleColor(dmui::ui::Color::kText);
			}
			return dmui::ui::GetStyleColor(dmui::ui::Color::kText);
		}

		void DrawSummary(const ModuleOutcomeTally& a_counts) noexcept
		{
			const auto total =
				a_counts[0] + a_counts[1] + a_counts[2] + a_counts[3] + a_counts[4];

			const auto summaryText = FormatTranslated(
				"$Menu_Home_ModulesSummary",
				"Modules: {} installed, {} disabled, {} skipped",
				{
					MenuUi::FormatCount(a_counts[0]),
					MenuUi::FormatCount(a_counts[1]),
					MenuUi::FormatCount(a_counts[2])
				});
			dmui::ui::TextUnformatted(summaryText.c_str());

			const auto failuresText = FormatTranslated(
				"$Menu_Home_ModulesFailures",
				"{} failed query, {} failed install ({} total)",
				{
					MenuUi::FormatCount(a_counts[3]),
					MenuUi::FormatCount(a_counts[4]),
					MenuUi::FormatCount(total)
				});
			dmui::ui::TextColored(
				a_counts[3] == 0 && a_counts[4] == 0 ?
				dmui::ToUIVec4(ThemeColors().statusSuccess) :
				dmui::ToUIVec4(ThemeColors().statusError),
				"%s",
				failuresText.c_str());
		}

		void DrawFilters(ModulesPageState& a_state) noexcept
		{
			if (!dmui::ui::BeginTable(
				"##module_filters",
				2,
				dmui::ui::TableFlags::kSizingStretchProp))
				return;
			dmui::ui::TableSetupColumn(
				Translate("$Menu_Modules_Column_Search", "Search"),
				dmui::ui::TableColumnFlags::kWidthStretch,
				3.0f);
			dmui::ui::TableSetupColumn(
				Translate("$Menu_Modules_Column_Outcome", "Outcome"),
				dmui::ui::TableColumnFlags::kWidthStretch,
				1.0f);
			dmui::ui::TableHeadersRow();
			dmui::ui::TableNextRow();
			(void)dmui::ui::TableSetColumnIndex(0);
			const auto search = Client().DrawSearchInput(
				"ModuleSearchBar",
				Translate("$Menu_Modules_SearchPlaceholder", "Search modules..."),
				a_state.search);
			ReportPresentationResult(search.has_value());
			(void)dmui::ui::TableSetColumnIndex(1);
			dmui::ui::SetNextItemWidth(-1.0f);
			static const auto choices = [] {
				std::array<
					dmui::ChoiceOption<ModuleOutcomeFilter>,
					kModuleOutcomeFilters.size()> result;
				for (size_t index = 0; index < kModuleOutcomeFilters.size(); ++index)
				{
					const auto& option = kModuleOutcomeFilters[index];
					result[index] = {
						option.filter,
						std::string{ TranslateFilterOption(option) },
						std::string{ option.key }
					};
				}
				return result;
				}();
			const auto selected = dmui::DrawChoice<ModuleOutcomeFilter>(
				"##module_outcome_filter",
				a_state.filter,
				choices,
				Translate("$Menu_Modules_Filter_All", "All outcomes"));
			if (selected.changed && selected.selected)
			{
				a_state.filter = *selected.selected;
			}
			dmui::ui::EndTable();
		}

		void DrawModuleName(const ModuleStatusSnapshot& a_status) noexcept
		{
			dmui::ui::TextUnformatted(a_status.name.c_str());
			if (!a_status.stage.empty())
			{
				dmui::ui::SameLine();
				dmui::ui::TextDisabled("(%s)", a_status.stage.c_str());
			}
		}

		void DrawModuleDetail(const ModuleStatusSnapshot& a_status) noexcept
		{
			if (a_status.outcome == ModuleOutcome::kSkipped)
			{
				dmui::ui::TextColored(
					dmui::ToUIVec4(ThemeColors().statusWarning),
					"%s",
					a_status.skipReason.c_str());
			}
			else if (a_status.outcome == ModuleOutcome::kDisabled)
			{
				if (!a_status.settingKey.empty())
				{
					const auto settingText = FormatTranslated(
						"$Menu_Modules_DisabledBySetting",
						"Setting: [{}] {}",
						{
							a_status.settingSection,
							a_status.settingKey
						});
					dmui::ui::TextUnformatted(settingText.c_str());
				}
				else
				{
					dmui::ui::TextUnformatted(
						Translate("$Menu_Modules_DisabledByConfig", "Disabled by configuration"));
				}
			}
		}

		void DrawModulesTable(
			const std::vector<ModuleStatusSnapshot>& a_statuses,
			const ModulesPageState& a_state) noexcept
		{
			dmui::ui::PanelScope panel{
				"ModuleResults",
				{ 0.0f, (std::max)(dmui::ui::GetContentRegionAvail().y, 160.0f) },
				dmui::ui::PanelFlags::kScrollable };
			if (!panel)
				return;
			if (!dmui::ui::BeginTable(
				"##modules",
				3,
				SortableTableFlags(
					dmui::ui::TableFlags::kBordersInnerH |
					dmui::ui::TableFlags::kRowBg |
					dmui::ui::TableFlags::kSizingStretchProp)))
				return;

			dmui::ui::TableSetupColumn(
				Translate("$Menu_Modules_Column_Module", "Module"),
				dmui::ui::TableColumnFlags::kWidthStretch,
				2.0f);
			dmui::ui::TableSetupColumn(
				Translate("$Menu_Modules_Column_Outcome", "Outcome"),
				dmui::ui::TableColumnFlags::kWidthStretch |
				dmui::ui::TableColumnFlags::kPreferSortDescending,
				1.0f);
			dmui::ui::TableSetupColumn(
				Translate("$Menu_Modules_Column_Reason", "Reason / detail"),
				dmui::ui::TableColumnFlags::kWidthStretch | dmui::ui::TableColumnFlags::kNoSort,
				2.0f);
			dmui::ui::TableHeadersRow();

			std::vector<const ModuleStatusSnapshot*> rows;
			for (const auto& status : a_statuses)
			{
				if (MatchesModuleStatus(
					status.name,
					status.outcome,
					a_state.search,
					a_state.filter))
					rows.push_back(&status);
			}
			SortTableRows(rows, [](int32_t a_column, const ModuleStatusSnapshot& a_lhs, const ModuleStatusSnapshot& a_rhs) -> std::weak_ordering {
				if (a_column == 1)
				{
					return ClassifyModuleOutcome(a_lhs.outcome).severity <=>
						ClassifyModuleOutcome(a_rhs.outcome).severity;
				}
				return a_lhs.name <=> a_rhs.name;
				});

			size_t visibleCount{ 0 };
			for (const auto* row : rows)
			{
				const auto& status = *row;
				++visibleCount;
				dmui::ui::PushID(static_cast<int>(visibleCount));
				dmui::ui::TableNextRow();
				const auto presentation = ClassifyModuleOutcome(status.outcome);
				if (presentation.severity == ModuleOutcomeSeverity::kError)
					TintTableRow(ThemeColors().statusError);
				else if (presentation.severity == ModuleOutcomeSeverity::kWarning)
					TintTableRow(ThemeColors().statusWarning);
				(void)dmui::ui::TableSetColumnIndex(0);
				DrawModuleName(status);
				(void)dmui::ui::TableSetColumnIndex(1);
				dmui::ui::TextColored(
					OutcomeColor(presentation.severity),
					"%s",
					TranslateOutcome(status.outcome, presentation.label));
				(void)dmui::ui::TableSetColumnIndex(2);
				DrawModuleDetail(status);
				dmui::ui::PopID();
			}

			if (visibleCount == 0)
			{
				dmui::ui::TableNextRow();
				(void)dmui::ui::TableSetColumnIndex(0);
				dmui::ui::TextDisabled(
					"%s",
					Translate(
						"$Menu_Modules_EmptyFilterResult",
						"No modules match the current search and outcome filter."));
			}
			dmui::ui::EndTable();
		}
	}

	void DrawModulesPage([[maybe_unused]] void* a_userData) noexcept
	{
		static ModulesPageState state;
		const auto statuses =
			Plugin::GetSingleton()->GetModules().ModuleStatuses();
		const auto counts = TallyModuleOutcomes(statuses);

		{
			dmui::ui::PanelScope panel{ "ModuleSummary" };
			if (panel)
			{
				ReportPresentationResult(Client().DrawSectionHeader(
					Translate("$Menu_Page_Modules", "Modules"),
					DearModdingUI::PhosphorGlyph::kPuzzlePiece));
				DrawSummary(counts);
				DrawFilters(state);
			}
		}
		DrawModulesTable(statuses, state);
	}
}
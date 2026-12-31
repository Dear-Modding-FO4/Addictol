#include <Core/Settings/AdSettingPersistence.h>
#include <Core/Settings/AdSettingsModel.h>
#include <Menu/AdMenu.h>
#include <Menu/AdMenuPages.h>

#include <array>
#include <string>
#include <utility>
#include <vector>

namespace Addictol::Menu
{
	namespace
	{
		// The rows bind to the setting registry, so there is no object to edit.
		struct RegistryValues
		{};

		struct SettingRow
		{
			const SettingEntry* setting;
			std::string id;
		};

		struct SettingSection
		{
			std::string id;
			std::string title;
			const char* icon{};
			std::vector<SettingRow> rows;
			dmui::Fields<RegistryValues> fields;
		};

		std::array<SettingSection, kSettingDisplayCategoryOrder.size()> g_sections;
		SettingChanges g_edits;
		SettingChanges g_nextLaunch;
		dmui::Page g_page;

		[[nodiscard]] constexpr const char* CategoryIcon(SettingDisplayCategory a_category) noexcept
		{
			switch (a_category)
			{
			case SettingDisplayCategory::kStability:
				return "shield-check";
			case SettingDisplayCategory::kPerformance:
				return "gauge";
			case SettingDisplayCategory::kVisuals:
				return "eye";
			case SettingDisplayCategory::kAudio:
				return "speaker-high";
			case SettingDisplayCategory::kGameplay:
				return "game-controller";
			case SettingDisplayCategory::kInterface:
				return "monitor";
			case SettingDisplayCategory::kDiagnostics:
				return "bug";
			case SettingDisplayCategory::kCount:
				break;
			}
			return nullptr;
		}

		[[nodiscard]] std::string RowId(const SettingEntry& a_setting)
		{
			return std::format("{}.{}", a_setting.Section(), a_setting.Key());
		}

		[[nodiscard]] SettingValue DisplayValue(const SettingEntry& a_setting)
		{
			if (const auto it = g_edits.find(&a_setting); it != g_edits.end())
				return it->second;
			if (const auto it = g_nextLaunch.find(&a_setting); it != g_nextLaunch.end())
				return it->second;
			return a_setting.Value();
		}

		void SaveEdits()
		{
			if (g_edits.empty())
				return;
			std::string error;
			if (!SaveSettings(g_edits, error))
			{
				Notify(Severity::kError, error);
				REX::WARN("Settings: the settings file could not be saved: {}"sv, error);
			}
			else
			{
				for (auto& [setting, value] : g_edits)
				{
					if (setting->ApplyTiming() == SettingApplyTiming::kNextLaunch)
						g_nextLaunch.insert_or_assign(setting, std::move(value));
					else if (!setting->SetValue(value))
						REX::ERROR("Settings: could not apply {} immediately"sv, setting->Key());
				}
			}
			g_edits.clear();
		}

		void ResetAll()
		{
			for (const auto* const setting : SettingRegistry::GetSingleton().Settings())
			{
				if (DisplayValue(*setting) != setting->DefaultValue())
					g_edits.insert_or_assign(setting, setting->DefaultValue());
			}
			SaveEdits();
		}

		template <class V>
		[[nodiscard]] dmui::Binding<RegistryValues, V> BindSetting(const SettingEntry& a_setting)
		{
			return dmui::Bind<RegistryValues>(
				[&a_setting](const RegistryValues&) { return std::get<V>(DisplayValue(a_setting)); },
				[&a_setting](RegistryValues&, const V& a_value) {
					g_edits.insert_or_assign(&a_setting, NormalizeSettingValue(a_setting, a_value));
				},
				std::get<V>(a_setting.DefaultValue()));
		}

		template <class V>
		void AddNumber(SettingSection& a_section, const SettingEntry& a_setting, dmui::CStr a_id, dmui::FieldInfo<RegistryValues> a_info)
		{
			ui::NumericOptions<V> options{ .clamp = true };
			if (const auto& range = a_setting.NumericRange())
			{
				if (range->minimum)
					options.min = static_cast<V>(*range->minimum);
				if (range->maximum)
					options.max = static_cast<V>(*range->maximum);
			}
			if constexpr (std::is_same_v<V, double>)
				options.format = "%.3f";
			a_section.fields.Add(dmui::Number{ a_id, BindSetting<V>(a_setting), std::move(a_info), options });
		}

		void AddField(SettingSection& a_section, const SettingEntry& a_setting)
		{
			const auto& id = a_section.rows.emplace_back(&a_setting, RowId(a_setting)).id;
			const auto label = std::format("{} [{}]", a_setting.DisplayName(), a_setting.Key());
			const dmui::FieldInfo<RegistryValues> info{ .label = label, .help = a_setting.Description().key };
			switch (a_setting.Type())
			{
			case SettingValueType::kBoolean:
				a_section.fields.Add(dmui::Bool{ id, BindSetting<bool>(a_setting), info });
				break;
			case SettingValueType::kFloat32:
				AddNumber<double>(a_section, a_setting, id, info);
				break;
			case SettingValueType::kInt32:
				AddNumber<int64_t>(a_section, a_setting, id, info);
				break;
			case SettingValueType::kUInt32:
				AddNumber<uint64_t>(a_section, a_setting, id, info);
				break;
			case SettingValueType::kString:
				if (const auto names = SettingStringOptions(a_setting); !names.empty())
				{
					// The names are literals, so data() is null-terminated.
					std::vector<ui::ChoiceOption<std::string>> options;
					for (const auto name : names)
						options.push_back({ .value = std::string{ name }, .label = name.data() });
					a_section.fields.Add(dmui::Choice{ id, BindSetting<std::string>(a_setting), info, options });
				}
				else
					a_section.fields.Add(dmui::Text{ id, BindSetting<std::string>(a_setting), info });
				break;
			}
		}

		void BuildSections()
		{
			for (size_t index = 0; index < g_sections.size(); ++index)
			{
				const auto category = kSettingDisplayCategoryOrder[index];
				auto& section = g_sections[index];
				section.id = SettingDisplayCategoryName(category);
				section.title = "$Menu_Settings_Category_" + section.id;
				section.icon = CategoryIcon(category);
				section.fields.Add(dmui::Section{ .id = section.id, .title = section.title, .icon = section.icon, .collapsible = true });
				for (const auto* const setting : SettingRegistry::GetSingleton().Settings())
				{
					if (setting->DisplayCategory() == category)
						AddField(section, *setting);
				}
			}
		}

		[[nodiscard]] bool NeedsRestart(const SettingEntry& a_setting)
		{
			return a_setting.ApplyTiming() == SettingApplyTiming::kNextLaunch &&
				DisplayValue(a_setting) != a_setting.Value();
		}

		void DrawHeader()
		{
			if (ui::Layout line{ "header", { ui::Fill(), ui::Fit() } })
			{
				line.Next();
				ui::Text("$Menu_Settings_NoteAutosave", { .tone = Tone::kMuted, .wrap = true });
				line.Next();
				if (ui::Button({ .label = "$Menu_Settings_ResetAll", .icon = "arrow-counter-clockwise" }))
					Confirm("$Menu_Settings_ResetAllTitle", "$Menu_Settings_ResetAllBody", "$Menu_Settings_ResetAll",
						[](std::string_view) -> std::optional<std::string> {
							ResetAll();
							return std::nullopt;
						});
			}
		}

		void DrawSettings()
		{
			DrawHeader();
			RegistryValues values;
			auto completed = false;
			for (const auto& section : g_sections)
			{
				if (ui::Section scope{ section.id, { .title = section.title, .icon = section.icon,
						.count = static_cast<uint32_t>(section.rows.size()), .collapsible = true } })
				{
					for (const auto& [setting, id] : section.rows)
					{
						dmui::PlaceOptions options;
						if (NeedsRestart(*setting))
							options.feedback = { Severity::kWarning, "$Menu_Settings_RestartToApply" };
						completed |= section.fields.Place(values, id, options).completed;
					}
				}
			}
			if (completed)
				SaveEdits();
		}
	}

	void RevealSetting(const SettingEntry& a_setting) noexcept
	{
		if (const auto result = Client().RevealField(g_page, RowId(a_setting)); !result)
			REX::WARN("Menu: could not open {}, result {}."sv, a_setting.Key(), result.Name());
	}

	void AddSettingsPage()
	{
		BuildSections();
		g_page = std::apply([](const auto&... a_sections) {
			return AddPage({ .id = "settings", .name = "$Menu_Page_Settings", .category = kGeneralCategory,
				.summary = "$Menu_Page_SettingsSummary", .icon = "sliders-horizontal", .sortKey = 100 },
				&DrawSettings, a_sections.fields...);
		}, g_sections);
		// Leaving the page mid-edit suppresses the edit's completed event.
		if (!Client().AddPageActivityObserver([](const dmui::PageActivity&) { SaveEdits(); }))
			LogRefused("settings page observer"sv);
	}
}

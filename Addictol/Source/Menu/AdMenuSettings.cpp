#include <Menu/AdMenuSettings.h>

#include <Core/Settings/AdSettingsModel.h>
#include <Core/Settings/AdSettingPersistence.h>
#include <DearModdingUI/IconGlyphs.h>
#include <Menu/AdMenu.h>

#include <REX/REX.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <new>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace Addictol::Menu
{
	using namespace std::literals;

	namespace
	{
		SettingChanges g_nextLaunch;
		SettingChanges g_edits;
		bool g_pageDrawn{ false };
		bool g_saveRequested{ false };
		bool g_resetView{ false };

		[[nodiscard]] char32_t CategoryGlyph(
			SettingDisplayCategory a_category) noexcept
		{
			// The names are literals, so data() is null-terminated.
			const auto name = SettingDisplayCategoryIconName(a_category).data();
			return IconGlyph(name, name);
		}

		[[nodiscard]] const char* TranslateSettingCategory(
			SettingDisplayCategory a_category) noexcept
		{
			const auto fallback = SettingDisplayCategoryName(a_category);
			switch (a_category)
			{
			case SettingDisplayCategory::kStability:
				return Translate("$Menu_Settings_Category_Stability", fallback);
			case SettingDisplayCategory::kPerformance:
				return Translate("$Menu_Settings_Category_Performance", fallback);
			case SettingDisplayCategory::kVisuals:
				return Translate("$Menu_Settings_Category_Visuals", fallback);
			case SettingDisplayCategory::kAudio:
				return Translate("$Menu_Settings_Category_Audio", fallback);
			case SettingDisplayCategory::kGameplay:
				return Translate("$Menu_Settings_Category_Gameplay", fallback);
			case SettingDisplayCategory::kInterface:
				return Translate("$Menu_Settings_Category_Interface", fallback);
			case SettingDisplayCategory::kDiagnostics:
				return Translate("$Menu_Settings_Category_Diagnostics", fallback);
			case SettingDisplayCategory::kCount:
				break;
			}
			return fallback.data();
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
			std::string error;
			if (!SaveSettings(g_edits, error))
			{
				Menu::Notify(DMUI_STATUS_SEVERITY_ERROR, error.c_str());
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

		template <class T>
		[[nodiscard]] std::optional<T> ConvertNumericBound(
			const std::optional<double>& a_bound) noexcept
		{
			if (!a_bound || !std::isfinite(*a_bound))
				return std::nullopt;
			if constexpr (std::is_same_v<T, double>)
			{
				return std::clamp(
					*a_bound,
					-static_cast<double>(
						(std::numeric_limits<float>::max)()),
					static_cast<double>(
						(std::numeric_limits<float>::max)()));
			}
			else if constexpr (std::is_same_v<T, int64_t>)
			{
				return static_cast<int64_t>(std::clamp(
					*a_bound,
					static_cast<double>(
						(std::numeric_limits<int32_t>::min)()),
					static_cast<double>(
						(std::numeric_limits<int32_t>::max)())));
			}
			else
			{
				return static_cast<uint64_t>(std::clamp(
					*a_bound,
					0.0,
					static_cast<double>(
						(std::numeric_limits<uint32_t>::max)())));
			}
		}

		template <class T>
		[[nodiscard]] std::optional<dmui::NumericSettingRange<T>>
			ConvertNumericRange(const SettingEntry& a_setting) noexcept
		{
			if (!a_setting.NumericRange())
				return std::nullopt;
			return dmui::NumericSettingRange<T>{
				.minimum = ConvertNumericBound<T>(
					a_setting.NumericRange()->minimum),
					.maximum = ConvertNumericBound<T>(
						a_setting.NumericRange()->maximum)
			};
		}

		template <class T>
		[[nodiscard]] dmui::NumericSettingControl<T> MakeNumericControl(
			const SettingEntry& a_setting)
		{
			auto control = dmui::NumericSettingControl<T>{
				.range = ConvertNumericRange<T>(a_setting),
				.dragSpeed = std::is_same_v<T, double> ? 0.01f : 1.0f
			};
			if constexpr (std::is_same_v<T, double>)
				control.format = "%.3f";
			else if constexpr (std::is_same_v<T, int64_t>)
				control.format = "%lld";
			else
				control.format = "%llu";
			return control;
		}

		[[nodiscard]] dmui::SettingControl MakeSettingControl(
			const SettingEntry& a_setting)
		{
			switch (a_setting.Type())
			{
			case SettingValueType::kBoolean:
				return dmui::CheckboxSettingControl{};
			case SettingValueType::kString:
			{
				const auto options = SettingStringOptions(a_setting);
				if (options.empty())
					return dmui::TextSettingControl{ 512 };
				dmui::ChoiceSettingControl control;
				control.options.reserve(options.size());
				for (const auto option : options)
				{
					control.options.push_back({
						std::string{ option },
						std::string{ option }
						});
				}
				return control;
			}
			case SettingValueType::kFloat32:
				return MakeNumericControl<double>(a_setting);
			case SettingValueType::kInt32:
				return MakeNumericControl<int64_t>(a_setting);
			case SettingValueType::kUInt32:
				return MakeNumericControl<uint64_t>(a_setting);
			}
			return dmui::UnsupportedSettingControl{
				static_cast<uint32_t>(a_setting.Type())
			};
		}

		[[nodiscard]] dmui::SettingApplyTiming ConvertApplyTiming(
			SettingApplyTiming a_timing) noexcept
		{
			return a_timing == SettingApplyTiming::kImmediate ?
				dmui::SettingApplyTiming::kImmediate :
				dmui::SettingApplyTiming::kNextLaunch;
		}

		[[nodiscard]] dmui::SettingDescriptor MakeSettingDescriptor(
			const SettingEntry& a_setting)
		{
			auto label = std::string{ a_setting.DisplayName() };
			label.append(" [");
			label.append(a_setting.Key());
			label.push_back(']');

			return {
				.id = std::string{ a_setting.Section() } + "." + std::string{ a_setting.Key() },
				.label = std::move(label),
				.description = std::string{ a_setting.Description() },
				.control = MakeSettingControl(a_setting),
				.defaultValue = a_setting.DefaultValue(),
				.binding = {
					.get = [&a_setting] { return DisplayValue(a_setting); },
					.set = [&a_setting](SettingValue a_value) {
						auto& edit = g_edits[&a_setting];
						edit = NormalizeSettingValue(a_setting, std::move(a_value));
						return edit;
					}
				},
				.applyTiming = ConvertApplyTiming(a_setting.ApplyTiming()),
				.isModified = [&a_setting] {
					return DisplayValue(a_setting) != a_setting.DefaultValue();
				},
				.onEdit = [](const dmui::SettingEditEvent& a_edit) {
					g_saveRequested |= a_edit.completed;
				}
			};
		}

		[[nodiscard]] std::vector<dmui::SettingGroup> MakeSettingGroups()
		{
			std::vector<dmui::SettingGroup> groups;
			groups.reserve(kSettingDisplayCategoryOrder.size());
			for (const auto category : kSettingDisplayCategoryOrder)
			{
				const auto name = SettingDisplayCategoryName(category);
				auto group = dmui::SettingGroup{
					.id = std::string{ name },
					.label = std::string{ TranslateSettingCategory(category) },
					.glyph = CategoryGlyph(category)
				};
				for (const auto* setting : SettingRegistry::GetSingleton().Settings())
				{
					if (setting->DisplayCategory() == category)
						group.settings.push_back(MakeSettingDescriptor(*setting));
				}
				if (!group.settings.empty())
					groups.push_back(std::move(group));
			}
			return groups;
		}

		void PrepareSettingsView(dmui::SettingsPage& a_page)
		{
			g_pageDrawn = true;
			if (g_resetView)
			{
				a_page.ResetView();
				g_resetView = false;
			}
			if (a_page.groups.empty())
			{
				a_page.groups = MakeSettingGroups();
				a_page.notes = {
					{
						Translate(
							"$Menu_Settings_NoteRestart",
							"Changes save automatically. Restart the game unless a setting is marked immediate."),
						false
					},
					{
						Translate(
							"$Menu_Settings_NoteAppearance",
							"Menu appearance is owned by the gear panel's "
							"Interface Settings."),
						true
					}
				};
			}
		}

		[[nodiscard]] dmui::SettingsPage MakeSettingsPage()
		{
			return {
				.actions = { .showReset = true },
				.filterOptions = {
					.showSearch = true,
					.showModifiedOnly = true
				},
				.prepareView = &PrepareSettingsView
			};
		}
	}

	void EndSettingsPageFrame(bool a_menuVisible) noexcept
	{
		// Leaving the page mid-drag can suppress the final edit event.
		if (!g_edits.empty() && (g_saveRequested || !g_pageDrawn || !a_menuVisible))
			SaveEdits();
		g_pageDrawn = false;
		g_saveRequested = false;
		if (!a_menuVisible)
			g_resetView = true;
	}

	bool RegisterSettingsPage() noexcept
	{
		try
		{
			const auto page = Client().AddSettingsPage(
				kSettingsPage,
				MakeSettingsPage());
			if (!page)
			{
				REX::WARN(
					"Menu: page \"Settings\" rejected, result {}."sv,
					DMUI_ResultToString(Client().LastResult()));
			}
			return page.has_value();
		}
		catch (const std::bad_alloc&)
		{
			REX::ERROR(
				"Menu: page \"Settings\" could not allocate its descriptors."sv);
		}
		catch (...)
		{
			REX::ERROR(
				"Menu: page \"Settings\" descriptor construction failed."sv);
		}
		return false;
	}
}

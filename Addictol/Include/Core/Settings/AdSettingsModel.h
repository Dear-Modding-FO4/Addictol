#pragma once

#include <Core/Settings/AdSetting.h>

#include <array>
#include <span>
#include <string_view>

namespace Addictol
{
	inline constexpr std::array kSettingDisplayCategoryOrder{
		SettingDisplayCategory::kStability,
		SettingDisplayCategory::kPerformance,
		SettingDisplayCategory::kVisuals,
		SettingDisplayCategory::kAudio,
		SettingDisplayCategory::kGameplay,
		SettingDisplayCategory::kInterface,
		SettingDisplayCategory::kDiagnostics
	};

	[[nodiscard]] std::string_view SettingDisplayCategoryName(
		SettingDisplayCategory a_category) noexcept;
	[[nodiscard]] std::span<const std::string_view> SettingStringOptions(
		const SettingEntry& a_setting) noexcept;
	[[nodiscard]] SettingValue NormalizeSettingValue(
		const SettingEntry& a_setting,
		SettingValue a_value);
}

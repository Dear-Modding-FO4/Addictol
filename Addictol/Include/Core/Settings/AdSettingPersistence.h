#pragma once

#include <Core/Settings/AdSetting.h>

#include <filesystem>
#include <map>
#include <string>

namespace Addictol
{
	using SettingChanges = std::map<const SettingEntry*, SettingValue>;

	[[nodiscard]] bool WriteAtomically(
		const std::filesystem::path& a_target,
		std::string_view a_contents,
		std::string& a_error);
	[[nodiscard]] bool BuildSettingsDocumentToml(
		std::string_view a_existingToml,
		std::string& a_output,
		std::string& a_error) noexcept;
	[[nodiscard]] bool SaveSettings(
		const SettingChanges& a_changes,
		std::string& a_error) noexcept;
	void InitializeSettings() noexcept;
}

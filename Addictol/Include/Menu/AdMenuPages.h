#pragma once

namespace Addictol
{
	class SettingEntry;
}

namespace Addictol::Menu
{
	void AddHomePage();
	void AddSettingsPage();
	void AddModulesPage();
	void AddChangelogPage();
	void AddTelemetryPages();
	void AddFacegenExceptionsPage();
	void AddLogControlPage();

	void RevealSetting(const SettingEntry& a_setting) noexcept;

	void ReportModuleFailures();
	void ReportUnresolvedFacegenExceptions();
}

#pragma once

#include <Menu/AdMenuTargets.h>

#include <REX/REX.h>

#include <DearModdingUI/Client.h>
#include <DearModdingUI/UI.h>

#include <cstdint>

namespace Addictol::Menu
{
	using PanelDraw = MenuPanelDraw;

	inline constexpr const char* kClientIconName{ "pill" };
	inline constexpr dmui::ClientOptions kClientOptions{};
	inline constexpr dmui::CategoryDescriptor kGeneralCategory{
		.id				= "general",
		.displayName	= "$Menu_Category_General",
		.sortKey		= 0
	};
	inline constexpr dmui::CategoryDescriptor kDiagnosticsCategory{
		.id				= "diagnostics",
		.displayName	= "$Menu_Category_Diagnostics",
		.sortKey		= 100,
		.iconName		= "pulse"
	};
	inline constexpr dmui::PageDescriptor kHomePage{
		.id				= "home",
		.displayName	= "$Menu_Page_Home",
		.categoryId		= kGeneralCategory.id,
		.summary		= "$Menu_Page_HomeSummary",
		.sortKey		= 0,
		.kind			= DMUI_PAGE_KIND_SETTINGS,
		.iconName		= "house"
	};
	inline constexpr dmui::PageDescriptor kSettingsPage{
		.id				= "settings",
		.displayName	= "$Menu_Page_Settings",
		.categoryId		= kGeneralCategory.id,
		.summary		= "$Menu_Page_SettingsSummary",
		.sortKey		= 100,
		.kind			= DMUI_PAGE_KIND_SETTINGS,
		.iconName		= "sliders-horizontal"
	};
	inline constexpr dmui::PageDescriptor kModulesPage{
		.id				= "modules",
		.displayName	= "$Menu_Page_Modules",
		.categoryId		= kGeneralCategory.id,
		.summary		= "$Menu_Page_ModulesSummary",
		.sortKey		= 200,
		.kind			= DMUI_PAGE_KIND_SETTINGS,
		.iconName		= "puzzle-piece"
	};
	inline constexpr dmui::PageDescriptor kChangelogPage{
		.id				= "changelog",
		.displayName	= "$Menu_Page_Changelog",
		.categoryId		= kGeneralCategory.id,
		.summary		= "$Menu_Page_ChangelogSummary",
		.sortKey		= 300,
		.kind			= DMUI_PAGE_KIND_SETTINGS,
		.iconName		= "notebook"
	};
	inline constexpr dmui::PageDescriptor kFacegenExceptionsPage{
		.id				= "facegen-exceptions",
		.displayName	= "$Menu_Page_FacegenExceptions",
		.categoryId		= kDiagnosticsCategory.id,
		.summary		= "$Menu_Page_FacegenExceptionsSummary",
		.sortKey		= 900,
		.kind			= DMUI_PAGE_KIND_SETTINGS,
		.iconName		= "files"
	};
	inline constexpr dmui::PageDescriptor kLogControlPage{
		.id				= "log-control",
		.displayName	= "$Menu_Page_LogControl",
		.categoryId		= kDiagnosticsCategory.id,
		.summary		= "$Menu_Page_LogControlSummary",
		.sortKey		= 1000,
		.kind			= DMUI_PAGE_KIND_SETTINGS,
		.iconName		= "terminal"
	};
	inline constexpr dmui::TextStyle kHeadingText{
		.fontRole	= DMUI_FONT_ROLE_HEADING,
		.tone		= dmui::TextTone::kAccent
	};
	inline constexpr dmui::TextStyle kBodyText{ .fontRole = DMUI_FONT_ROLE_BODY };
	inline constexpr dmui::TextStyle kMutedText{
		.fontRole	= DMUI_FONT_ROLE_SUBTEXT,
		.tone		= dmui::TextTone::kMuted
	};
	inline constexpr dmui::ui::TableFlags kDiagnosticTableFlags =
		dmui::ui::TableFlags::kResizable | dmui::ui::TableFlags::kRowBg |
		dmui::ui::TableFlags::kBordersInner | dmui::ui::TableFlags::kBordersOuter | dmui::ui::TableFlags::kScrollY;
	inline constexpr dmui::ui::TableFlags kStaticDiagnosticTableFlags =
		static_cast<dmui::ui::TableFlags>(
			static_cast<uint32_t>(kDiagnosticTableFlags) &
			~static_cast<uint32_t>(dmui::ui::TableFlags::kScrollY));

	struct Panel
	{
		dmui::PageDescriptor page;
		PanelDraw draw;
		const REX::TOML::Bool<>* gate;
		void* context;
		const char* displayNameKey{ nullptr };
		const char* summaryKey{ nullptr };
	};

	[[nodiscard]] bool RegisterPanel(const Panel& a_panel) noexcept;

	[[nodiscard]] bool Install() noexcept;
	[[nodiscard]] dmui::Client& Client() noexcept;
	[[nodiscard]] const DMUI_ThemeColors& ThemeColors() noexcept;

	// Переводит строку через dmui::Client::ResolveText с ленивым кэшированием.
	// Возвращает null-terminated строку, безопасную для передачи в DMUI-API.
	[[nodiscard]] const char* Translate(std::string_view a_key, std::string_view a_fallback) noexcept;

	// Переводит шаблон с плейсхолдерами `{}` и подставляет аргументы по порядку.
	[[nodiscard]] std::string FormatTranslated(std::string_view a_key, std::string_view a_fallback,
		std::initializer_list<std::string_view> a_args) noexcept;

	void ReportPresentationResult(bool a_succeeded) noexcept;
	// Asks the host for a named icon; 0 (no icon) when it has none or the call fails.
	[[nodiscard]] char32_t IconGlyph(const char* a_name, const char* a_label) noexcept;
	[[nodiscard]] std::optional<DMUI_StyleMetrics> StyleMetrics() noexcept;
	void DrawRefreshFooter(uint64_t a_refreshTicks) noexcept;
	void ReportStatus(
		DMUI_StatusSeverity a_severity,
		const char* a_message) noexcept;
	void Notify(
		DMUI_StatusSeverity a_severity,
		const char* a_message) noexcept;

	void FinalizeRegistration() noexcept;

	[[nodiscard]] uint32_t RefreshMs() noexcept;
}

#pragma once

#include <DearModdingUI/Client.h>

#include <cstdint>
#include <format>
#include <span>
#include <string>
#include <string_view>

namespace Addictol::Menu
{
	using namespace std::literals;
	namespace ui = dmui::ui;
	using dmui::Severity;
	using ui::Tone;

	inline constexpr const char* kGeneralCategory{ "general" };
	inline constexpr const char* kDiagnosticsCategory{ "diagnostics" };

	[[nodiscard]] bool Install() noexcept;
	[[nodiscard]] dmui::Client& Client() noexcept;
	[[nodiscard]] uint32_t RefreshMs() noexcept;

	void LogRefused(std::string_view a_what) noexcept;

	template <class... Lists>
	dmui::Page AddPage(const dmui::PageInfo& a_info, void (*a_draw)(), const dmui::Fields<Lists>&... a_fields)
	{
		const auto page = Client().AddPage(a_info, a_draw, a_fields...);
		if (!page)
			LogRefused(a_info.id.c_str());
		return page;
	}

	[[nodiscard]] std::string FormatText(const char* a_key, std::format_args a_args);

	// Translates a_key, then fills each {} from a_args.
	template <class... Args>
	[[nodiscard]] std::string Format(const char* a_key, const Args&... a_args)
	{
		return FormatText(a_key, std::make_format_args(a_args...));
	}

	void Notify(Severity a_severity, dmui::CStr a_message) noexcept;
	// The host counts repeats and never replaces a report's detail.
	void ReportOnce(Severity a_severity, std::string_view a_scope, std::string a_summary);
	// Call from a page function; a_submit runs when the player accepts.
	void Confirm(dmui::CStr a_title, dmui::CStr a_body, dmui::CStr a_acceptLabel, dmui::DialogSession::Submit a_submit);

	void DrawModuleSummary();

	// A read-only value; the text is translated when it is a whole $key.
	struct ValueRow
	{
		std::string_view label;
		std::string value;
		Tone tone{ Tone::kInherit };
	};
	void DrawValues(dmui::CStr a_id, std::span<const ValueRow> a_rows);
	void DrawRefreshFooter(uint64_t a_refreshTicks);
}

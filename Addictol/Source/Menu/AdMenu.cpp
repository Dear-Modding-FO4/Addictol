#include <Menu/AdMenu.h>
#include <Menu/AdMenuPages.h>
#include <Menu/AdMenuTargets.h>

#include <Core/AdClock.h>
#include <Core/AdUtils.h>
#include <Core/Settings/AdSettings.h>

#include <resource_version2.h>

#include <atomic>
#include <set>
#include <utility>

namespace Addictol
{
	namespace
	{
		std::atomic<uint32_t> s_refreshMs{ kMenuMinRefreshMs };
		dmui::DialogSession s_confirmation;

		void ConfigureRefresh() noexcept
		{
			const auto configured = uAdditionalMenuRefreshMs.GetValue();
			const auto refreshMs = ClampMenuRefreshMs(configured);
			if (refreshMs != configured)
				REX::WARN("Menu: uMenuRefreshMs {} is outside {}-{} ms; using {} ms."sv,
					configured, kMenuMinRefreshMs, kMenuMaxRefreshMs, refreshMs);
			s_refreshMs.store(refreshMs, std::memory_order_relaxed);
			REX::INFO("Menu: client refresh cadence is {} ms."sv, refreshMs);
		}

		void ObserveFrame()
		{
			static bool s_wasVisible{ false };
			const auto visible = Menu::Client().State().menuVisible != 0;
			if (visible && !s_wasVisible)
			{
				Menu::ReportModuleFailures();
				Menu::ReportUnresolvedFacegenExceptions();
			}
			s_wasVisible = visible;
			s_confirmation.Poll();
		}
	}

	dmui::Client& Menu::Client() noexcept
	{
		static dmui::Client client{ {
			.id = "addictol",
			.name = "Addictol",
			.version = { VERSION_MAJOR, VERSION_MINOR },
			.icon = "pill"
		} };
		return client;
	}

	uint32_t Menu::RefreshMs() noexcept
	{
		return s_refreshMs.load(std::memory_order_relaxed);
	}

	void Menu::LogRefused(std::string_view a_what) noexcept
	{
		REX::ERROR("Menu: DearModdingUI refused \"{}\"; see DearModdingUI.log."sv, a_what);
	}

	std::string Menu::FormatText(const char* a_key, std::format_args a_args)
	{
		auto text = Client().Translate(a_key);
		try
		{
			return std::vformat(text, a_args);
		}
		catch (const std::format_error&)
		{
			// A translation file can hold any braces.
			return text;
		}
	}

	void Menu::Notify(Severity a_severity, dmui::CStr a_message) noexcept
	{
		if (const auto result = Client().PostNotification({ .message = a_message, .title = "Addictol", .severity = a_severity }); !result)
			REX::WARN("Menu: notification rejected, result {}."sv, result.Name());
	}

	void Menu::ReportOnce(Severity a_severity, std::string_view a_scope, std::string a_summary)
	{
		static std::set<std::string> s_reported;
		const auto [summary, added] = s_reported.insert(std::move(a_summary));
		if (added)
			Client().ReportDiagnostic({ .summary = *summary, .scope = std::string{ a_scope }, .severity = a_severity });
	}

	void Menu::Confirm(dmui::CStr a_title, dmui::CStr a_body, dmui::CStr a_acceptLabel, dmui::DialogSession::Submit a_submit)
	{
		const auto result = s_confirmation.Open(Client(),
			{ .title = a_title, .body = a_body, .acceptLabel = a_acceptLabel, .cancelLabel = "$Menu_Common_Cancel" },
			std::move(a_submit));
		if (!result)
			REX::WARN("Menu: confirmation rejected, result {}."sv, result.Name());
	}

	void Menu::DrawValues(dmui::CStr a_id, std::span<const ValueRow> a_rows)
	{
		if (ui::Table table{ a_id, { .noHeader = true, .columns = { {}, {} } } })
		{
			for (const auto& row : a_rows)
			{
				table.Next();
				ui::Text(row.label);
				table.Next();
				ui::Text(row.value, { .tone = row.tone });
			}
		}
	}

	void Menu::DrawRefreshFooter(uint64_t a_refreshTicks)
	{
		const ui::Font font{ dmui::FontRole::kSubtext };
		ui::Text(
			Format("$Menu_Footer_RefreshCadence",
				std::format("{:.3f}", QpcToMilliseconds(a_refreshTicks, GetQpcFrequency())), RefreshMs()),
			{ .tone = Tone::kMuted });
	}

	bool Menu::Install() noexcept
	{
		ConfigureRefresh();
		try
		{
			auto& client = Client();
			if (const auto result = client.Connect(); !result)
			{
				if (result == DMUI_RESULT_HOST_NOT_INITIALIZED)
				{
					REX::INFO("Menu: DearModdingUI.dll is not loaded; Addictol continues without an in-game menu."sv);
					return true;
				}
				REX::ERROR("Menu: DearModdingUI connection failed, result {}. The menu needs DearModdingUI 0.3.0 or newer."sv,
					result.Name());
				return false;
			}

			client.AddCategory({ .id = kGeneralCategory, .name = "$Menu_Category_General", .icon = "gear" });
			client.AddCategory({ .id = kDiagnosticsCategory, .name = "$Menu_Category_Diagnostics", .icon = "pulse", .sortKey = 100 });
			AddHomePage();
			AddSettingsPage();
			AddModulesPage();
			AddChangelogPage();
			AddTelemetryPages();
			AddFacegenExceptionsPage();
			AddLogControlPage();

			if (!client.AddFrameObserver(&ObserveFrame))
				LogRefused("frame observer"sv);
			REX::INFO("Menu: Addictol connected to DearModdingUI."sv);
			return true;
		}
		catch (const std::exception& error)
		{
			REX::ERROR("Menu: registration failed: {}"sv, error.what());
			return false;
		}
	}
}

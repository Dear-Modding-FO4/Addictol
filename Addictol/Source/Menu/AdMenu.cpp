#include <Menu/AdMenu.h>
#include <Menu/AdMenuChangelog.h>
#include <Menu/AdMenuFacegenExceptions.h>
#include <Menu/AdMenuFormatting.h>
#include <Menu/AdMenuHome.h>
#include <Menu/AdMenuLogControl.h>
#include <Menu/AdMenuModules.h>
#include <Menu/AdMenuSettings.h>

#include <Core/AdPlugin.h>
#include <Core/AdUtils.h>
#include <Telemetry/AdTelemetryHub.h>

#include <REX/REX.h>
#include <resource_version2.h>

#include <atomic>
#include <cstring>
#include <vector>
#include <functional>
#include <unordered_map>

namespace Addictol
{
	namespace menuDetail
	{
		// Приведено в сооствествии с документацией и LocalizeString механизмом
		inline constexpr std::string_view kClientId{ "addictol" };

		static dmui::Client s_client{
			kClientId,
			"Addictol",
			dmui::Version{ VERSION_MAJOR, VERSION_MINOR },
			Menu::kClientIconName,
			{},
			Menu::kClientOptions
		};

		struct StringHash
		{
			using is_transparent = void;
			[[nodiscard]] size_t operator()(std::string_view a_value) const noexcept
			{
				return std::hash<std::string_view>{}(a_value);
			}
		};

		struct TranslationEntry
		{
			std::string text;
			bool final{ false };
		};

		static std::atomic<uint32_t> s_refreshMs{ kMenuMinRefreshMs };
		static std::atomic<bool> s_connected{ false };
		static std::vector<Menu::Panel> s_pendingPanels;
		static DMUI_ThemeColors s_themeColors{};

		void Configure() noexcept
		{
			const auto refreshMs = ClampMenuRefreshMs(uAdditionalMenuRefreshMs.GetValue());
			if (refreshMs != uAdditionalMenuRefreshMs.GetValue())
			{
				REX::WARN(
					"Menu: uMenuRefreshMs {} is outside {}-{} ms; using {} ms."sv,
					uAdditionalMenuRefreshMs.GetValue(),
					kMenuMinRefreshMs,
					kMenuMaxRefreshMs,
					refreshMs);
			}
			s_refreshMs.store(refreshMs, std::memory_order_relaxed);
			REX::INFO("Menu: client refresh cadence is {} ms."sv, refreshMs);
		}

		[[nodiscard]] bool RefreshThemeColors() noexcept
		{
			if (const auto colors = s_client.GetThemeColors())
			{
				s_themeColors = *colors;
				return true;
			}
			Menu::ReportPresentationResult(false);
			return false;
		}

		void DrawPanel(Menu::Panel a_panel) noexcept
		{
			if (!RefreshThemeColors())
				return;
			a_panel.draw(a_panel.context);
		}

		[[nodiscard]] bool RegisterPage(const Menu::Panel& a_panel) noexcept
		{
			auto page = a_panel.page;
			if (page.displayName && page.displayName[0] == '$')
				page.displayName = Menu::Translate(page.displayName, page.displayName);
			if (page.summary && page.summary[0] == '$')
				page.summary = Menu::Translate(page.summary, page.summary);

			const auto registered = s_client.AddPage(
				page,
				[a_panel] {
					DrawPanel(a_panel);
				});
			if (!registered)
			{
				REX::WARN(
					"Menu: page \"{}\" rejected, result {}."sv,
					page.displayName,
					DMUI_ResultToString(s_client.LastResult()));
			}
			return registered.has_value();
		}
	}

	bool Menu::RegisterPanel(const Panel& a_panel) noexcept
	{
		using namespace menuDetail;

		if (a_panel.gate && !a_panel.gate->GetValue())
			return true;
		if (s_connected.load(std::memory_order_acquire))
			return RegisterPage(a_panel);
		try
		{
			s_pendingPanels.push_back(a_panel);
			return true;
		}
		catch (...)
		{
			REX::ERROR(
				"Menu: could not retain page \"{}\" for registration."sv,
				a_panel.page.displayName);
			return false;
		}
	}

	const char* Menu::Translate(std::string_view a_key, std::string_view a_fallback) noexcept
	{
		using namespace menuDetail;

		static std::unordered_map<
			std::string,
			TranslationEntry,
			StringHash,
			std::equal_to<>>
			s_cache;

		try
		{
			if (const auto it = s_cache.find(a_key); it != s_cache.end() && it->second.final)
				return it->second.text.c_str();

			DMUI_Result result{ DMUI_RESULT_OK };
			auto resolved = dmui::Client::ResolveText(kClientId, a_key, &result);

			auto [it, _] = s_cache.try_emplace(std::string{ a_key });
			if (resolved)
			{
				it->second.text = std::move(*resolved);
				it->second.final = true;
			}
			else
			{
				it->second.text.assign(a_fallback);
				it->second.final = (result != DMUI_RESULT_HOST_NOT_READY);
			}
			return it->second.text.c_str();
		}
		catch (...)
		{
			return a_fallback.data();
		}
	}

	std::string Menu::FormatTranslated(std::string_view a_key, std::string_view a_fallback,
		std::initializer_list<std::string_view> a_args) noexcept
	{
		try
		{
			std::string result{ Translate(a_key, a_fallback) };
			size_t searchPos{ 0 };
			for (const auto arg : a_args)
			{
				const auto placeholder = result.find("{}", searchPos);
				if (placeholder == std::string::npos)
					break;
				result.replace(placeholder, 2, arg);
				searchPos = placeholder + arg.size();
			}
			return result;
		}
		catch (...)
		{
			return std::string{ a_fallback };
		}
	}

	dmui::Client& Menu::Client() noexcept
	{
		return menuDetail::s_client;
	}

	const DMUI_ThemeColors& Menu::ThemeColors() noexcept
	{
		return menuDetail::s_themeColors;
	}

	void Menu::ReportPresentationResult(bool a_succeeded) noexcept
	{
		if (a_succeeded)
			return;
		const auto result = Client().LastResult();
		static std::atomic<uint32_t> reported{ DMUI_RESULT_OK };
		if (reported.exchange(result, std::memory_order_relaxed) != result)
		{
			REX::ERROR(
				"Menu: DearModdingUI presentation failed, result {}."sv,
				DMUI_ResultToString(result));
			ReportStatus(DMUI_STATUS_SEVERITY_ERROR,
				Translate("$Menu_Status_PresentationFailed", "Menu presentation failed. See Addictol.log for details."));
		}
	}

	char32_t Menu::IconGlyph(const char* a_name, const char* a_label) noexcept
	{
		return Client().ResolveIconGlyph(a_label, a_name).value_or(0);
	}

	std::optional<DMUI_StyleMetrics> Menu::StyleMetrics() noexcept
	{
		auto metrics = Client().GetStyleMetrics();
		ReportPresentationResult(metrics.has_value());
		return metrics;
	}

	void Menu::DrawRefreshFooter(uint64_t a_refreshTicks) noexcept
	{
		dmui::ui::Separator();
		const auto footerText = FormatTranslated(
			"$Menu_Footer_RefreshCadence",
			"refresh {} ms, cadence {} ms",
			{
				MenuUi::Print("%.3f", QpcToMilliseconds(a_refreshTicks, GetQpcFrequency())),
				MenuUi::FormatCount(RefreshMs())
			});
		ReportPresentationResult(dmui::DrawStyledText(Client(), footerText.c_str(), kMutedText));
	}

	void Menu::ReportStatus(
		DMUI_StatusSeverity a_severity,
		const char* a_message) noexcept
	{
		using namespace menuDetail;

		if (!s_connected.load(std::memory_order_acquire))
			return;
		if (!s_client.SetStatus(a_severity, a_message))
		{
			REX::WARN(
				"Menu: status report rejected, result {}."sv,
				DMUI_ResultToString(s_client.LastResult()));
		}
	}

	void Menu::Notify(
		DMUI_StatusSeverity a_severity,
		const char* a_message) noexcept
	{
		if (!Client().PostNotification(a_severity, a_message, 0, "Addictol"))
			REX::WARN(
				"Menu: notification rejected, result {}."sv,
				DMUI_ResultToString(Client().LastResult()));
	}

	bool Menu::Install() noexcept
	{
		using namespace menuDetail;

		Configure();
		if (!s_client.Connect())
		{
			if (!s_client.HostPresent())
			{
				REX::INFO(
					"Menu: DearModdingUI.dll is not loaded; Addictol continues without an in-game menu."sv);
				return true;
			}
			REX::ERROR(
				"Menu: DearModdingUI client connection failed, result {}. A matching standalone DearModdingUI build is required."sv,
				DMUI_ResultToString(s_client.LastResult()));
			return false;
		}

		for (const auto& category : { Menu::kGeneralCategory, Menu::kDiagnosticsCategory })
		{
			if (!s_client.AddCategory(category))
			{
				REX::ERROR(
					"Menu: category \"{}\" rejected, result {}."sv,
					category.displayName,
					DMUI_ResultToString(s_client.LastResult()));
				return false;
			}
		}

		Menu::BeginSettingsPageFrame();
		if (!s_client.AddFrameObserver([] {
				Menu::PollFacegenExceptionConfirmation();
				const auto visible = s_client.IsMenuVisible();
				if (visible)
					Menu::EndSettingsPageFrame(*visible);
				else
					Menu::ReportPresentationResult(false);
				Menu::BeginSettingsPageFrame();
			}))
		{
			REX::ERROR(
				"Menu: frame lifecycle registration failed, result {}."sv,
				DMUI_ResultToString(s_client.LastResult()));
			return false;
		}

		if (!s_client.AddAction(
			"copy-diagnostics",
			Translate("$Menu_Action_CopyDiagnosticsLabel", "Copy diagnostics"),
			"clipboard-text",
			Translate(
				"$Menu_Action_CopyDiagnosticsTooltip",
				"Copy the game runtime and Addictol module outcomes to the clipboard."),
			[] {
				CopyDiagnosticsSummaryToClipboard(nullptr);
			}))
		{
			REX::ERROR(
				"Menu: diagnostics action registration failed, result {}."sv,
				DMUI_ResultToString(s_client.LastResult()));
			return false;
		}
		if (!Telemetry::ConnectDearModdingUI(s_client))
		{
			REX::ERROR(
				"Menu: DearModdingUI telemetry registration failed, result {}."sv,
				DMUI_ResultToString(s_client.LastResult()));
			return false;
		}

		if (!RegisterPage({
				kHomePage,
				&DrawHomePage,
				nullptr,
				nullptr
			}) ||
			!RegisterSettingsPage())
			return false;

		s_connected.store(true, std::memory_order_release);
		for (const auto& panel : s_pendingPanels)
		{
			if (!RegisterPage(panel))
				return false;
		}
		s_pendingPanels.clear();

		REX::INFO("Menu: Addictol connected to DearModdingUI."sv);
		return true;
	}

	void Menu::FinalizeRegistration() noexcept
	{
		if (!RegisterPanel({
				kModulesPage,
				&DrawModulesPage,
				nullptr,
				nullptr
			}))
			REX::ERROR("Menu: Modules page could not be retained."sv);

		if (!RegisterPanel({
				kChangelogPage,
				&DrawChangelogPage,
				nullptr,
				nullptr
			}))
			REX::ERROR("Menu: Changelog page could not be retained."sv);

		if (!RegisterPanel({
				kFacegenExceptionsPage,
				&DrawFacegenExceptionsPage,
				nullptr,
				nullptr
			}))
			REX::ERROR("Menu: Facegen Exceptions page could not be retained."sv);

		if (!RegisterPanel({
				kLogControlPage,
				&DrawMenuLogControlPanel,
				nullptr,
				nullptr
			}))
			REX::ERROR("Menu: Log Control page could not be retained."sv);
	}

	uint32_t Menu::RefreshMs() noexcept
	{
		return menuDetail::s_refreshMs.load(std::memory_order_relaxed);
	}
}

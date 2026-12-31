#include <Core/AdPlugin.h>
#include <Menu/AdMenu.h>
#include <Menu/AdMenuPages.h>

#include <Windows.h>

#undef ERROR

#include <array>
#include <string>

namespace Addictol::Menu
{
	namespace
	{
		constexpr ui::TextOptions kProse{ .wrap = true };

		constexpr std::array kModChecks{
			std::pair{ "$Menu_Home_CheckSourceTitle", "$Menu_Home_CheckSourceDetail" },
			std::pair{ "$Menu_Home_CheckDataTitle", "$Menu_Home_CheckDataDetail" },
			std::pair{ "$Menu_Home_CheckBugsTitle", "$Menu_Home_CheckBugsDetail" },
			std::pair{ "$Menu_Home_CheckDuplicateTitle", "$Menu_Home_CheckDuplicateDetail" },
			std::pair{ "$Menu_Home_CheckFilesTitle", "$Menu_Home_CheckFilesDetail" },
			std::pair{ "$Menu_Home_CheckChangelogTitle", "$Menu_Home_CheckChangelogDetail" }
		};

		constexpr std::array kLinks{
			ui::Link{
				.label = "$Menu_Home_LinkNexusLabel",
				.open = { .target = "https://www.nexusmods.com/fallout4/mods/84214" },
				.icon = "nexus-mods-logo",
				.tooltip = "$Menu_Home_LinkNexusNote" },
			ui::Link{
				.label = "$Menu_Home_LinkGitHubLabel",
				.open = { .target = "https://github.com/Dear-Modding-FO4/Addictol" },
				.icon = "github-logo",
				.tooltip = "$Menu_Home_LinkGitHubNote" }
		};

		constexpr std::array kFaq{
			ui::FaqEntry{ "runtimes", "$Menu_Home_FaqRuntimeQuestion", "$Menu_Home_FaqRuntimeAnswer" },
			ui::FaqEntry{ "config", "$Menu_Home_FaqConfigQuestion", "$Menu_Home_FaqConfigAnswer" }
		};

		[[nodiscard]] const std::string& GameRuntime()
		{
			static const auto runtime = Plugin::GameVersion().string("."sv);
			return runtime;
		}

		// Action callbacks cannot use the host's clipboard call.
		[[nodiscard]] bool CopyTextToClipboard(const std::string& a_text) noexcept
		{
			const auto length = ::MultiByteToWideChar(CP_UTF8, 0, a_text.c_str(), -1, nullptr, 0);
			if (length <= 0 || !::OpenClipboard(nullptr))
				return false;
			auto copied = false;
			if (const auto memory = ::GlobalAlloc(GMEM_MOVEABLE, length * sizeof(wchar_t)))
			{
				if (auto* const text = static_cast<wchar_t*>(::GlobalLock(memory)))
				{
					::MultiByteToWideChar(CP_UTF8, 0, a_text.c_str(), -1, text, length);
					::GlobalUnlock(memory);
					copied = ::EmptyClipboard() && ::SetClipboardData(CF_UNICODETEXT, memory);
				}
				if (!copied)
					::GlobalFree(memory);
			}
			::CloseClipboard();
			return copied;
		}

		void CopyDiagnostics()
		{
			const auto counts = Plugin::GetSingleton()->GetModules().ModuleOutcomeCounts();
			const auto total = counts[0] + counts[1] + counts[2] + counts[3] + counts[4];
			const auto summary = Format("$Menu_Home_GameRuntime", GameRuntime()) + "\n" +
				Format("$Menu_Home_DiagnosticsModulesLine", counts[0], counts[1], counts[2], counts[3], counts[4], total);
			if (CopyTextToClipboard(summary))
				Notify(Severity::kSuccess, "$Menu_Home_DiagnosticsCopied");
			else
				Notify(Severity::kError, "$Menu_Home_DiagnosticsCopyFailed");
		}

		void DrawWelcome()
		{
			if (ui::Panel panel{ "welcome" })
			{
				{
					const ui::Font font{ dmui::FontRole::kTitle };
					ui::Text("$Menu_Home_WelcomeTitle");
				}
				ui::Text("$Menu_Home_WelcomeBody", kProse);
				ui::Spacing();
				ui::Text(Format("$Menu_Home_GameRuntime", GameRuntime()));
				DrawModuleSummary();
				ui::LinkRow("links", kLinks);
			}
		}

		void DrawModdingState()
		{
			if (ui::Section section{ "modding-state", { .title = "$Menu_Home_ModdingStateHeader", .icon = "shield-check" } })
			{
				ui::Text("$Menu_Home_ModdingStateGpl", kProse);
				ui::Spacing();
				ui::Text("$Menu_Home_ModdingStatePractice", kProse);
				ui::Spacing();
				ui::Text("$Menu_Home_ModdingStateCheck", kProse);
				ui::Spacing();
				ui::Text("$Menu_Home_BeforeInstallHeader", kProse);
				for (const auto& [title, detail] : kModChecks)
					ui::Text(Client().Translate(title) + " " + Client().Translate(detail), { .wrap = true, .bullet = true });
				ui::Spacing();
				ui::Text("$Menu_Home_MidnightRideNote", kProse);
			}
		}

		void DrawHome()
		{
			DrawWelcome();
			DrawModdingState();
			if (ui::Section section{ "faq", { .title = "$Menu_Home_FaqHeader", .icon = "question" } })
				ui::Faq("questions", kFaq);
		}
	}

	void AddHomePage()
	{
		AddPage({ .id = "home", .name = "$Menu_Page_Home", .category = kGeneralCategory,
			.summary = "$Menu_Page_HomeSummary", .icon = "house" }, &DrawHome);
		if (!Client().AddAction({ .id = "addictol.copy-diagnostics", .name = "$Menu_Action_CopyDiagnosticsLabel",
				.icon = "clipboard-text", .tooltip = "$Menu_Action_CopyDiagnosticsTooltip", .titleBar = true },
				[](const dmui::ActionEvent& a_event) {
					if (a_event.pressed)
						CopyDiagnostics();
				}))
			LogRefused("addictol.copy-diagnostics"sv);
	}
}

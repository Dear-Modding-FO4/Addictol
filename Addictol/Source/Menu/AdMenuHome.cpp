#include <Menu/AdMenuHome.h>

#include <Core/AdPlugin.h>
#include <Menu/AdMenu.h>
#include <Menu/AdMenuFormatting.h>

#include <DearModdingUI/IconGlyphs.h>
#include <DearModdingUI/UI.h>

#include <array>
#include <cstdio>
#include <cstdint>

namespace Addictol::Menu
{
	namespace
	{
		constexpr dmui::TextStyle kProseText{
			.fontRole = DMUI_FONT_ROLE_SUBTEXT,
			.wrapped = true
		};

		struct ModCheck
		{
			const char* checkKey;
			const char* checkFallback;
			const char* detailKey;
			const char* detailFallback;
		};

		constexpr std::array<ModCheck, 6> kModChecks{
			ModCheck{
				"$Menu_Home_CheckSourceTitle",
				"Is the source public?",
				"$Menu_Home_CheckSourceDetail",
				"If it links CommonLibF4, GPL-3.0 requires it." },
			ModCheck{
				"$Menu_Home_CheckDataTitle",
				"Do the claims come with data?",
				"$Menu_Home_CheckDataDetail",
				"\"+30% FPS\" should arrive with a method and numbers you can reproduce." },
			ModCheck{
				"$Menu_Home_CheckBugsTitle",
				"How does the author handle bug reports?",
				"$Menu_Home_CheckBugsDetail",
				"Engagement and fixes, or deletion and blocking." },
			ModCheck{
				"$Menu_Home_CheckDuplicateTitle",
				"Does it duplicate a fix you already have?",
				"$Menu_Home_CheckDuplicateDetail",
				"Two mods patching the same code is a common cause of crashes." },
			ModCheck{
				"$Menu_Home_CheckFilesTitle",
				"Does the file list make sense?",
				"$Menu_Home_CheckFilesDetail",
				"Stray DLLs, unexplained INIs, and bundled redistributables deserve a question." },
			ModCheck{
				"$Menu_Home_CheckChangelogTitle",
				"Does it say what it actually changes?",
				"$Menu_Home_CheckChangelogDetail",
				"A changelog naming specific systems beats \"various optimizations.\"" }
		};

		void DrawWelcomeSection() noexcept
		{
			dmui::ui::PanelScope panel{ "Welcome" };
			if (!panel)
				return;
			ReportPresentationResult(dmui::DrawStyledText(
				Client(),
				Translate("$Menu_Home_WelcomeTitle", "Welcome to Addictol"),
				{ .fontRole = DMUI_FONT_ROLE_TITLE }));
			dmui::ui::Spacing();
			ReportPresentationResult(dmui::DrawStyledText(
				Client(),
				Translate(
					"$Menu_Home_WelcomeBody",
					"Addictol combines engine fixes, crash fixes, and performance patches "
					"for Fallout 4 in a single F4SE plugin. Use the pages on the left to "
					"inspect live diagnostics and runtime behavior."),
				kProseText));
			dmui::ui::Spacing();
			static const auto overviewGlyph = IconGlyph("info", "Overview");
			ReportPresentationResult(Client().DrawSectionHeader(
				Translate("$Menu_Home_OverviewHeader", "Overview"),
				overviewGlyph));

			const auto counts =
				Plugin::GetSingleton()->GetModules().ModuleOutcomeCounts();
			const auto total =
				counts[0] + counts[1] + counts[2] + counts[3] + counts[4];
			static const auto runtime =
				REX::FModule::GetExecutingModule().GetFileVersion();

			const auto runtimeVersion = MenuUi::Print(
				"%u.%u.%u.%u",
				runtime.major(),
				runtime.minor(),
				runtime.patch(),
				runtime.build());
			const auto runtimeText = FormatTranslated(
				"$Menu_Home_GameRuntime",
				"Game runtime: {}",
				{ runtimeVersion });
			dmui::ui::TextUnformatted(runtimeText.c_str());

			const auto modulesText = FormatTranslated(
				"$Menu_Home_ModulesSummary",
				"Modules: {} installed, {} disabled, {} skipped",
				{
					MenuUi::FormatCount(counts[0]),
					MenuUi::FormatCount(counts[1]),
					MenuUi::FormatCount(counts[2])
				});
			dmui::ui::TextUnformatted(modulesText.c_str());

			const auto failuresText = FormatTranslated(
				"$Menu_Home_ModulesFailures",
				"{} failed query, {} failed install ({} total)",
				{
					MenuUi::FormatCount(counts[3]),
					MenuUi::FormatCount(counts[4]),
					MenuUi::FormatCount(total)
				});
			dmui::ui::TextColored(
				counts[3] == 0 && counts[4] == 0 ?
				dmui::ToUIVec4(ThemeColors().statusSuccess) :
				dmui::ToUIVec4(ThemeColors().statusError),
				"%s",
				failuresText.c_str());
		}

		void DrawQuickLinksSection() noexcept
		{
			dmui::ui::PanelScope panel{ "QuickLinks" };
			if (!panel)
				return;
			static const auto quickLinksGlyph = IconGlyph("link", "Quick Links");
			ReportPresentationResult(Client().DrawSectionHeader(
				Translate("$Menu_Home_QuickLinksHeader", "Quick Links"),
				quickLinksGlyph));

			// Built on first draw: the host resolves icon names, so the client must be connected.
			static const std::array links{
				dmui::Link{
					.label		= Translate("$Menu_Home_LinkNexusLabel", "Nexus Mods"),
					.external	= {
						.targetKind = DMUI_EXTERNAL_TARGET_URI,
						.target = "https://nexusmods.com"
					},
					.note		= Translate("$Menu_Home_LinkNexusNote", "Open Addictol on Nexus Mods in your browser."),
					.glyph		= IconGlyph("arrow-square-out", "Nexus Mods"),
					.action		= dmui::LinkAction::kOpenExternal
				},
				dmui::Link{
					.label		= Translate("$Menu_Home_LinkGitHubLabel", "GitHub"),
					.external	= {
						.targetKind = DMUI_EXTERNAL_TARGET_URI,
						.target = "https://github.com"
					},
					.note		= Translate("$Menu_Home_LinkGitHubNote", "Open Addictol on GitHub in your browser."),
					.glyph		= IconGlyph("github-logo", "GitHub"),
					.action		= dmui::LinkAction::kOpenExternal
				}
			};
			if (!Client().DrawLinkRow("Addictol.QuickLinks", links))
			{
				const auto result = Client().LastResult();
				Notify(DMUI_STATUS_SEVERITY_ERROR,
					Translate("$Menu_Home_LinkFailedNotification",
						"A project link failed. See Addictol.log for details."));
				REX::WARN("Menu: project link row failed, result {}."sv,
					DMUI_ResultToString(result));
			}
		}

		void DrawFaqSection() noexcept
		{
			static const std::array faqEntries {
			dmui::FaqEntry {
				Translate("$Menu_Home_FaqRuntimeQuestion", "Which Fallout 4 runtimes are supported?"),
				Translate("$Menu_Home_FaqRuntimeAnswer", "One Addictol DLL supports OG 1.10.163, NG 1.10.984, and AE 1.11.240.") },
			};

			dmui::ui::PanelScope panel{ "Faq" };
			if (!panel)
				return;
			ReportPresentationResult(Client().DrawSectionHeader(
				Translate("$Menu_Home_FaqHeader", "FAQ"),
				DearModdingUI::PhosphorGlyph::kQuestion));
			ReportPresentationResult(Client().DrawFaq("Addictol.Faq", faqEntries));
		}

		void DrawModdingStateSection() noexcept
		{
			dmui::ui::PanelScope panel{ "ModdingState" };
			if (!panel)
				return;
			ReportPresentationResult(Client().DrawSectionHeader(
				Translate("$Menu_Home_ModdingStateHeader", "On the state of F4SE mods"),
				DearModdingUI::PhosphorGlyph::kShieldCheck));
			ReportPresentationResult(dmui::DrawStyledText(
				Client(),
				Translate(
					"$Menu_Home_ModdingStateGpl",
					"CommonLibF4 is GPL-3.0. If a plugin links it and ships without "
					"source, that is a license violation. Not a style disagreement, "
					"not a preference. A violation. You are entitled to the source. "
					"Ask for it."),
				kProseText));
			dmui::ui::Spacing();
			ReportPresentationResult(dmui::DrawStyledText(
				Client(),
				Translate(
					"$Menu_Home_ModdingStatePractice",
					"The rest isn't a legal matter, just bad practice. Code generated "
					"by a model, understood by nobody, shipped as an engine fix with "
					"no measurement behind it. Implementations lifted out of other "
					"people's mods without permission or credit. Another framework "
					"that does what an existing one already does, splitting the user "
					"base and handing two mods one more way to conflict. Releases "
					"shaped for attention and donation points rather than for being "
					"correct."),
				kProseText));
			dmui::ui::Spacing();
			ReportPresentationResult(dmui::DrawStyledText(
				Client(),
				Translate("$Menu_Home_ModdingStateCheck", "Don't take our word for any of it. Check."),
				kProseText));
			dmui::ui::Spacing();

			ReportPresentationResult(dmui::DrawStyledText(
				Client(),
				Translate("$Menu_Home_BeforeInstallHeader", "Before you install:"),
				kProseText));
			{
				dmui::FontGuard font{ Client(), DMUI_FONT_ROLE_SUBTEXT };
				if (!font.Pushed())
				{
					ReportPresentationResult(false);
					return;
				}
				dmui::ui::Indent();
				for (const auto& entry : kModChecks)
				{
					const auto text = FormatTranslated(
						"$Menu_Home_ModCheckBullet",
						"{} {}",
						{
							Translate(entry.checkKey, entry.checkFallback),
							Translate(entry.detailKey, entry.detailFallback)
						});
					ReportPresentationResult(Client().DrawBulletText(text.c_str()));
				}
				dmui::ui::Unindent();
				ReportPresentationResult(font.End());
			}
			dmui::ui::Spacing();

			ReportPresentationResult(dmui::DrawStyledText(
				Client(),
				Translate(
					"$Menu_Home_MidnightRideNote",
					"New to this? The Midnight Ride is a maintained, opinionated "
					"guide that gets you to a stable Fallout 4 without guesswork. "
					"Start there, then add."),
				kProseText));
		}
	}

	void DrawHomePage([[maybe_unused]] void* a_userData) noexcept
	{
		DrawWelcomeSection();
		DrawQuickLinksSection();
		DrawModdingStateSection();
		DrawFaqSection();
	}

	void CopyDiagnosticsSummaryToClipboard(
		[[maybe_unused]] void* a_userData) noexcept
	{
		const auto counts =
			Plugin::GetSingleton()->GetModules().ModuleOutcomeCounts();
		const auto total =
			counts[0] + counts[1] + counts[2] + counts[3] + counts[4];
		static const auto runtime =
			REX::FModule::GetExecutingModule().GetFileVersion();

		const auto runtimeVersion = MenuUi::Print(
			"%u.%u.%u.%u",
			runtime.major(),
			runtime.minor(),
			runtime.patch(),
			runtime.build());

		const auto runtimeLine = FormatTranslated(
			"$Menu_Home_GameRuntime",
			"Game runtime: {}",
			{ runtimeVersion });

		const auto modulesLine = FormatTranslated(
			"$Menu_Home_DiagnosticsModulesLine",
			"Addictol modules: {} installed, {} disabled, {} skipped, "
			"{} failed query, {} failed install ({} total)",
			{
				MenuUi::FormatCount(counts[0]),
				MenuUi::FormatCount(counts[1]),
				MenuUi::FormatCount(counts[2]),
				MenuUi::FormatCount(counts[3]),
				MenuUi::FormatCount(counts[4]),
				MenuUi::FormatCount(total)
			});

		const auto summary = runtimeLine + "\n" + modulesLine;
		dmui::ui::SetClipboardText(summary.c_str());
		if (dmui::ui::LastResult() == DMUI_RESULT_OK)
			Notify(DMUI_STATUS_SEVERITY_SUCCESS, Translate("$Menu_Home_DiagnosticsCopied", "Diagnostics copied."));
		else
			Notify(DMUI_STATUS_SEVERITY_ERROR, Translate("$Menu_Home_DiagnosticsCopyFailed", "Could not copy diagnostics."));
	}
}

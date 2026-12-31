#include <Menu/AdMenuChangelog.h>

#include <Menu/AdMenu.h>
#include <Menu/AdMenuPages.h>

#include <REX/W32/KERNEL32.h>
#include <resource_version2.h>

#include <Windows.h>

#undef ERROR

namespace Addictol::Menu
{
	namespace
	{
		[[nodiscard]] ChangelogHistory LoadChangelog()
		{
			ChangelogHistory result;
			const auto module = REX::W32::GetCurrentModule();
			if (!module)
			{
				result.error = "current module handle is unavailable";
				return result;
			}
			const auto nativeModule = reinterpret_cast<HMODULE>(module);

			const auto resource = ::FindResourceW(
				nativeModule,
				MAKEINTRESOURCEW(IDR_CHANGELOG),
				MAKEINTRESOURCEW(10));
			if (!resource)
			{
				result.error = "RCDATA resource was not found";
				return result;
			}

			const auto size = ::SizeofResource(nativeModule, resource);
			if (size == 0)
			{
				result.error = "RCDATA resource is empty";
				return result;
			}
			const auto loaded = ::LoadResource(nativeModule, resource);
			if (!loaded)
			{
				result.error = "RCDATA resource could not be loaded";
				return result;
			}
			const auto* data = static_cast<const char*>(::LockResource(loaded));
			if (!data)
			{
				result.error = "RCDATA resource could not be read";
				return result;
			}
			return ParseChangelogHistory({ data, size });
		}

		[[nodiscard]] const ChangelogHistory& Changelog() noexcept
		{
			static const auto history = [] {
				auto result = LoadChangelog();
				if (!result.error.empty())
				{
					REX::ERROR("Menu: changelog unavailable: {}"sv, result.error);
				}
				return result;
			}();
			return history;
		}

		void DrawChangelog()
		{
			const auto& history = Changelog();
			if (!history.error.empty())
			{
				ui::Text("$Menu_Changelog_Unavailable", { .tone = Tone::kError, .wrap = true });
				return;
			}
			for (const auto& release : history.releases)
			{
				if (ui::Section section{ release.version, { .title = release.version, .icon = "none",
						.collapsible = true, .collapsed = &release != &history.releases.front() } })
				{
					for (const auto& item : release.items)
						ui::Text(item, { .wrap = true, .bullet = true });
				}
			}
		}
	}

	void AddChangelogPage()
	{
		AddPage({ .id = "changelog", .name = "$Menu_Page_Changelog", .category = kGeneralCategory,
			.summary = "$Menu_Page_ChangelogSummary", .icon = "notebook", .sortKey = 300 }, &DrawChangelog);
	}
}

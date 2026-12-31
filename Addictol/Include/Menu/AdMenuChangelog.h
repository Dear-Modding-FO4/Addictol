#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Addictol::Menu
{
	struct ChangelogGroup
	{
		// Empty for bullets directly under a release.
		std::string title;
		std::vector<std::string> items;
	};

	struct ChangelogRelease
	{
		std::string version;
		// Empty when the heading has none.
		std::string date;
		std::vector<ChangelogGroup> groups;
	};

	struct ChangelogHistory
	{
		std::vector<ChangelogRelease> releases;
		std::string error;
	};

	[[nodiscard]] inline ChangelogHistory ParseChangelogHistory(
		std::string_view a_text)
	{
		ChangelogHistory result;
		size_t position{ 0 };
		size_t lineNumber{ 0 };
		bool sawTitle{ false };

		const auto fail = [&](std::string a_reason) {
			result.releases.clear();
			result.error =
				"line " + std::to_string(lineNumber) + ": " + std::move(a_reason);
		};

		const auto hasEmptyGroup = [&] {
			return !result.releases.empty() &&
				(result.releases.back().groups.empty() || result.releases.back().groups.back().items.empty());
		};

		while (position < a_text.size())
		{
			const auto end = a_text.find('\n', position);
			auto line = a_text.substr(
				position,
				end == std::string_view::npos ? a_text.size() - position : end - position);
			position = end == std::string_view::npos ? a_text.size() : end + 1;
			++lineNumber;
			if (line.ends_with('\r'))
				line.remove_suffix(1);

			if (!sawTitle)
			{
				if (line != "# Changelog")
				{
					fail("expected '# Changelog'");
					return result;
				}
				sawTitle = true;
				continue;
			}
			if (line.empty())
				continue;
			if (line.starts_with("## "))
			{
				if (line.size() == 3)
				{
					fail("empty release heading");
					return result;
				}
				if (hasEmptyGroup())
				{
					fail("release or group has no items");
					return result;
				}
				constexpr std::string_view dateMark{ " - " };
				const auto heading = line.substr(3);
				const auto mark = heading.find(dateMark);
				result.releases.push_back({
					.version = std::string{ heading.substr(0, mark) },
					.date = std::string{ mark == std::string_view::npos ?
						std::string_view{} : heading.substr(mark + dateMark.size()) }
				});
				continue;
			}
			if (line.starts_with("### "))
			{
				if (result.releases.empty())
				{
					fail("group appears before a release");
					return result;
				}
				if (line.size() == 4)
				{
					fail("empty group heading");
					return result;
				}
				auto& groups = result.releases.back().groups;
				if (!groups.empty() && groups.back().items.empty())
				{
					fail("group has no items");
					return result;
				}
				groups.push_back({ std::string{ line.substr(4) }, {} });
				continue;
			}
			if (line.starts_with("- "))
			{
				if (result.releases.empty())
				{
					fail("bullet appears before a release");
					return result;
				}
				if (line.size() == 2)
				{
					fail("empty bullet");
					return result;
				}
				auto& groups = result.releases.back().groups;
				if (groups.empty())
					groups.emplace_back();
				groups.back().items.emplace_back(line.substr(2));
				continue;
			}

			fail("unsupported content");
			return result;
		}

		if (!sawTitle)
		{
			lineNumber = 1;
			fail("expected '# Changelog'");
		}
		else if (result.releases.empty())
		{
			fail("no releases");
		}
		else if (hasEmptyGroup())
		{
			fail("release or group has no items");
		}
		return result;
	}
}

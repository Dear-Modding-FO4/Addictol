#include <Menu/AdMenuChangelog.h>

#include <Menu/AdMenu.h>
#include <Menu/AdMenuPages.h>

#include <DearModdingUI/Draw.h>

#include <REX/W32/KERNEL32.h>
#include <resource_version2.h>

#include <Windows.h>

#include <algorithm>
#include <array>
#include <set>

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

		struct GroupStyle
		{
			std::string_view title;
			const char* label;
			uint32_t ui::ThemeTokens::*color;
		};

		constexpr std::array kGroupStyles{
			GroupStyle{ "Requirements", "$Menu_Changelog_Requirements", &ui::ThemeTokens::accent },
			GroupStyle{ "Added", "$Menu_Changelog_Added", &ui::ThemeTokens::success },
			GroupStyle{ "Changed", "$Menu_Changelog_Changed", &ui::ThemeTokens::info },
			GroupStyle{ "Fixed", "$Menu_Changelog_Fixed", &ui::ThemeTokens::warning },
			GroupStyle{ "Removed", "$Menu_Changelog_Removed", &ui::ThemeTokens::error },
			GroupStyle{ "Credits", "$Menu_Changelog_Credits", &ui::ThemeTokens::muted }
		};

		// The changes start at one column, right of the widest label.
		constexpr float kLabelUnits{ 6.5f };

		constexpr float kVersionScale{ 1.25f };

		[[nodiscard]] constexpr uint32_t WithOpacity(uint32_t a_color, float a_opacity) noexcept
		{
			return (a_color & 0xFFFFFF00u) | static_cast<uint32_t>(a_opacity * 255.0f);
		}

		void DrawChevron(ui::Shapes& a_shapes, ui::Vec2 a_center, float a_size, uint32_t a_color, bool a_open)
		{
			const auto along = a_size * 0.5f;
			const auto across = a_size * 0.25f;
			const std::array points = a_open ?
				std::array{ ui::Vec2{ a_center.x - along, a_center.y - across }, ui::Vec2{ a_center.x, a_center.y + across },
					ui::Vec2{ a_center.x + along, a_center.y - across } } :
				std::array{ ui::Vec2{ a_center.x - across, a_center.y - along }, ui::Vec2{ a_center.x + across, a_center.y },
					ui::Vec2{ a_center.x - across, a_center.y + along } };
			a_shapes.Polyline(points, a_color, a_size * 0.2f);
		}

		// True on the frame the header is pressed.
		[[nodiscard]] bool DrawReleaseHeader(const ChangelogRelease& a_release, bool a_open)
		{
			const auto area = ui::Canvas("header", { .heightUnits = 2.0f, .focusable = true });
			const auto theme = ui::Theme();
			const auto metrics = ui::Metrics();
			const auto unit = metrics.unit;
			const auto centerY = area.At(0.0f, 0.5f).y;
			auto versionRight = area.min.x;
			{
				const ui::Font font{ dmui::FontRole::kHeading };
				const auto version = Client().Translate(
					a_release.version == "Unreleased" ? "$Menu_Changelog_Unreleased" : a_release.version.c_str());
				const auto measured = ui::MeasureText(version);
				const ui::Vec2 size{ measured.x * kVersionScale, measured.y * kVersionScale };
				const auto fontSize = ui::Metrics().fontSize * kVersionScale;
				versionRight += size.x;
				ui::Draw([&](ui::Shapes& a_shapes) {
					if (area.hovered || area.focused)
						a_shapes.RectFilled({ area.min.x - unit * 0.4f, area.min.y }, { area.max.x + unit * 0.4f, area.max.y }, theme.rowAlt, metrics.frameRounding);
					a_shapes.Text({ area.min.x, centerY - size.y * 0.5f }, theme.text, version, fontSize);
				});
			}
			size_t changes{ 0 };
			for (const auto& group : a_release.groups)
				changes += group.items.size();
			const auto count = Format(changes == 1 ? "$Menu_Changelog_CountSingle" : "$Menu_Changelog_CountMultiple", changes);
			const auto textY = centerY - ui::MeasureText(count).y * 0.5f;
			ui::Draw([&](ui::Shapes& a_shapes) {
				a_shapes.Text({ (std::max)(area.min.x + kLabelUnits * unit, versionRight + unit), textY }, theme.muted, count);
				if (!a_release.date.empty())
					a_shapes.Text({ area.max.x - unit * 1.8f - ui::MeasureText(a_release.date).x, textY }, theme.muted, a_release.date);
				DrawChevron(a_shapes, { area.max.x - unit * 0.7f, centerY }, unit * 0.6f, theme.muted, a_open);
			});
			return area.pressed;
		}

		struct ChangeText
		{
			std::string_view summary;
			std::string_view details;
			std::string_view module;

			[[nodiscard]] bool HasDetails() const noexcept { return !details.empty() || !module.empty(); }
		};

		// "<first sentence>. <details> (<module>)", with the last two optional.
		[[nodiscard]] ChangeText SplitChange(std::string_view a_change)
		{
			ChangeText change;
			if (const auto open = a_change.rfind(" ("); open != std::string_view::npos && a_change.ends_with(')'))
			{
				change.module = a_change.substr(open + 2, a_change.size() - open - 3);
				a_change = a_change.substr(0, open);
			}
			const auto stop = a_change.find(". ");
			change.summary = a_change.substr(0, stop == std::string_view::npos ? stop : stop + 1);
			if (stop != std::string_view::npos)
				change.details = a_change.substr(stop + 2);
			return change;
		}

		void DrawDetails(const ChangeText& a_change)
		{
			std::string text{ a_change.details };
			if (!a_change.module.empty())
			{
				if (!text.empty())
					text += ' ';
				text += Format("$Menu_Changelog_Module", a_change.module);
			}
			const ui::Font font{ dmui::FontRole::kSubtext };
			ui::Text(text, { .tone = Tone::kMuted, .wrap = true });
		}

		void DrawGroupLabel(const ChangelogGroup& a_group, ui::Vec2 a_position)
		{
			const auto style = std::ranges::find(kGroupStyles, a_group.title, &GroupStyle::title);
			const auto known = style != kGroupStyles.end();
			const auto theme = ui::Theme();
			const auto metrics = ui::Metrics();
			const auto color = known ? theme.*(style->color) : theme.muted;
			const auto label = Client().Translate(known ? style->label : a_group.title.c_str());
			const ui::Vec2 padding{ metrics.unit * 0.5f, metrics.unit * 0.14f };
			const ui::Font font{ dmui::FontRole::kSubtext };
			const auto size = ui::MeasureText(label);
			const auto top = a_position.y + (metrics.unit - size.y) * 0.5f;
			ui::Draw([&](ui::Shapes& a_shapes) {
				a_shapes.RectFilled(
					{ a_position.x, top - padding.y },
					{ a_position.x + size.x + padding.x * 2.0f, top + size.y + padding.y },
					WithOpacity(color, 0.16f), metrics.frameRounding);
				a_shapes.Text({ a_position.x + padding.x, top }, color, label);
			});
		}

		void DrawGroup(const ChangelogGroup& a_group)
		{
			const auto rule = ui::Canvas("rule", { .heightUnits = 0.6f });
			ui::Draw([&](ui::Shapes& a_shapes) {
				a_shapes.Line(rule.min, { rule.max.x, rule.min.y }, WithOpacity(ui::Theme().text, 0.08f));
			});
			if (a_group.title.empty())
			{
				for (const auto& item : a_group.items)
				{
					const auto change = SplitChange(item);
					ui::Text(change.summary, { .wrap = true });
					if (change.HasDetails())
						DrawDetails(change);
					ui::Spacing();
				}
				return;
			}
			// Details get their own line, so the label centers on the first summary.
			if (ui::Layout columns{ "changes", { ui::Units(kLabelUnits), ui::Fill() } })
			{
				for (const auto& item : a_group.items)
				{
					const auto first = &item == &a_group.items.front();
					const auto change = SplitChange(item);
					columns.Next();
					if (first)
						DrawGroupLabel(a_group, ui::Canvas("label", { .heightUnits = 1.0f }).min);
					columns.Next();
					if (!first)
						ui::Spacing();
					ui::Text(change.summary, { .wrap = true });
					if (change.HasDetails())
					{
						columns.Next();
						columns.Next();
						DrawDetails(change);
					}
				}
			}
			ui::Spacing();
		}

		void DrawChangelog()
		{
			const auto& history = Changelog();
			if (!history.error.empty())
			{
				ui::Text("$Menu_Changelog_Unavailable", { .tone = Tone::kError, .wrap = true });
				return;
			}
			static std::set<std::string_view> s_open{ history.releases.front().version };
			for (const auto& release : history.releases)
			{
				if (ui::Panel card{ release.version })
				{
					const auto open = s_open.contains(release.version);
					if (DrawReleaseHeader(release, open))
					{
						if (open)
							s_open.erase(release.version);
						else
							s_open.insert(release.version);
					}
					if (open)
					{
						for (const auto& group : release.groups)
						{
							const ui::Id id{ group.title };
							DrawGroup(group);
						}
					}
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

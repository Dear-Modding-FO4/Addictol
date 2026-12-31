#include <Core/Settings/AdSettings.h>
#include <Menu/AdMenu.h>
#include <Menu/AdMenuPages.h>
#include <Modules/AdFacegenExceptions.h>

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace Addictol::Menu
{
	namespace
	{
		struct Editor
		{
			bool open{ false };
			bool focusName{ false };
			// Empty while adding.
			std::optional<size_t> index;
			// The entries it was opened on; a reload closes it.
			uint64_t revision{ 0 };
			dmui::TextInputValue name;
			dmui::TextInputValue formID;
			dmui::TextInputValue plugin;
			// The load order captured when the editor opens.
			std::vector<std::string> plugins;
			std::vector<size_t> completions;
			size_t selected{ 0 };
		};

		Editor g_editor;
		FacegenExceptionSnapshot g_snapshot;

		[[nodiscard]] const char* StatusLabel(FacegenExceptionStatus a_status) noexcept
		{
			switch (a_status)
			{
			case FacegenExceptionStatus::kResolved:
				return "$Menu_Facegen_Status_Resolved";
			case FacegenExceptionStatus::kPluginNotFound:
				return "$Menu_Facegen_Status_PluginNotFound";
			case FacegenExceptionStatus::kMissingPluginName:
				return "$Menu_Facegen_Status_MissingPluginName";
			case FacegenExceptionStatus::kFatalError:
				return "$Menu_Facegen_Status_FatalError";
			case FacegenExceptionStatus::kEmptyValue:
				return "$Menu_Facegen_Status_EmptyValue";
			case FacegenExceptionStatus::kMalformedFormID:
				return "$Menu_Facegen_Status_MalformedFormID";
			case FacegenExceptionStatus::kDataNotReady:
				return "$Menu_Facegen_Status_DataNotReady";
			}
			return "$Menu_Facegen_Status_Unknown";
		}

		[[nodiscard]] Tone StatusTone(FacegenExceptionStatus a_status) noexcept
		{
			if (a_status == FacegenExceptionStatus::kResolved)
				return Tone::kInherit;
			return a_status == FacegenExceptionStatus::kEmptyValue ? Tone::kWarning : Tone::kError;
		}

		[[nodiscard]] std::string FormatFormID(uint32_t a_formID)
		{
			return std::format("0x{:08X}", a_formID);
		}

		[[nodiscard]] std::vector<FacegenExceptionDraft> CurrentEntries()
		{
			std::vector<FacegenExceptionDraft> entries;
			for (const auto& record : g_snapshot.entries)
			{
				auto parsed = ParseFacegenExceptionValue(record.rawValue);
				entries.push_back({ record.key, std::move(parsed.formID), std::move(parsed.pluginName) });
			}
			return entries;
		}

		void Reload()
		{
			const auto result = ReloadFacegenExceptions();
			if (result.success)
				Notify(Severity::kSuccess, "$Menu_Facegen_Notify_Reloaded");
			else
				Notify(Severity::kError, result.error);
		}

		void ConfirmRemove(const FacegenExceptionRecord& a_record)
		{
			Confirm("$Menu_Facegen_Confirm_RemoveTitle", Format("$Menu_Facegen_Confirm_RemoveBody", a_record.key),
				"$Menu_Facegen_Action_Remove",
				[key = a_record.key](std::string_view) -> std::optional<std::string> {
					auto entries = CurrentEntries();
					std::erase_if(entries, [&](const auto& a_entry) { return a_entry.key == key; });
					if (auto result = SaveFacegenExceptions(entries); !result.success)
						return std::move(result.error);
					return std::nullopt;
				});
		}

		void OpenEditor(std::optional<size_t> a_index)
		{
			FacegenExceptionDraft entry;
			if (a_index)
				entry = CurrentEntries()[*a_index];
			g_editor = {
				.open = true,
				.focusName = true,
				.index = a_index,
				.revision = g_snapshot.revision,
				.name = dmui::TextInputValue{ entry.key },
				.formID = dmui::TextInputValue{ entry.formID },
				.plugin = dmui::TextInputValue{ entry.pluginName.value_or("") },
				.plugins = LoadedPluginNames()
			};
		}

		void UpdateCompletions()
		{
			g_editor.completions.clear();
			g_editor.selected = 0;
			const std::string_view typed{ g_editor.plugin.Text() };
			if (typed.empty())
				return;
			for (size_t index = 0; index < g_editor.plugins.size(); ++index)
			{
				const std::string_view name{ g_editor.plugins[index] };
				if (name.size() > typed.size() && FacegenExceptionKeysEqual(name.substr(0, typed.size()), typed))
					g_editor.completions.push_back(index);
			}
		}

		void DrawCompletions(const ui::TextEdit& a_edit)
		{
			constexpr size_t kMaximumShown{ 8 };
			if (!a_edit.active || g_editor.completions.empty())
				return;
			const ui::Placement below{ .position = { a_edit.caretPosition.x, a_edit.caretPosition.y + a_edit.lineHeight * 1.5f } };
			if (ui::Tooltip tooltip{ { .placement = below } })
			{
				const auto first = g_editor.selected < kMaximumShown ? 0 : g_editor.selected - kMaximumShown + 1;
				const auto last = (std::min)(g_editor.completions.size(), first + kMaximumShown);
				for (auto index = first; index < last; ++index)
					ui::Text(g_editor.plugins[g_editor.completions[index]],
						{ .tone = index == g_editor.selected ? Tone::kAccent : Tone::kInherit });
				ui::Text("$Menu_Facegen_CompletionHint", { .tone = Tone::kMuted });
			}
		}

		[[nodiscard]] ui::TextEdit DrawPluginInput()
		{
			const auto edit = ui::TextInput("plugin", g_editor.plugin,
				{ .historyKeys = true, .completionKey = true, .captureCancel = true });
			if (edit.changed)
				UpdateCompletions();
			if (const auto count = g_editor.completions.size())
			{
				if (edit.historyNext)
					g_editor.selected = (g_editor.selected + 1) % count;
				if (edit.historyPrevious)
					g_editor.selected = (g_editor.selected + count - 1) % count;
				if (edit.completion)
				{
					g_editor.plugin.Replace(g_editor.plugins[g_editor.completions[g_editor.selected]]);
					UpdateCompletions();
				}
			}
			DrawCompletions(edit);
			return edit;
		}

		void SaveEditor(const FacegenExceptionDraft& a_entry, std::vector<FacegenExceptionDraft> a_entries)
		{
			if (g_editor.index)
				a_entries[*g_editor.index] = a_entry;
			else
				a_entries.push_back(a_entry);
			if (const auto result = SaveFacegenExceptions(a_entries); !result.success)
				return Notify(Severity::kError, result.error);
			g_editor.open = false;
		}

		void DrawEditor()
		{
			g_editor.open = g_editor.open && g_editor.revision == g_snapshot.revision;
			if (!g_editor.open)
				return;
			if (ui::Panel panel{ "editor" })
			{
				{
					const ui::Font font{ dmui::FontRole::kHeading };
					ui::Text(g_editor.index ? "$Menu_Facegen_Editor_EditTitle" : "$Menu_Facegen_Editor_AddTitle");
				}
				auto submitted = false;
				auto canceled = false;
				const auto track = [&](const ui::TextEdit& a_edit) {
					submitted |= a_edit.submitted;
					canceled |= a_edit.canceled;
				};
				if (ui::Layout grid{ "fields", { ui::Fit(), ui::Units(18) } })
				{
					grid.Next();
					ui::Text("$Menu_Facegen_Editor_KeyLabel");
					grid.Next();
					track(ui::TextInput("name", g_editor.name,
						{ .captureCancel = true, .requestFocus = std::exchange(g_editor.focusName, false) }));
					grid.Next();
					ui::Text("$Menu_Facegen_Editor_FormIDLabel");
					grid.Next();
					track(ui::TextInput("form-id", g_editor.formID, { .hint = "0x00000800", .captureCancel = true }));
					grid.Next();
					ui::Text("$Menu_Facegen_Editor_PluginLabel");
					grid.Next();
					track(DrawPluginInput());
				}

				FacegenExceptionDraft entry{ g_editor.name.Text(), g_editor.formID.Text(), std::nullopt };
				if (!g_editor.plugin.Empty())
					entry.pluginName = g_editor.plugin.Text();
				const auto entries = CurrentEntries();
				const auto validation = ValidateFacegenException(entry, entries, g_editor.index);
				if (validation.valid)
					ui::Text(Format("$Menu_Facegen_Editor_Resolved", FormatFormID(*validation.resolvedFormID)), { .tone = Tone::kSuccess });
				else
					ui::Text(validation.message, { .tone = Tone::kError });

				if (ui::Layout buttons{ "buttons", { ui::Fit(), ui::Fit() } })
				{
					buttons.Next();
					submitted |= ui::Button({ .label = g_editor.index ? "$Menu_Facegen_Editor_UpdateButton" : "$Menu_Facegen_Editor_AddButton",
						.style = ui::ButtonStyle::kPrimary, .enabled = validation.valid });
					buttons.Next();
					canceled |= ui::Button({ .label = "$Menu_Common_Cancel" });
				}
				if (canceled)
					g_editor.open = false;
				else if (submitted && validation.valid)
					SaveEditor(entry, entries);
			}
		}

		[[nodiscard]] size_t UnresolvedCount() noexcept
		{
			return static_cast<size_t>(std::ranges::count_if(g_snapshot.entries, [](const auto& a_entry) {
				return a_entry.status != FacegenExceptionStatus::kResolved;
			}));
		}

		void AddFileState(std::vector<ValueRow>& a_rows, bool a_enabled)
		{
			const auto add = [&](std::string_view a_label, bool a_found) {
				a_rows.push_back({ a_label, a_found ? "$Menu_Facegen_Config_Found" : "$Menu_Facegen_Config_Missing",
					a_found ? Tone::kSuccess : Tone::kWarning });
			};
			if (!g_snapshot.readAttempted)
			{
				a_rows.push_back({ "$Menu_Facegen_Config_IniStateLabel",
					a_enabled ? "$Menu_Facegen_Config_NotReadYet" : "$Menu_Facegen_Config_NotReadDisabled" });
				return;
			}
			add("$Menu_Facegen_Config_IniStateLabel"sv, g_snapshot.iniFound);
			if (g_snapshot.iniFound)
				add("$Menu_Facegen_Config_SectionLabel"sv, g_snapshot.sectionFound);
		}

		void DrawStatus()
		{
			const auto enabled = bPatchesFacegen.GetValue();
			const auto debugOutput = bAdditionalDbgFacegenOutput.GetValue();
			const auto unresolved = UnresolvedCount();
			if (ui::Section section{ "status", { .title = "$Menu_Facegen_Overview_Header", .icon = "info" } })
			{
				const auto state = [](bool a_enabled) { return a_enabled ? "$Menu_Common_Enabled" : "$Menu_Common_Disabled"; };
				std::vector<ValueRow> rows{
					{ "$Menu_Facegen_Overview_ModuleLabel", state(enabled), enabled ? Tone::kSuccess : Tone::kWarning },
					{ "$Menu_Facegen_Overview_EffectiveLabel", std::to_string(enabled ? g_snapshot.effectiveExceptionCount : 0) },
					{ "$Menu_Facegen_Overview_CoverageLabel",
						Format("$Menu_Facegen_Overview_CoverageValue", kFacegenPrimaryExceptions.size(), g_snapshot.entries.size() - unresolved) },
					{ "$Menu_Facegen_Overview_DebugOutputLabel", state(debugOutput) },
					{ "$Menu_Facegen_Config_FileLabel", std::string{ kFacegenExceptionsPath } }
				};
				AddFileState(rows, enabled);
				DrawValues("status", rows);

				if (!enabled)
					ui::Text("$Menu_Facegen_Overview_InactiveWarning", { .tone = Tone::kWarning, .wrap = true });
				if (unresolved)
					ui::Text(Format(unresolved == 1 ? "$Menu_Facegen_Overview_FailureSingle" : "$Menu_Facegen_Overview_FailureMultiple", unresolved),
						{ .tone = Tone::kError, .wrap = true });
				else if (!debugOutput)
					ui::Text("$Menu_Facegen_Overview_DebugHint", { .tone = Tone::kMuted, .wrap = true });
			}
		}

		void DrawPrimaryExceptions()
		{
			if (ui::Section section{ "primary", { .title = "$Menu_Facegen_Primary_Header", .icon = "none",
					.count = static_cast<uint32_t>(kFacegenPrimaryExceptions.size()), .collapsible = true, .collapsed = true } })
			{
				ui::Text("$Menu_Facegen_Primary_Desc", { .tone = Tone::kMuted, .wrap = true });
				if (ui::Table table{ "primary", { .columns = {
						{ .label = "$Menu_Facegen_Column_Name", .cell = ui::Fill(3) },
						{ .label = "$Menu_Facegen_Column_FormID", .cell = ui::Fill(1) } } } })
				{
					for (const auto& exception : kFacegenPrimaryExceptions)
					{
						table.Next();
						ui::Text(exception.name);
						table.Next();
						ui::Text(FormatFormID(exception.formID));
					}
				}
			}
		}

		void DrawEmptyState()
		{
			const auto explain = [](const char* a_problem, const char* a_hint, Tone a_tone) {
				ui::Text(a_problem, { .tone = a_tone, .wrap = true });
				if (a_hint)
					ui::Text(a_hint, { .tone = Tone::kMuted, .wrap = true });
			};
			if (!g_snapshot.readAttempted)
				explain("$Menu_Facegen_Empty_NotRead", nullptr, Tone::kMuted);
			else if (!g_snapshot.iniFound)
				explain("$Menu_Facegen_Empty_IniNotFound", "$Menu_Facegen_Empty_IniNotFoundHint", Tone::kError);
			else if (!g_snapshot.sectionFound)
				explain("$Menu_Facegen_Empty_SectionNotFound", "$Menu_Facegen_Empty_SectionNotFoundHint", Tone::kError);
			else
				explain("$Menu_Facegen_Empty_NoEntries", "$Menu_Facegen_Empty_FormatHint", Tone::kMuted);
		}

		void DrawEntry(const ui::Table& a_table, size_t a_index)
		{
			const auto& record = g_snapshot.entries[a_index];
			a_table.Next();
			ui::Text(record.key);
			a_table.Next();
			ui::Text(ParseFacegenExceptionValue(record.rawValue).formID);
			a_table.Next();
			ui::Text(record.pluginName.value_or("-"));
			a_table.Next();
			ui::Text(record.resolvedFormID ? FormatFormID(*record.resolvedFormID) : "-");
			a_table.Next();
			ui::Text(StatusLabel(record.status), { .tone = StatusTone(record.status) });
			a_table.Next();
			if (ui::Button({ .icon = "pencil-simple", .id = "edit", .tooltip = "$Menu_Facegen_Action_Edit", .style = ui::ButtonStyle::kSubtle }))
				OpenEditor(a_index);
			a_table.Next();
			if (ui::Button({ .icon = "trash", .id = "remove", .tooltip = "$Menu_Facegen_Action_Remove", .style = ui::ButtonStyle::kSubtle }))
				ConfirmRemove(record);
		}

		void DrawUserExceptions()
		{
			if (ui::Section section{ "user", { .title = "$Menu_Facegen_User_Header", .icon = "user",
					.count = static_cast<uint32_t>(g_snapshot.entries.size()) } })
			{
				if (ui::Layout line{ "header", { ui::Fill(), ui::Fit() } })
				{
					line.Next();
					ui::Text("$Menu_Facegen_ApplyNote", { .tone = Tone::kMuted, .wrap = true });
					line.Next();
					// Saving before the file was read would drop its entries.
					if (ui::Button({ .label = "$Menu_Facegen_Action_Add", .icon = "plus", .enabled = g_snapshot.sectionFound && !g_editor.open }))
						OpenEditor(std::nullopt);
				}
				DrawEditor();
				const ui::Disabled editing{ g_editor.open };
				if (g_snapshot.entries.empty())
					DrawEmptyState();
				else if (ui::Table table{ "user", { .columns = {
							 { .label = "$Menu_Facegen_Column_Key", .cell = ui::Fill(3) },
							 { .label = "$Menu_Facegen_Column_FormID", .cell = ui::Fill(2) },
							 { .label = "$Menu_Facegen_Column_Plugin", .cell = ui::Fill(3) },
							 { .label = "$Menu_Facegen_Column_ResolvedFormID", .cell = ui::Fill(2) },
							 { .label = "$Menu_Facegen_Column_Status", .cell = ui::Fill(2) },
							 { .cell = ui::Fit() },
							 { .cell = ui::Fit() } } } })
				{
					for (size_t index = 0; index < g_snapshot.entries.size(); ++index)
					{
						const ui::Id row{ index };
						DrawEntry(table, index);
					}
				}
			}
		}

		void DrawFacegenExceptions()
		{
			g_snapshot = GetFacegenExceptionSnapshot();
			DrawStatus();
			DrawUserExceptions();
			DrawPrimaryExceptions();
		}
	}

	void ReportUnresolvedFacegenExceptions()
	{
		for (const auto& entry : GetFacegenExceptionSnapshot().entries)
		{
			if (entry.status != FacegenExceptionStatus::kResolved)
				ReportOnce(Severity::kWarning, kFacegenExceptionsPath,
					Format("$Menu_Facegen_HealthSummary", entry.key, Client().Translate(StatusLabel(entry.status))));
		}
	}

	void AddFacegenExceptionsPage()
	{
		const auto page = AddPage({ .id = "facegen-exceptions", .name = "$Menu_Page_FacegenExceptions", .category = kDiagnosticsCategory,
			.summary = "$Menu_Page_FacegenExceptionsSummary", .icon = "files", .sortKey = 900 }, &DrawFacegenExceptions);
		if (!Client().AddAction({ .id = "addictol.reload-facegen-exceptions", .name = "$Menu_Facegen_Action_Reload",
				.icon = "arrow-clockwise", .page = page },
				[](const dmui::ActionEvent& a_event) {
					if (a_event.pressed)
						Reload();
				}))
			LogRefused("addictol.reload-facegen-exceptions"sv);
	}
}

#pragma once

#include <string_view>
#include <string>

#include <F4SE/F4SE.h>
#include <RE/S/Setting.h>

namespace RE
{
	class TESForm;
	class TESObjectREFR;
}

namespace Addictol
{
	class Module;

	using namespace std::literals;

	bool ExecuteCommand(std::string_view a_command, RE::TESObjectREFR* a_targetRef, bool a_silent);

	// easy + formatted way to log form details like formid, editorid (if loaded), and plugin:
	//	{FormID: 0x123456, EditorID: "ExampleForm", Plugin: "Example.esp"}
	std::string GetFormInfo(RE::TESForm* a_form);

	// Null with a Skip reason unless it has a_type; final from kGameDataReady.
	[[nodiscard]] RE::Setting* FindINISetting(const Module& a_module, std::string_view a_name, RE::Setting::SETTING_TYPE a_type) noexcept;

	std::string GetMessagingInterfaceString(F4SE::MessagingInterface::Message* a_msg) noexcept;
}
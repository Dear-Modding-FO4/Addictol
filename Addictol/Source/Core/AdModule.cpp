#include <Core/AdModule.h>

#include <RE/C/ConsoleLog.h>

namespace Addictol
{
	Module::Module(const char* a_name, const REX::TOML::Bool<>* a_option,
		std::initializer_list<uint32_t> a_listeners, bool a_papyrusListener) :
		name(a_name),
		option(a_option),
		papyrusListener(a_papyrusListener)
	{
		for (auto bit : a_listeners)
			listener_messages.set(bit);
	}

	bool Module::HasListener(uint32_t a_msgType) noexcept
	{
		return listener_messages[a_msgType];
	}

	bool Module::HasPapyrusListener() noexcept
	{
		return papyrusListener;
	}

	bool Module::HasProcessDefender() noexcept
	{
		// default value
		return false;
	}

	void Module::Skip(std::string_view a_reason) const noexcept
	{
		skipped = true;
		skipReason.assign(a_reason);

		// Preload has no task interface; the log still records the reason.
		const auto* tasks = F4SE::GetTaskInterface();
		if (!tasks)
			return;
		tasks->AddTask([a_name = name, a_reason = skipReason]()
		{
			if (auto* log = RE::ConsoleLog::GetSingleton())
				log->Log("Addictol module '{}' skipped: {}.", a_name, a_reason);
		});
	}

	bool Module::SkipMismatch(std::string_view a_site) const noexcept
	{
		Skip(std::format("unexpected game code in {}; unsupported runtime or another plugin patched it", a_site));
		return false;
	}

	void Module::ClearSkip() const noexcept
	{
		skipped = false;
		skipReason.clear();
	}
}
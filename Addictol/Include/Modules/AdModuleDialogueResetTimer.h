#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleDialogueResetTimer :
		public Module
	{
	public:
		ModuleDialogueResetTimer();
		virtual ~ModuleDialogueResetTimer() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

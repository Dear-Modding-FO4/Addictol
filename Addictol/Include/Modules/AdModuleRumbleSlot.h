#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleRumbleSlot :
		public Module
	{
	public:
		ModuleRumbleSlot();
		virtual ~ModuleRumbleSlot() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

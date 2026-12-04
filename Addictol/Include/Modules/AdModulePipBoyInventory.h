#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModulePipBoyInventory :
		public Module
	{
	public:
		ModulePipBoyInventory();
		virtual ~ModulePipBoyInventory() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

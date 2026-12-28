#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleMagicClockDrift :
		public Module
	{
	public:
		ModuleMagicClockDrift();
		virtual ~ModuleMagicClockDrift() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

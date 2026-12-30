#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleThunderUptime :
		public Module
	{
	public:
		ModuleThunderUptime();
		virtual ~ModuleThunderUptime() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

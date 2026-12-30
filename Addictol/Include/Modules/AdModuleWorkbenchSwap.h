#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleWorkbenchSwap :
		public Module
	{
	public:
		ModuleWorkbenchSwap();
		virtual ~ModuleWorkbenchSwap() = default;
		
		[[nodiscard]] virtual bool DoQuery() const noexcept;
		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}
#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleLoadQueueWait :
		public Module
	{
	public:
		ModuleLoadQueueWait();
		virtual ~ModuleLoadQueueWait() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModulePathFollowerLock :
		public Module
	{
	public:
		ModulePathFollowerLock();
		virtual ~ModulePathFollowerLock() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

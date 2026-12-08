#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleHBAOSkipSAO :
		public Module
	{
	public:
		ModuleHBAOSkipSAO();
		virtual ~ModuleHBAOSkipSAO() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

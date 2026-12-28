#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleStaleFireNode :
		public Module
	{
	public:
		ModuleStaleFireNode();
		virtual ~ModuleStaleFireNode() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleSlowTimeOverlap :
		public Module
	{
	public:
		ModuleSlowTimeOverlap();
		virtual ~ModuleSlowTimeOverlap() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleUnequipAllFreeze :
		public Module
	{
	public:
		ModuleUnequipAllFreeze();
		virtual ~ModuleUnequipAllFreeze() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

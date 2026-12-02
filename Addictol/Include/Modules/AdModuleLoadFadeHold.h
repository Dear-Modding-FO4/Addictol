#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleLoadFadeHold :
		public Module
	{
	public:
		ModuleLoadFadeHold();
		virtual ~ModuleLoadFadeHold() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

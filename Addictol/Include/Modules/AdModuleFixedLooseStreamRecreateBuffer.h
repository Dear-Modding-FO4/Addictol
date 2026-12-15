#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleFixedLooseStreamRecreateBuffer :
		public Module
	{
	public:
		ModuleFixedLooseStreamRecreateBuffer();
		virtual ~ModuleFixedLooseStreamRecreateBuffer() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}
#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModulePostLoadUpdate :
		public Module
	{
	public:
		ModulePostLoadUpdate();
		virtual ~ModulePostLoadUpdate() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

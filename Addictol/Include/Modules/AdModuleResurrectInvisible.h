#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleResurrectInvisible :
		public Module
	{
	public:
		ModuleResurrectInvisible();
		virtual ~ModuleResurrectInvisible() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModulePerkRegrant :
		public Module
	{
	public:
		ModulePerkRegrant();
		virtual ~ModulePerkRegrant() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

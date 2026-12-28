#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleLostMeleeClicks :
		public Module
	{
	public:
		ModuleLostMeleeClicks();
		virtual ~ModuleLostMeleeClicks() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

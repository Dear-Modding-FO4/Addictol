#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModulePrecipitationCrash :
		public Module
	{
	public:
		ModulePrecipitationCrash();
		virtual ~ModulePrecipitationCrash() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

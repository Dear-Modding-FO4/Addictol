#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleSunOcclusionFlush :
		public Module
	{
	public:
		ModuleSunOcclusionFlush();
		virtual ~ModuleSunOcclusionFlush() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

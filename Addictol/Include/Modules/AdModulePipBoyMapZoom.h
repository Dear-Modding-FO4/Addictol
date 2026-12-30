#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModulePipBoyMapZoom :
		public Module
	{
	public:
		ModulePipBoyMapZoom();
		virtual ~ModulePipBoyMapZoom() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

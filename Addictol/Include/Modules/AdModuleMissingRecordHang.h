#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleMissingRecordHang :
		public Module
	{
	public:
		ModuleMissingRecordHang();
		virtual ~ModuleMissingRecordHang() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

#pragma once

#include <Core/AdModule.h>

namespace Addictol
{
	class ModuleCombatMusicCutoff :
		public Module
	{
	public:
		ModuleCombatMusicCutoff();
		virtual ~ModuleCombatMusicCutoff() = default;

		[[nodiscard]] virtual bool DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg = nullptr) noexcept override;
	};
}

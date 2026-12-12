#include <Modules/AdModuleShieldSlot.h>
#include <Core/AdUtils.h>

#include <RE/B/BipedAnim.h>
#include <RE/P/PlayerCharacter.h>

namespace Addictol
{
	namespace shieldSlotDetail
	{
		struct GetShieldObject // BipedAnim::GetShieldObject
		{
			static RE::BIPOBJECT* thunk(RE::BipedAnim* a_this)
			{
				auto requester = a_this->GetRequester().get();
				if (requester && requester.get() == RE::PlayerCharacter::GetSingleton())
					return nullptr;
				else
					return func(a_this);
			}

			static inline REL::Relocation<decltype(thunk)> func;
		};
	}

	ModuleShieldSlot::ModuleShieldSlot() :
		Module("Shield Slot", &bFixesShieldSlot, { F4SE::MessagingInterface::kPostLoadGame })
	{}

	bool ModuleShieldSlot::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		return shieldSlotDetail::GetShieldObject::func = RELEX::DetourClassJump(RE::ID::BipedAnim::GetShieldObject.address(), &shieldSlotDetail::GetShieldObject::thunk);
	}

	bool ModuleShieldSlot::DoListener([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		if (!a_msg || a_msg->type != F4SE::MessagingInterface::kPostLoadGame)
			return true;

		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* playerState = player ? player->AsActorState() : nullptr;
		if (playerState)
			playerState->wantBlocking = false;

		return true;
	}
}

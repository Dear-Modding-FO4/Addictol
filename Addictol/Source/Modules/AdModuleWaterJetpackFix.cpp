#include <Modules/AdModuleWaterJetpackFix.h>
#include <Core/AdUtils.h>

#include <RE/B/bhkCharacterController.h>
#include <RE/B/bhkPhysicsSystem.h>
#include <RE/B/BSTEvent.h>
#include <RE/M/MiddleHighProcessData.h>
#include <RE/P/PlayerCharacter.h>

#include <atomic>

#define AD_NOMESSAGE_WATERJETPACK 1

namespace RE
{
	class bhkCharacterStateChangeEvent
	{
	public:
		hknpCharacterState::hknpCharacterStateType previousState;	// 00
		hknpCharacterState::hknpCharacterStateType currentState;	// 04
	};
	static_assert(sizeof(bhkCharacterStateChangeEvent) == 0x8);
}

namespace Addictol
{
	namespace waterJetpackFixDetail
	{
		static void ResetJumpState(RE::PlayerCharacter* a_player) noexcept
		{
			if (!a_player->currentProcess || !a_player->currentProcess->middleHigh)
				return;

			auto* controller = a_player->currentProcess->middleHigh->charController.get();
			if (!controller)
				return;

			controller->flags &= ~0x2000;
			controller->flags |= 0x400;
			controller->fallTime = 0.0f;
			controller->fallStartHeight = 0.0f;
			controller->inAirPreMove = false;
			controller->context.m_currentState = RE::hknpCharacterState::hknpCharacterStateType::kOnGround;
		}

		static std::atomic_bool g_inWater{ false };

		class CharacterStateChangeEventSink : public RE::BSTEventSink<RE::bhkCharacterStateChangeEvent>
		{
		public:
			static CharacterStateChangeEventSink* GetSingleton()
			{
				static CharacterStateChangeEventSink singleton;
				return &singleton;
			}

			RE::BSEventNotifyControl ProcessEvent(const RE::bhkCharacterStateChangeEvent&, RE::BSTEventSource<RE::bhkCharacterStateChangeEvent>*) override
			{
				auto* player = RE::PlayerCharacter::GetSingleton();
				if (!player)
					return RE::BSEventNotifyControl::kContinue;

				if (!player->IsSwimming())
				{
					g_inWater = false;
					return RE::BSEventNotifyControl::kContinue;
				}

				if (g_inWater.exchange(true))
					return RE::BSEventNotifyControl::kContinue;

				F4SE::GetTaskInterface()->AddTask([] {
					auto* player = RE::PlayerCharacter::GetSingleton();
					if (player && player->IsSwimming())
						ResetJumpState(player);
					else
						g_inWater = false;
				});

				return RE::BSEventNotifyControl::kContinue;
			}
		};
	}

	ModuleWaterJetpackFix::ModuleWaterJetpackFix() :
		Module("Water Jetpack Fix", &bFixesWaterJetpackFix, { F4SE::MessagingInterface::kPostLoadGame })
	{}

	bool ModuleWaterJetpackFix::DoQuery() const noexcept
	{
		if (IsModDLLPresent("WaterJetpackFix.dll"))
		{
			Skip("standalone 'WaterJetpackFix.dll' is installed"sv);
			return false;
		}

		return true;
	}

	bool ModuleWaterJetpackFix::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		return true;
	}

	bool ModuleWaterJetpackFix::DoListener([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		if (a_msg && a_msg->type == F4SE::MessagingInterface::kPostLoadGame)
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (player && player->currentProcess && player->currentProcess->middleHigh)
			{
				auto* controller = player->currentProcess->middleHigh->charController.get();
				if (controller)
				{
					static_cast<RE::BSTEventSource<RE::bhkCharacterStateChangeEvent>*>(controller)->RegisterSink
						(waterJetpackFixDetail::CharacterStateChangeEventSink::GetSingleton());
					if (player->IsSwimming())
						waterJetpackFixDetail::ResetJumpState(player);
#if !AD_NOMESSAGE_WATERJETPACK
					REX::INFO("WaterJetpackFix: RegisterSink succeeded");
#endif
				}
			}
		}

		return true;
	}
}

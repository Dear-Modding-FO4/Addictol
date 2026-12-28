// Thanks to uniwars for finding this bug in Skyrim: https://www.nexusmods.com/skyrimspecialedition/mods/205793
#include <Modules/AdModuleRumbleSlot.h>
#include <Core/AdUtils.h>

#include <RE/B/BSInputDeviceManager.h>
#include <REX/W32/XINPUT.h>

namespace Addictol
{
	namespace rumbleSlotDetail
	{
		using XInputSetState_t = uint32_t(uint32_t, REX::W32::XINPUT_VIBRATION*);

		inline constexpr uint32_t kMaxPads = 4;
		inline constexpr uint16_t kSetStateOrdinal = 3;

		static XInputSetState_t* s_xinputSetState = nullptr;

		// Every caller passes slot 0, but polling can settle on another slot.
		static uint32_t HKXInputSetState(uint32_t a_userIndex, REX::W32::XINPUT_VIBRATION* a_vibration) noexcept
		{
			const auto* const manager = RE::BSInputDeviceManager::GetSingleton();
			const auto* const gamepad = manager ? manager->GetGamepad() : nullptr;
			const auto slot = gamepad ? static_cast<uint32_t>(gamepad->deviceID) : a_userIndex;  // -1 while no pad answers
			return s_xinputSetState(slot < kMaxPads ? slot : a_userIndex, a_vibration);
		}
	}

	ModuleRumbleSlot::ModuleRumbleSlot() :
		Module("Rumble Slot", &bFixesRumbleSlot)
	{}

	bool ModuleRumbleSlot::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace rumbleSlotDetail;

		const auto setVibration = RE::ID::BSPCGamepadDevice::SetVibration.address();

		// The whole body up to the call, with xor ecx, ecx as the slot.
		if (!RELEX::Validate(setVibration,
			{ 0x48, 0x83, 0xEC, 0x28, 0xF3, 0x48, 0x0F, 0x2C, 0xC1, 0x48, 0x8D, 0x54, 0x24, 0x38, 0x33, 0xC9,
				0x66, 0x89, 0x44, 0x24, 0x38, 0xF3, 0x48, 0x0F, 0x2C, 0xC2, 0x66, 0x89, 0x44, 0x24, 0x3A, 0xE8 },
			{ 0x48, 0x83, 0xEC, 0x28, 0xF3, 0x0F, 0x2C, 0xC1, 0x48, 0x8D, 0x54, 0x24, 0x38, 0x33, 0xC9,
				0x66, 0x89, 0x44, 0x24, 0x38, 0xF3, 0x0F, 0x2C, 0xC2, 0x66, 0x89, 0x44, 0x24, 0x3A, 0xE8 }))
			return SkipMismatch("the gamepad vibration call"sv);

		s_xinputSetState = reinterpret_cast<XInputSetState_t*>(
			RELEX::DetourIAT("XINPUT1_3.dll", kSetStateOrdinal, reinterpret_cast<uintptr_t>(&HKXInputSetState)));
		return s_xinputSetState != nullptr;
	}
}

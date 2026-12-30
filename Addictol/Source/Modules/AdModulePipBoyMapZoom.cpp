// Thanks to uniwars for finding this bug in Skyrim: https://www.nexusmods.com/skyrimspecialedition/mods/205793
#include <Modules/AdModulePipBoyMapZoom.h>
#include <Core/AdClock.h>
#include <Core/AdUtils.h>

#include <RE/B/BSTimer.h>
#include <RE/P/PipboyMapMenu.h>

namespace Addictol
{
	namespace pipBoyMapZoomDetail
	{
		static void (*OnRightStickInput_orig)(RE::PipboyMapMenu*, float, float) = nullptr;

		// The movie adds a fixed step per call; 60 keeps the 60 fps speed.
		static void HKOnRightStickInput(RE::PipboyMapMenu* a_menu, float a_x, float a_y) noexcept
		{
			static uint64_t s_last = 0;
			const auto now = ReadQpc();
			const auto sinceLast = static_cast<float>(QpcToMilliseconds(now - s_last, GetQpcFrequency()) / 1000.0);
			s_last = now;

			// The game's delta never drops below 8 ms, too long above 125 fps.
			const auto delta = std::min(sinceLast, RE::BSTimer::QRealTimeDelta());
			OnRightStickInput_orig(a_menu, a_x, a_y * delta * 60.0f);
		}
	}

	ModulePipBoyMapZoom::ModulePipBoyMapZoom() :
		Module("Pip-Boy Map Zoom", &bFixesPipBoyMapZoom)
	{}

	bool ModulePipBoyMapZoom::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace pipBoyMapZoomDetail;

		// mov r11, rsp; push rbx, r14, r15; sub rsp, 80h
		*reinterpret_cast<uintptr_t*>(&OnRightStickInput_orig) = RELEX::TryDetourJump(
			RE::ID::PipboyMapMenu::OnRightStickInput.address(), reinterpret_cast<uintptr_t>(&HKOnRightStickInput),
			{ 0x4C, 0x8B, 0xDC, 0x53, 0x41, 0x56, 0x41, 0x57, 0x48, 0x81, 0xEC, 0x80, 0x00, 0x00, 0x00 });
		if (!OnRightStickInput_orig)
			return SkipMismatch("the Pip-Boy map zoom input"sv);

		return true;
	}
}

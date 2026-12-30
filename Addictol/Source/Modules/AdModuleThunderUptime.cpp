// Thanks to uniwars for finding this bug in Skyrim: https://www.nexusmods.com/skyrimspecialedition/mods/205793
#include <Modules/AdModuleThunderUptime.h>
#include <Core/AdUtils.h>

#include <RE/S/SkySound.h>

#include <Windows.h>

#include <array>
#include <bit>

namespace Addictol
{
	namespace thunderUptimeDetail
	{
		// The stamp has 31 bits, so ticks are compared modulo 2^31.
		static bool HKHandleCheckTime(RE::SkySound* a_sound, uint32_t a_delay) noexcept
		{
			constexpr uint32_t mask = 0x7FFFFFFF;
			const auto now = static_cast<uint32_t>(GetTickCount64()) & mask;
			if (((a_sound->nextCheckTime - now) & mask) <= a_delay)
				return false;

			a_sound->nextCheckTime = (now + a_delay) & mask;
			return true;
		}
	}

	ModuleThunderUptime::ModuleThunderUptime() :
		Module("Thunder Uptime", &bFixesThunderUptime)
	{}

	bool ModuleThunderUptime::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace thunderUptimeDetail;

		const auto check = RE::ID::SkySound::HandleCheckTime.address();
		// Sky::UpdateSound inlines the same check with a 30 ms delay.
		const auto site = REL::Relocation<uintptr_t>{ RE::ID::Sky::UpdateSound, REL::Offset{ 0x3C1, 0x321 } }.address();
		const auto call = site + 0x8;
		const auto test = site + 0xD;
		const auto stamp = site + 0x17;
		const auto store = site + (RELEX::IsRuntimeOG() ? 0x1D : 0x1F);

		if (!RELEX::ValidateAll({
				// mov [rsp+8], rbx; push rdi; sub rsp, 20h; mov edi, edx; mov rbx, rcx; call [GetTickCount64]
				{ check, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xFA, 0x48, 0x8B, 0xD9, 0xFF, 0x15 } },
				{ site, { 0xFF, 0x15 } },  // call [GetTickCount64]
				// mov edx, [rbx+1Ch]; mov ecx, edx; btr ecx, 1Fh; cmp eax, ecx; jbe
				{ site + 0x6, { 0x8B, 0x53, 0x1C, 0x8B, 0xCA, 0x0F, 0xBA, 0xF1, 0x1F, 0x3B, 0xC1, 0x0F, 0x86 } },
				{ stamp, { 0x83, 0xC0, 0x1E } },  // add eax, 30
				// xor eax, edx; btr eax, 1Fh; xor eax, edx; mov [rbx+1Ch], eax; call
				{ store, { 0x33, 0xC2, 0x0F, 0xBA, 0xF0, 0x1F, 0x33, 0xC2, 0x89, 0x43, 0x1C, 0xE8 } }
			}) ||
			!RELEX::Validate(stamp + 0x3, { 0x83, 0xC9, 0xFF }, { 0xB9, 0xFF, 0xFF, 0xFF, 0xFF }))  // ecx = -1
			return SkipMismatch("the thunder timer"sv);

		if (!RELEX::DetourJump(check, reinterpret_cast<uintptr_t>(&HKHandleCheckTime)))
			return false;

		const auto rel = std::bit_cast<std::array<uint8_t, 4>>(static_cast<int32_t>(check - test));
		RELEX::WriteSafe(site, { 0x48, 0x8B, 0xCB, 0xBA, 0x1E, 0x00, 0x00, 0x00 });  // mov rcx, rbx; mov edx, 30
		RELEX::WriteSafe(call, { 0xE8, rel[0], rel[1], rel[2], rel[3] });
		RELEX::WriteSafe(test, { 0x84, 0xC0, 0x66, 0x90, 0x0F, 0x84 });  // test al, al; nop; jz (same target)
		RELEX::WriteSafeNop(stamp, 0x3);
		RELEX::WriteSafeNop(store, 0xB);

		return true;
	}
}

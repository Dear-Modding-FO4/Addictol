// Thanks to uniwars for finding this bug in Skyrim: https://www.nexusmods.com/skyrimspecialedition/mods/204915
#include <Modules/AdModulePrecipitationCrash.h>
#include <Core/AdUtils.h>

#include <RE/S/Sky.h>

namespace Addictol
{
	namespace precipitationCrashDetail
	{
		using RenderOcclusionMap_t = void();

		static RenderOcclusionMap_t* s_renderOcclusionMap = nullptr;

		// With bPrecipitation=0 there is no rain, which is the map's only reader.
		static void HKRenderOcclusionMap() noexcept
		{
			if (RE::Sky::GetSingleton()->precip)
				s_renderOcclusionMap();
		}
	}

	ModulePrecipitationCrash::ModulePrecipitationCrash() :
		Module("Precipitation Crash", &bFixesPrecipitationCrash)
	{}

	bool ModulePrecipitationCrash::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace precipitationCrashDetail;

		const auto target = RE::ID::Precipitation::RenderOcclusionMap.address();
		if (!RELEX::Validate(target, { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x30 }) ||            // push rbx; sub rsp, 30h
			!RELEX::IsCallTo(target + 0x06, RE::ID::Sky::Singleton.address()) ||
			!RELEX::Validate(target + 0x12, { 0x48, 0x8B, 0x98, 0xA0, 0x00, 0x00, 0x00 }))  // mov rbx, [rax+0A0h]
			return SkipMismatch("the precipitation occlusion pass"sv);

		// The SetRainLevel console command reaches this read of the same pointer.
		const auto rainFlag = REL::Relocation<uintptr_t>{ RE::ID::Main::DrawWorld_PreRender, REL::Offset{ 0x586, 0x572 } }.address();
		if (!RELEX::Validate(rainFlag, {
				0x48, 0x8B, 0x88, 0xA0, 0x00, 0x00, 0x00,        // mov rcx, [rax+0A0h]
				0x48, 0x83, 0xB9, 0x80, 0x00, 0x00, 0x00, 0x00,  // cmp qword ptr [rcx+80h], 0
				0x75, 0x0A,                                      // jne +1Bh
				0x48, 0x83, 0xB9, 0x88, 0x00, 0x00, 0x00, 0x00,  // cmp qword ptr [rcx+88h], 0
				0x74, 0x04,                                      // je +1Fh
				0xB1, 0x01, 0xEB, 0x02,                          // mov cl, 1; jmp +21h
				0x33, 0xC9 }))                                   // xor ecx, ecx
			return SkipMismatch("the rain query flag"sv);

		s_renderOcclusionMap = reinterpret_cast<RenderOcclusionMap_t*>(RELEX::DetourJump(target, reinterpret_cast<uintptr_t>(&HKRenderOcclusionMap)));
		if (!s_renderOcclusionMap)
			return false;

		RELEX::WriteSafe(rainFlag, {
			0x48, 0x8B, 0x88, 0xA0, 0x00, 0x00, 0x00,  // mov rcx, [rax+0A0h]
			0xE3, 0x16,                                // jrcxz +1Fh
			0x48, 0x8B, 0x81, 0x80, 0x00, 0x00, 0x00,  // mov rax, [rcx+80h]
			0x48, 0x0B, 0x81, 0x88, 0x00, 0x00, 0x00,  // or rax, [rcx+88h]
			0x74, 0x06,                                // je +1Fh
			0x66, 0x90 });                             // nop
		return true;
	}
}

// Thanks to Zzyxzz: https://www.nexusmods.com/skyrimspecialedition/mods/194231
#include <Modules/AdModuleSunOcclusionFlush.h>
#include <Core/AdUtils.h>

namespace Addictol
{
	ModuleSunOcclusionFlush::ModuleSunOcclusionFlush() :
		Module("Sun Occlusion Flush", &bFixesSunOcclusionFlush)
	{}

	bool ModuleSunOcclusionFlush::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		// NG/AE inline the poll into ResetSunOcclusion.
		const auto target = REL::Relocation<uintptr_t>{
			RELEX::IsRuntimeOG() ? RE::ID::BSShaderAccumulator::EvaluateSunOcclusionResults : RE::ID::BSShaderAccumulator::ResetSunOcclusion,
			REL::Offset{ 0x34, 0x79 } }.address();
		const auto call = target + (RELEX::IsRuntimeOG() ? 0x6 : 0xD);

		// mov r9b, 1 (flush); OG: xor r8d, r8d; call, NG/AE: lea rcx, [rip+x]
		if (!RELEX::Validate(target,
			{ 0x41, 0xB1, 0x01, 0x45, 0x33, 0xC0, 0xE8 },
			{ 0x41, 0xB1, 0x01, 0x48, 0x8D, 0x0D }) ||
			!RELEX::IsCallTo(call, REL::Relocation<uintptr_t>{ RE::ID::BSGraphics::Renderer::GetOcclusionQueryResults }.address()))
			return SkipMismatch("the sun occlusion poll"sv);

		// A pending query keeps its last result and is polled again next frame.
		RELEX::WriteSafe(target, { 0x41, 0xB1, 0x00 });  // mov r9b, 0
		return true;
	}
}

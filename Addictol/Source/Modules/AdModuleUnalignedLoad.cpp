#include <Modules/AdModuleUnalignedLoad.h>
#include <Core/AdUtils.h>

namespace Addictol
{
	ModuleUnalignedLoad::ModuleUnalignedLoad() :
		Module("Unaligned Load", &bFixesUnalignedLoad)
	{}

	bool ModuleUnalignedLoad::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		const auto target = REL::Relocation{ RE::ID::BSGraphics::Utility::ApplySkinningToGeometry, REL::Offset{ 0x174, 0x192 } }.address();

		const auto commandBuffer = RE::ID::BSUtilityShader::CreateCommandBuffer.address();
		const bool matches = RELEX::Validate(target - 2, { 0x41, 0xB8, 0x08, 0x00, 0x00, 0x00 }) &&  // mov r8d, 8
			(!RELEX::IsRuntimeOG() || RELEX::ValidateAll({
				{ commandBuffer + 0x320, { 0x0F, 0x29, 0x94, 0xBD } },
				{ commandBuffer + 0x339, { 0x0F, 0x29, 0x8C, 0xBD } },
				{ commandBuffer + 0x341, { 0x44, 0x0F, 0x29, 0x8C, 0xBD } },
				{ commandBuffer + 0x353, { 0x0F, 0x29, 0x84, 0xBD } } }));
		if (!matches)
			return SkipMismatch("the vertex buffer writes"sv);

		if (RELEX::IsRuntimeOG())
		{
			// CreateCommandBuffer (not needed in NG/AE)
			constexpr std::array offsets
			{
				0x320,
				0x339,
				0x341 + 0x1,  // rex prefix
				0x353,
			};

			const auto base = REL::Relocation{ RE::ID::BSUtilityShader::CreateCommandBuffer }.address();
			for (const auto offset : offsets)
			{
				const uint8_t value = 0x11;
				REL::WriteSafe(base + offset + 0x1, &value, sizeof(value));  // movaps -> movups
			}
		}

		// ApplySkinningToGeometry
		const uint8_t value = 0x10;
		REL::WriteSafe(target, &value, sizeof(value));

		return true;
	}
}
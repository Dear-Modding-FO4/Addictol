#include <Modules/AdModuleRadioSilence.h>
#include <Core/AdUtils.h>

namespace Addictol
{
	ModuleRadioSilence::ModuleRadioSilence() :
		Module("Experimental Radio Silence", &bFixesRadioSilence)
	{}

	bool ModuleRadioSilence::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		// movss xmm0, [frame time]; addss xmm0, [rdi+60h]; movss [rdi+60h], xmm0
		const auto target = REL::Relocation<uintptr_t>{ REL::ID{ 67337, 2196837 }, REL::Offset{ 0x233, 0x2CF } }.address();
		if (!RELEX::ValidateAll({
			{ target, { 0xF3, 0x0F, 0x10, 0x05 } },
			{ target + 8, { 0xF3, 0x0F, 0x58, 0x47, 0x60, 0xF3, 0x0F, 0x11, 0x47, 0x60 } } }))
			return SkipMismatch("the radio update"sv);

		RELEX::WriteSafeNop(target, 0x12);
		return true;
	}
}
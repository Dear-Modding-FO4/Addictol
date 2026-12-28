#include <Modules/AdModuleBGSAIWorldLocationRefRadius.h>
#include <Core/AdUtils.h>

#include <Core/AdXbyak.h>

namespace Addictol
{
	namespace bgsAIWorldLocationRefRadiusDetail
	{
		struct Patch : RELEX::Stub
		{
			explicit Patch(std::uintptr_t a_dest, std::uintptr_t a_rtn)
			{
				// code clobbered at target is placed here
				movss(qword[rbx + 0x10], RELEX::IsRuntimeOG() ? xmm7 : xmm0);
				// end clobbered code
				cmp(qword[rsi], 0);  // nullptr check on rsi
				jz("returnFunc");  // jump to returnFunc if rsi is null
				JumpTo(a_dest);

				L("returnFunc");
				JumpTo(a_rtn);
			}
		};
	}

	ModuleBGSAIWorldLocationRefRadius::ModuleBGSAIWorldLocationRefRadius() :
		Module("BGSAIWorldLocationRefRadius", &bFixesBGSAIWorldLocationRefRadius)
	{}

	bool ModuleBGSAIWorldLocationRefRadius::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		const auto base = REL::Relocation{ RE::ID::BGSAIWorldLocationRefRadius::Ctor }.address();
		const auto target = base + REL::Offset{ 0x52, 0x4E }.offset();
		const auto returnAddr = base + REL::Offset{ 0x104, 0xF8 }.offset();
		const std::size_t size = 0x5;

		// movss [rbx+10h], xmm7/xmm0; mov rax, [rsi]
		const bool matches = RELEX::Validate(target,
			{ 0xF3, 0x0F, 0x11, 0x7B, 0x10, 0x48, 0x8B, 0x06 },
			{ 0xF3, 0x0F, 0x11, 0x43, 0x10, 0x48, 0x8B, 0x06 });
		if (!matches)
			return SkipMismatch("the location radius constructor"sv);

		REL::WriteSafeFill(target, REL::NOP, size);
		RELEX::XbyakJump<bgsAIWorldLocationRefRadiusDetail::Patch>(target, target + size, returnAddr);

		return true;
	}
}
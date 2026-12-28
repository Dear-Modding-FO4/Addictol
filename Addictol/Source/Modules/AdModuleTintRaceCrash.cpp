#include <Modules/AdModuleTintRaceCrash.h>
#include <Core/AdUtils.h>

#include <Core/AdXbyak.h>

namespace Addictol
{
	namespace tintRaceCrashDetail
	{
		struct LoadGamePatch : RELEX::Stub // TESNPC::LoadGame
		{
			LoadGamePatch(std::uintptr_t target)
			{
				mov(rbx, ptr[rsi + 0x1B8]);

				test(rbx, rbx);
				jz("nullptr");
				JumpTo(target + 0x7);
				
				L("nullptr");
				JumpTo(target + 0x24);
			}
		};
	}

	ModuleTintRaceCrash::ModuleTintRaceCrash() :
		Module("Tint Race Crash", &bFixesTintRaceCrash)
	{}

	bool ModuleTintRaceCrash::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		auto target = REL::Relocation{ RE::ID::TESNPC::LoadGame, REL::Offset{ 0xB50, 0xA37 } }.address();
		if (!RELEX::Validate(target, { 0x48, 0x8B, 0x9E, 0xB8, 0x01, 0x00, 0x00, 0x48, 0x8B, 0xCE, 0xE8 }))  // mov rbx, [rsi+1B8h]; mov rcx, rsi; call
			return SkipMismatch("the NPC save loading"sv);

		RELEX::XbyakJump<tintRaceCrashDetail::LoadGamePatch>(target, target);

		return true;
	}
}

#include <Modules/AdModuleGreyMovie.h>
#include <Core/AdUtils.h>
#include <Scaleform\G\GFx_ASMovieRootBase.h>
#include <Scaleform\G\GFx_Value.h>
#include <Scaleform\G\GFx_Movie.h>

namespace Addictol
{
	static void HKGfxSetBGAlpha(Scaleform::GFx::Movie* self, float) noexcept
	{
		Scaleform::GFx::Value alpha;

		if (!self->asMovieRoot->GetVariable(std::addressof(alpha), "BackgroundAlpha"))
			alpha = 0.0f;

		// Set alpha
		self->SetBackgroundAlpha((float)alpha.GetNumber());
	}

	ModuleGreyMovie::ModuleGreyMovie() :
		Module("Grey Movie", &bFixesGreyMovie)
	{}

	bool ModuleGreyMovie::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		if (!RELEX::IsRuntimeOG())
		{
			// The hook ignores the vanilla alpha, so its setup code goes too.
			const auto target = RE::ID::BSScaleformManager::LoadMovie.address() + 0x279;
			if (!RELEX::ValidateAll({
				{ target, { 0x48, 0x8B, 0x91, 0x08, 0x01, 0x00, 0x00, 0x48, 0x8B, 0xCB, 0x84, 0xC0, 0x74, 0x18 } },  // mov rdx, [rcx+108h]; mov rcx, rbx; test al, al
				{ target + 0x2E, { 0xFF, 0xD2 } } }))  // call rdx
				return SkipMismatch("the movie loader"sv);

			RELEX::WriteSafeNop(target + 0xA, 0x26);
			RELEX::DetourCall(target + 0xA, (uintptr_t)&HKGfxSetBGAlpha);
		}
		else
		{
			// OG
			const REL::Relocation target{ RE::ID::BSScaleformManager::LoadMovie, REL::Offset(0x216) };
			if (!RELEX::Validate(target.address(), { 0xFF, 0x90, 0x08, 0x01, 0x00, 0x00 }))
				return SkipMismatch("the movie loader"sv);

			auto& trampoline = REL::GetTrampoline();
			trampoline.write_call<6>(target.address(), HKGfxSetBGAlpha);
		}

		return true;
	}
}
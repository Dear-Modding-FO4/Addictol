#include <Modules/AdModuleHBAOSkipSAO.h>
#include <Core/AdGameUtils.h>
#include <Core/AdUtils.h>

#include <RE/I/ImageSpaceEffectScalableAmbientObscuranceCS.h>
#include <RE/I/ImageSpaceManager.h>
#include <RE/S/Setting.h>

namespace Addictol
{
	namespace hbaoSkipSAODetail
	{
		using ImagespaceSAO_t = void (*)();

		static ImagespaceSAO_t s_imagespaceSAO{};
		static RE::Setting*    s_hbao{};

		// HBAO+ overwrites the AO target, so only the depth chain SSLR reads is kept.
		static void HKImagespaceSAO() noexcept
		{
			auto* manager = RE::ImageSpaceManager::GetSingleton();
			auto* sao = manager ? static_cast<RE::ImageSpaceEffectScalableAmbientObscuranceCS*>(
				manager->GetEffect(RE::ImageSpaceManager::ImageSpaceEffectEnum::EFFECT_SAO_CS)) : nullptr;
			if (!sao || !s_hbao->GetBinary())
				return s_imagespaceSAO();

			// The composite reads the toggle to apply AO, so it is restored before it.
			const RELEX::ScopeValue toggle{ sao->saoToggleState, false };
			s_imagespaceSAO();
		}
	}

	ModuleHBAOSkipSAO::ModuleHBAOSkipSAO() :
		Module("HBAO Skip SAO", &bPatchesHBAOSkipSAO)
	{}

	bool ModuleHBAOSkipSAO::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace hbaoSkipSAODetail;

		REL::Relocation imagespaceSAO{ RE::ID::DrawWorld::ImagespaceSAO };
		REL::Relocation callSite{ RE::ID::DrawWorld::Render_PreUI, REL::Offset{ 0x18E, 0x36B } };

		if (!RELEX::IsCallTo(callSite.address(), imagespaceSAO.address()))
		{
			Skip("Render_PreUI's SAO call is not the vanilla function"sv);
			return false;
		}

		s_hbao = FindINISetting(*this, "bEnable:NVHBAO"sv, RE::Setting::SETTING_TYPE::kBinary);
		if (!s_hbao)
			return false;

		s_imagespaceSAO = reinterpret_cast<ImagespaceSAO_t>(RELEX::DetourCall(callSite.address(), reinterpret_cast<uintptr_t>(&HKImagespaceSAO)));
		return s_imagespaceSAO != nullptr;
	}
}

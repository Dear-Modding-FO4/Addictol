#include <Modules/AdModuleLoadFadeHold.h>
#include <Core/AdGameUtils.h>

#include <RE/S/Setting.h>

#include <algorithm>
#include <format>

namespace Addictol
{
	namespace loadFadeHoldDetail
	{
		constexpr auto kSetting{ "fMinSecondsForLoadFadeIn:Interface"sv };
		constexpr float kMinSeconds{ 0.0f };
		constexpr float kMaxSeconds{ 1.5f };
	}

	ModuleLoadFadeHold::ModuleLoadFadeHold() :
		Module("Load Fade Hold", &bPatchesLoadFadeHold)
	{}

	bool ModuleLoadFadeHold::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace loadFadeHoldDetail;

		const auto setting = FindINISetting(*this, kSetting, RE::Setting::SETTING_TYPE::kFloat);
		if (!setting)
			return false;

		const auto target = std::clamp(fAdditionalLoadFadeHoldSeconds.GetValue(), kMinSeconds, kMaxSeconds);
		const auto current = setting->GetFloat();
		// An INI or another mod may already hold it shorter; never lengthen it.
		if (current <= target)
		{
			Skip(std::format("{} is already {} s, not above the {} s target", kSetting, current, target));
			return false;
		}

		// HideLoadingMenu reads it each time, so this covers all later loads.
		setting->SetFloat(target);
		REX::INFO("Load Fade Hold: set {} from {} to {}"sv, kSetting, current, target);
		return true;
	}
}

// Thanks to uniwars for finding this bug in Skyrim: https://www.nexusmods.com/skyrimspecialedition/mods/205792
#include <Modules/AdModuleDialogueResetTimer.h>
#include <Core/AdUtils.h>

#include <RE/B/BSSpinLock.h>
#include <RE/P/PlayerCharacter.h>
#include <RE/T/TESFormUtil.h>
#include <RE/T/TESGlobal.h>
#include <RE/T/TESTopicInfo.h>

namespace Addictol
{
	namespace dialogueResetTimerDetail
	{
		using GetPackedDate_t = uint32_t();
		using SetSuccessLevel_t = void(RE::TESTopicInfo*, RE::TESTopicInfo::CHARISMA_CHALLENGE_SUCCESS);
		using SetHasPlayerHeardAlready_t = void(RE::TESTopicInfo*, bool);
		using TimeStampMap = RE::BSTHashMap<uint32_t, RE::SayOnceTimeStampStruct>;

		static GetPackedDate_t* s_getPackedDate = nullptr;
		static SetSuccessLevel_t* s_setSuccessLevel = nullptr;
		static SetHasPlayerHeardAlready_t* s_setHasPlayerHeardAlready = nullptr;
		static const float* s_gameHour = nullptr;
		static RE::BSSpinLock* s_sayOnceLock = nullptr;

		// Year from bit 13, month (1 to 12) from bit 9, day below; no leap years.
		[[nodiscard]] static int32_t GetDayNumber(uint32_t a_date) noexcept
		{
			static constexpr int32_t kDaysBeforeMonth[16]{ 0, 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365, 365, 365 };
			return static_cast<int32_t>((a_date >> 13) & 0x3FFF) * 365 + kDaysBeforeMonth[(a_date >> 9) & 0xF] + static_cast<int32_t>(a_date & 0x1FF);
		}

		[[nodiscard]] static float GetHoursSince(const RE::SayOnceTimeStampStruct& a_stamp) noexcept
		{
			// Date first: the engine updates the hour before the date.
			const auto today = GetDayNumber(s_getPackedDate());
			return static_cast<float>(today - GetDayNumber(a_stamp.date)) * 24.0f + (*s_gameHour - a_stamp.hour);
		}

		template <class Expired>
		static void EraseExpired(TimeStampMap& a_map, Expired a_expired) noexcept
		{
			for (auto it = a_map.begin(); it != a_map.end();)
			{
				if (a_expired(RE::TESForm::GetFormByID<RE::TESTopicInfo>(it->first), it->second))
					it = a_map.erase(it);
				else
					++it;
			}
		}

		static void HKUpdateTopicInfoSayOnce(RE::PlayerCharacter* a_player) noexcept
		{
			const RE::BSAutoLock lock{ *s_sayOnceLock };

			EraseExpired(a_player->currentSayOnceInfosMap, [](const RE::TESTopicInfo* a_info, const RE::SayOnceTimeStampStruct& a_stamp) noexcept
			{
				if (!a_info)
					return true;

				const auto resetDays = a_info->resetGlobal ? a_info->resetGlobal->GetValue() : a_info->data.timeUntilReset / 65535.0f;
				return GetHoursSince(a_stamp) >= resetDays * 24.0f;
			});
		}

		static void HKUpdateRepeatableSpeechChallengeTopicInfo(RE::PlayerCharacter* a_player) noexcept
		{
			using Success = RE::TESTopicInfo::CHARISMA_CHALLENGE_SUCCESS;

			EraseExpired(a_player->currentSpeechRepeatMap, [](RE::TESTopicInfo* a_info, const RE::SayOnceTimeStampStruct& a_stamp) noexcept
			{
				if (!a_info)
					return true;

				if (a_info->GetSuccessLevel() != Success::kNone && GetHoursSince(a_stamp) < 24.0f)
					return false;

				s_setSuccessLevel(a_info, Success::kNone);
				s_setHasPlayerHeardAlready(a_info, false);
				return true;
			});
		}
	}

	ModuleDialogueResetTimer::ModuleDialogueResetTimer() :
		Module("Dialogue Reset Timer", &bFixesDialogueResetTimer)
	{}

	bool ModuleDialogueResetTimer::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace dialogueResetTimerDetail;

		const auto isOG = RELEX::IsRuntimeOG();
		const auto sayOnce = RE::ID::PlayerCharacter::UpdateTopicInfoSayOnce.address();
		const auto challenge = RE::ID::PlayerCharacter::UpdateRepeatableSpeechChallengeTopicInfo.address();
		const auto getPackedDate = RE::ID::AIProcess::GetPackedDate.address();
		const auto setSuccessLevel = RE::ID::TESTopicInfo::SetSuccessLevel.address();
		const auto setHasPlayerHeardAlready = RE::ID::TESTopicInfo::SetHasPlayerHeardAlready.address();
		const auto gameHour = RE::ID::AIProcess::GameHour.address();
		const auto sayOnceLock = RE::ID::PlayerCharacter::SayOnceTopicInfoLock.address();

		const auto lockLoad = sayOnce + (isOG ? 0x35 : 0x1B);
		const auto hourLoad = sayOnce + (isOG ? 0x97 : 0xA8);

		if (!RELEX::Validate(sayOnce, { 0x48, 0x8B, 0xC4, 0x41, 0x55, 0x48, 0x81, 0xEC, 0xB0, 0x00, 0x00, 0x00 },
				{ 0x48, 0x8B, 0xC4, 0x41, 0x55, 0x48, 0x81, 0xEC, 0xA0, 0x00, 0x00, 0x00 }) ||
			!RELEX::Validate(sayOnce + (isOG ? 0x49 : 0x47), { 0x48, 0x8B, 0x95, 0x48, 0x08, 0x00, 0x00 },  // mov rdx, [rbp+848h]
				{ 0x4C, 0x8B, 0x85, 0x48, 0x08, 0x00, 0x00 }) ||  // mov r8, [rbp+848h]
			!RELEX::Validate(lockLoad, { 0x48, 0x8D, 0x0D }) || RELEX::ResolveRip(lockLoad + 3) != sayOnceLock ||  // lea rcx, [lock]
			!RELEX::Validate(hourLoad, { 0xF3, 0x0F, 0x10, 0x3D }) || RELEX::ResolveRip(hourLoad + 4) != gameHour)  // movss xmm7, [hour]
			return SkipMismatch("the say-once timer update"sv);

		if (!RELEX::Validate(challenge, { 0x40, 0x53, 0x56, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x68 },
				{ 0x40, 0x53, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x81, 0xEC, 0x80, 0x00, 0x00, 0x00 }) ||
			!RELEX::Validate(challenge + (isOG ? 0x0F : 0x11), { 0x4C, 0x8B, 0x81, 0x78, 0x08, 0x00, 0x00 }) ||  // mov r8, [rcx+878h]
			!RELEX::IsCallTo(challenge + (isOG ? 0x15F : 0x188), setSuccessLevel) ||
			!RELEX::IsCallTo(challenge + (isOG ? 0x169 : 0x192), setHasPlayerHeardAlready))
			return SkipMismatch("the speech challenge timer update"sv);

		if (!RELEX::Validate(getPackedDate + 0x0D, { 0xC1, 0xE0, 0x04 }) ||  // shl eax, 4
			!RELEX::Validate(getPackedDate + 0x16, { 0xC1, 0xE0, 0x09, 0x0B, 0xC1, 0xC3 }))  // shl eax, 9; or eax, ecx; ret
			return SkipMismatch("the packed date"sv);

		s_getPackedDate = reinterpret_cast<GetPackedDate_t*>(getPackedDate);
		s_setSuccessLevel = reinterpret_cast<SetSuccessLevel_t*>(setSuccessLevel);
		s_setHasPlayerHeardAlready = reinterpret_cast<SetHasPlayerHeardAlready_t*>(setHasPlayerHeardAlready);
		s_gameHour = reinterpret_cast<const float*>(gameHour);
		s_sayOnceLock = reinterpret_cast<RE::BSSpinLock*>(sayOnceLock);

		return RELEX::DetourJump(sayOnce, reinterpret_cast<uintptr_t>(&HKUpdateTopicInfoSayOnce)) &&
			RELEX::DetourJump(challenge, reinterpret_cast<uintptr_t>(&HKUpdateRepeatableSpeechChallengeTopicInfo));
	}
}

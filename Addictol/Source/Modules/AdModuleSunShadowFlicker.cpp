#include <Modules/AdModuleSunShadowFlicker.h>
#include <Core/AdUtils.h>

// Before xbyak, whose <windows.h> defines near and far as macros.
#include <RE/B/BSShaderManager.h>
#include <RE/B/BSShadowDirectionalLight.h>
#include <RE/N/NiLight.h>
#include <RE/S/ShadowSceneNode.h>

#include <Core/AdXbyak.h>

namespace Addictol
{
	namespace sunShadowFlickerDetail
	{
		using RE::BSShadowDirectionalLight;
		using UpdateCameras_t = bool(BSShadowDirectionalLight*, RE::NiCamera*);

		// Same stride as ShadowMapData, so the engine's cascade offset indexes both.
		struct alignas(16) GridAnchor
		{
			RE::NiPoint3 position;
			std::byte pad0C[sizeof(BSShadowDirectionalLight::ShadowMapData) - sizeof(RE::NiPoint3)];
		};
		static_assert(sizeof(GridAnchor) == sizeof(BSShadowDirectionalLight::ShadowMapData));

		inline constexpr float kLightCameraDistance = 15000.0f;
		inline constexpr float kMaxAnchorDistance = 1024.0f;

		static UpdateCameras_t* s_updateCameras = nullptr;
		static GridAnchor s_anchors[std::extent_v<decltype(BSShadowDirectionalLight::fitBounds)>]{};

		// Interface scenes own directional shadow lights too.
		static bool IsWorldSun(const BSShadowDirectionalLight* a_light) noexcept
		{
			constexpr auto kWorld = std::to_underlying(RE::BSShaderManager::eSceneGraphEnum::kWorld);
			const auto* const scene = RE::BSShaderManager::State::GetSingleton()->GetShadowSceneNode(kWorld);
			return scene && scene->directionalShadowLight == a_light;
		}

		// Marks the sun's direction as accepted, skipping the hold and turn.
		static void FollowSun(BSShadowDirectionalLight& a_light) noexcept
		{
			const auto& forward = a_light.light->world.rotate[0];
			RE::NiPoint3 direction{ forward.x, forward.y, forward.z };
			direction.Unitize();

			a_light.acceptedDirection = direction;
			a_light.priorDirection = direction;
			a_light.interpolationProgress = 1.0f;
		}

		// A snapped camera is a grid point, so anchoring there keeps the grid.
		static void MoveAnchors(const BSShadowDirectionalLight& a_light) noexcept
		{
			// The direction in use is only stored once a turn has finished.
			if (a_light.acceptedDirection != a_light.priorDirection)
				return;

			const auto count = std::min<size_t>(a_light.shadowMapCount, std::size(s_anchors));
			for (size_t index = 0; index < count; ++index)
			{
				const auto* const camera = a_light.shadowMapData[index].camera;
				if (!camera)
					continue;

				auto& anchor = s_anchors[index].position;
				const auto position = camera->local.translate + a_light.acceptedDirection * kLightCameraDistance;
				if (position.GetSquaredDistance(anchor) > kMaxAnchorDistance * kMaxAnchorDistance)
					anchor = position;
			}
		}

		static bool HKUpdateCameras(BSShadowDirectionalLight* a_light, RE::NiCamera* a_camera) noexcept
		{
			if (!IsWorldSun(a_light))
				return s_updateCameras(a_light, a_camera);

			if (bAdditionalContinuousSunShadows.GetValue())
				FollowSun(*a_light);

			const auto result = s_updateCameras(a_light, a_camera);
			MoveAnchors(*a_light);
			return result;
		}

		// rax is dead at all four sites.
		struct ToAnchorPatch : RELEX::Stub
		{
			explicit ToAnchorPatch(uintptr_t a_resume)
			{
				mov(rax, reinterpret_cast<uintptr_t>(s_anchors));
				if (RELEX::IsRuntimeOG())
				{
					movaps(xmm1, ptr[rbp + 0x200]);
					subps(xmm1, ptr[rax + rdi]);
				}
				else
				{
					movaps(xmm2, ptr[rbp + 0x10]);
					subps(xmm2, ptr[rax + rsi]);
					shufps(xmm4, xmm0, 0x88);
				}
				JumpTo(a_resume);
			}
		};

		struct FromAnchorPatch : RELEX::Stub
		{
			explicit FromAnchorPatch(uintptr_t a_resume)
			{
				mov(rax, reinterpret_cast<uintptr_t>(s_anchors));
				if (RELEX::IsRuntimeOG())
				{
					addps(xmm2, xmm1);
					addps(xmm2, ptr[rax + rdi]);
					movss(ptr[rsi + 0x60], xmm2);
				}
				else
				{
					addps(xmm2, ptr[rax + rsi]);
					movaps(ptr[rbp + 0x40], xmm2);
					movaps(xmm1, xmm2);
				}
				JumpTo(a_resume);
			}
		};
	}

	ModuleSunShadowFlicker::ModuleSunShadowFlicker() :
		Module("Sun Shadow Flicker", &bFixesSunShadowFlicker)
	{}

	bool ModuleSunShadowFlicker::DoQuery() const noexcept
	{
		if (IsModDLLPresent("SunShadowSyncFix.dll"))
		{
			Skip("standalone 'SunShadowSyncFix.dll' is installed"sv);
			return false;
		}

		return true;
	}

	bool ModuleSunShadowFlicker::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		using namespace sunShadowFlickerDetail;

		const auto update = RE::ID::BSShadowDirectionalLight::UpdateCamerasI.address();
		const bool og = RELEX::IsRuntimeOG();

		// Load of the unsnapped light camera position, and store of the snapped one.
		const auto load = update + (og ? 0x1902 : 0x1830);
		const auto store = update + (og ? 0x1B5B : 0x1A41);
		const auto loadEnd = load + (og ? 7 : 8);
		const auto storeEnd = store + (og ? 8 : 7);

		const bool valid = og ?
			RELEX::ValidateAll({
				{ update, { 0x4C, 0x8B, 0xDC, 0x49, 0x89, 0x53, 0x10, 0x55, 0x41, 0x57 } },
				{ load, { 0x0F, 0x28, 0x8D, 0x00, 0x02, 0x00, 0x00,          // movaps xmm1, [rbp+200h]
					0x0F, 0x28, 0x85, 0xE0, 0x00, 0x00, 0x00,                // movaps xmm0, [rbp+0E0h]
					0x0F, 0x28, 0x6D, 0x30, 0x49, 0x8B, 0x06 } },            // mov rax, [r14]
				{ load + 0x1A, { 0x8B, 0x94, 0x38, 0xCC, 0x00, 0x00, 0x00 } },  // mov edx, [rax+rdi+0CCh]
				{ store, { 0x0F, 0x58, 0xD1, 0xF3, 0x0F, 0x11, 0x56, 0x60,   // movss [rsi+60h], xmm2
					0x0F, 0x28, 0xC2, 0x0F, 0xC6, 0xC2, 0x55 } } }) :
			RELEX::ValidateAll({
				{ update, { 0x4C, 0x8B, 0xDC, 0x55, 0x57, 0x41, 0x55 } },
				{ load - 0x5C, { 0x8B, 0x94, 0x06, 0xCC, 0x00, 0x00, 0x00 } },  // mov edx, [rsi+rax+0CCh]
				{ load, { 0x0F, 0x28, 0x55, 0x10, 0x0F, 0xC6, 0xE0, 0x88,    // movaps xmm2, [rbp+10h]
					0x0F, 0x28, 0xC2, 0x0F, 0xC6, 0xC2, 0x55 } },
				{ store, { 0x0F, 0x29, 0x55, 0x40, 0x0F, 0x28, 0xCA,         // movaps [rbp+40h], xmm2
					0xF3, 0x41, 0x0F, 0x11, 0x56, 0x60 } } });               // movss [r14+60h], xmm2
		if (!valid)
			return SkipMismatch("the sun shadow camera update"sv);

		s_updateCameras = reinterpret_cast<UpdateCameras_t*>(
			RELEX::DetourJump(update, reinterpret_cast<uintptr_t>(&HKUpdateCameras)));
		return s_updateCameras &&
			RELEX::XbyakJump<ToAnchorPatch>(load, loadEnd) != 0 &&
			RELEX::XbyakJump<FromAnchorPatch>(store, storeEnd) != 0;
	}
}

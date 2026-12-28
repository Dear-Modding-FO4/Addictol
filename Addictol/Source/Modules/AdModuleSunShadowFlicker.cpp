#include <Modules/AdModuleSunShadowFlicker.h>
#include <Core/AdUtils.h>

// Before xbyak, whose <windows.h> defines near and far as macros.
#include <RE/B/BSShaderManager.h>
#include <RE/B/BSShadowDirectionalLight.h>
#include <RE/N/NiLight.h>
#include <RE/S/ShadowSettings.h>
#include <RE/S/ShadowSceneNode.h>

#include <Core/AdXbyak.h>

namespace Addictol
{
	namespace sunShadowFlickerDetail
	{
		using RE::BSShadowDirectionalLight;
		using ShadowMapData = BSShadowDirectionalLight::ShadowMapData;
		using UpdateCameras_t = bool(BSShadowDirectionalLight*, RE::NiCamera*);

		// Same stride as ShadowMapData, so the engine's cascade offset indexes both.
		struct alignas(16) CascadeGrid
		{
			RE::NiPoint3 anchor;
			float pad0C;
			float span;
			std::byte pad14[sizeof(ShadowMapData) - 0x14];
		};
		static_assert(sizeof(CascadeGrid) == sizeof(ShadowMapData));

		inline constexpr float kLightCameraDistance = 15000.0f;
		inline constexpr float kMaxAnchorDistance = 1024.0f;
		// Room for the texel that snapping can add.
		inline constexpr float kSpanMargin = 1.0f + 1.0f / 512.0f;
		// Keeps small field of view changes from resizing texels.
		inline constexpr float kMinSpanUse = 0.8f;

		static UpdateCameras_t* s_updateCameras = nullptr;
		static CascadeGrid s_grids[std::extent_v<decltype(BSShadowDirectionalLight::fitBounds)>]{};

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

			const auto count = std::min<size_t>(a_light.shadowMapCount, std::size(s_grids));
			for (size_t index = 0; index < count; ++index)
			{
				const auto* const camera = a_light.shadowMapData[index].camera;
				if (!camera)
					continue;

				auto& anchor = s_grids[index].anchor;
				const auto position = camera->local.translate + a_light.acceptedDirection * kLightCameraDistance;
				if (position.GetSquaredDistance(anchor) > kMaxAnchorDistance * kMaxAnchorDistance)
					anchor = position;
			}
		}

		// Longest distance across a view slab, whichever way the camera faces.
		static float GetWidestSpan(float a_slope, float a_near, float a_far) noexcept
		{
			return std::max(2.0f * a_far * a_slope, std::hypot((a_near + a_far) * a_slope, a_far - a_near));
		}

		static void FitSpans(const BSShadowDirectionalLight& a_light, const RE::NiCamera& a_camera) noexcept
		{
			const auto& [left, right, top, bottom, cameraNear, cameraFar, ortho] = a_camera.viewFrustum;
			const auto slope = std::hypot(right, top);
			const auto blend = std::max(RE::ShadowSettings::GetBlendSplitDirShadow()->GetFloat(), 0.0f);
			const auto count = std::min<size_t>(a_light.shadowMapCount, std::size(s_grids));
			for (size_t index = 0; index < count; ++index)
			{
				const auto nearDistance = index ? a_light.splitDistances[index - 1] - blend : cameraNear;
				const auto farDistance = a_light.splitDistances[index] + blend;
				const auto needed = GetWidestSpan(slope, nearDistance, farDistance) * kSpanMargin;

				auto& span = s_grids[index].span;
				if (needed > span || needed < span * kMinSpanUse)
					span = needed;
			}
		}

		// Without a span the game sizes the texels itself.
		static void ClearSpans() noexcept
		{
			for (auto& grid : s_grids)
				grid.span = 0.0f;
		}

		static bool HKUpdateCameras(BSShadowDirectionalLight* a_light, RE::NiCamera* a_camera) noexcept
		{
			if (!IsWorldSun(a_light) || a_camera->viewFrustum.ortho)
			{
				ClearSpans();
				return s_updateCameras(a_light, a_camera);
			}

			FitSpans(*a_light, *a_camera);
			if (bAdditionalContinuousSunShadows.GetValue())
				FollowSun(*a_light);

			const auto result = s_updateCameras(a_light, a_camera);
			MoveAnchors(*a_light);
			return result;
		}

		// rcx is dead at every site.
		struct CascadeStub : RELEX::Stub
		{
			const bool og = RELEX::IsRuntimeOG();
			const Xbyak::Reg64& cascade = og ? rdi : rsi;  // engine cascade offset
		};

		struct TexelSizePatch : CascadeStub
		{
			explicit TexelSizePatch(uintptr_t a_resume, uintptr_t a_sized)
			{
				const auto& inverseWidth = og ? xmm9 : xmm11;
				Xbyak::Label sizeByGame;

				mulss(xmm1, inverseWidth);
				mov(rcx, reinterpret_cast<uintptr_t>(s_grids));
				movss(xmm2, ptr[rcx + cascade + offsetof(CascadeGrid, span)]);
				mulss(xmm2, inverseWidth);
				comiss(xmm1, xmm2);
				jae(sizeByGame);
				mov(dword[rax + cascade + offsetof(ShadowMapData, gridQuantizer)], 1);
				movss(ptr[rax + cascade + offsetof(ShadowMapData, worldUnitsPerTexel)], xmm2);
				JumpTo(a_sized);

				L(sizeByGame);
				JumpTo(a_resume);
			}
		};

		// The game snaps to the integer quantizer, which cannot hold a fraction.
		struct SnapSizePatch : CascadeStub
		{
			explicit SnapSizePatch(uintptr_t a_resume)
			{
				const auto& size = og ? xmm5 : xmm4;
				Xbyak::Label reciprocal;
				Xbyak::Label done;

				if (!og)
					mov(rax, ptr[rdi + offsetof(BSShadowDirectionalLight, shadowMapData)]);
				test(edx, edx);
				jle(reciprocal);
				movss(size, ptr[rax + cascade + offsetof(ShadowMapData, worldUnitsPerTexel)]);
				jmp(done);
				L(reciprocal);
				cvtdq2ps(size, size);
				L(done);
				if (og)
					movaps(xmm0, xmm1);
				else
					addps(xmm1, xmm2);
				JumpTo(a_resume);
			}
		};

		// The game truncates the span to whole units before dividing by the size.
		struct ViewportPatch : CascadeStub
		{
			explicit ViewportPatch(uintptr_t a_resume)
			{
				if (og)
				{
					const auto size = ptr[r8 + cascade + offsetof(ShadowMapData, worldUnitsPerTexel)];
					divss(xmm0, size);
					cvtss2si(rax, xmm0);
					movaps(xmm0, xmm3);
					subss(xmm0, xmm6);
					divss(xmm0, size);
					roundss(xmm0, xmm0, 0);
				}
				else
				{
					mulss(xmm0, xmm2);
					mulss(xmm1, xmm2);
					cvtss2si(eax, xmm0);
					cvtss2si(edx, xmm1);
					movaps(xmm2, xmm8);  // 1.0
				}
				JumpTo(a_resume);
			}
		};

		struct ToAnchorPatch : CascadeStub
		{
			explicit ToAnchorPatch(uintptr_t a_resume)
			{
				mov(rcx, reinterpret_cast<uintptr_t>(s_grids));
				if (og)
				{
					movaps(xmm1, ptr[rbp + 0x200]);
					subps(xmm1, ptr[rcx + cascade]);
				}
				else
				{
					movaps(xmm2, ptr[rbp + 0x10]);
					subps(xmm2, ptr[rcx + cascade]);
					shufps(xmm4, xmm0, 0x88);
				}
				JumpTo(a_resume);
			}
		};

		struct FromAnchorPatch : CascadeStub
		{
			explicit FromAnchorPatch(uintptr_t a_resume)
			{
				mov(rcx, reinterpret_cast<uintptr_t>(s_grids));
				if (og)
				{
					addps(xmm2, xmm1);
					addps(xmm2, ptr[rcx + cascade]);
					movss(ptr[rsi + 0x60], xmm2);
				}
				else
				{
					addps(xmm2, ptr[rcx + cascade]);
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

		// Texel size from the fitted span, and the end of the game's rounding.
		const auto sizing = update + (og ? 0x184C : 0x16EF);
		const auto sized = update + (og ? 0x1902 : 0x17B5);
		// Quantizer conversion, and span to viewport conversion.
		const auto snap = update + (og ? 0x198B : 0x1896);
		const auto viewport = update + (og ? 0x1D46 : 0x1C4C);
		const auto viewportEnd = viewport + (og ? 0x16 : 8);

		const bool valid = og ?
			RELEX::ValidateAll({
				{ update, { 0x4C, 0x8B, 0xDC, 0x49, 0x89, 0x53, 0x10, 0x55, 0x41, 0x57 } },
				{ sizing, { 0xF3, 0x41, 0x0F, 0x59, 0xC9, 0x0F, 0x2F, 0x0D } },  // mulss xmm1, xmm9
				{ sizing + 0xC, { 0xF3, 0x0F, 0x11, 0x8C, 0x38, 0xC8, 0x00, 0x00, 0x00 } },
				{ load, { 0x0F, 0x28, 0x8D, 0x00, 0x02, 0x00, 0x00,          // movaps xmm1, [rbp+200h]
					0x0F, 0x28, 0x85, 0xE0, 0x00, 0x00, 0x00,                // movaps xmm0, [rbp+0E0h]
					0x0F, 0x28, 0x6D, 0x30, 0x49, 0x8B, 0x06 } },            // mov rax, [r14]
				{ load + 0x1A, { 0x8B, 0x94, 0x38, 0xCC, 0x00, 0x00, 0x00 } },  // mov edx, [rax+rdi+0CCh]
				{ snap, { 0x0F, 0x5B, 0xED, 0x0F, 0x28, 0xC1 } },               // cvtdq2ps xmm5, xmm5
				{ snap + 0x22, { 0x41, 0x0F, 0x28, 0xE0 } },                    // movaps xmm4, xmm8
				{ snap + 0x2C, { 0xF3, 0x0F, 0x5E, 0xE5 } },                    // divss xmm4, xmm5
				{ store, { 0x0F, 0x58, 0xD1, 0xF3, 0x0F, 0x11, 0x56, 0x60,   // movss [rsi+60h], xmm2
					0x0F, 0x28, 0xC2, 0x0F, 0xC6, 0xC2, 0x55 } },
				{ viewport - 0x14, { 0x41, 0x0F, 0x28, 0xE8 } },                // movaps xmm5, xmm8
				{ viewport, { 0xF3, 0x41, 0x0F, 0x5E, 0xAC, 0x38, 0xC8, 0x00, 0x00, 0x00,
					0xF3, 0x48, 0x0F, 0x2C, 0xC0, 0x0F, 0x28, 0xC3, 0xF3, 0x0F, 0x5C, 0xC6,
					0x0F, 0xB7, 0xC8 } } }) :                                // movzx ecx, ax
			RELEX::ValidateAll({
				{ update, { 0x4C, 0x8B, 0xDC, 0x55, 0x57, 0x41, 0x55 } },
				{ sizing, { 0xF3, 0x41, 0x0F, 0x59, 0xCB,                    // mulss xmm1, xmm11
					0xF3, 0x0F, 0x11, 0x8C, 0x30, 0xC8, 0x00, 0x00, 0x00 } },
				{ sized, { 0x48, 0x8B, 0x87, 0x98, 0x01, 0x00, 0x00 } },     // mov rax, [rdi+198h]
				{ load - 0x5C, { 0x8B, 0x94, 0x06, 0xCC, 0x00, 0x00, 0x00 } },  // mov edx, [rsi+rax+0CCh]
				{ load, { 0x0F, 0x28, 0x55, 0x10, 0x0F, 0xC6, 0xE0, 0x88,    // movaps xmm2, [rbp+10h]
					0x0F, 0x28, 0xC2, 0x0F, 0xC6, 0xC2, 0x55 } },
				{ store, { 0x0F, 0x29, 0x55, 0x40, 0x0F, 0x28, 0xCA,         // movaps [rbp+40h], xmm2
					0xF3, 0x41, 0x0F, 0x11, 0x56, 0x60 } },                  // movss [r14+60h], xmm2
				{ snap, { 0x0F, 0x5B, 0xE4, 0x0F, 0x58, 0xCA,                // cvtdq2ps xmm4, xmm4
					0xF3, 0x0F, 0x5E, 0xDC } },                              // divss xmm3, xmm4
				{ viewport - 0x1C, { 0x41, 0x0F, 0x28, 0xD0 } },             // movaps xmm2, xmm8
				{ viewport, { 0xF3, 0x0F, 0x2C, 0xC0, 0xF3, 0x0F, 0x2C, 0xD1,  // cvttss2si edx, xmm1
					0x0F, 0xB7, 0xC0 } } });
		if (!valid)
			return SkipMismatch("the sun shadow camera update"sv);

		s_updateCameras = reinterpret_cast<UpdateCameras_t*>(
			RELEX::DetourJump(update, reinterpret_cast<uintptr_t>(&HKUpdateCameras)));
		return s_updateCameras &&
			RELEX::XbyakJump<TexelSizePatch>(sizing, sizing + 5, sized) != 0 &&
			RELEX::XbyakJump<SnapSizePatch>(snap, snap + 6) != 0 &&
			RELEX::XbyakJump<ViewportPatch>(viewport, viewportEnd) != 0 &&
			RELEX::XbyakJump<ToAnchorPatch>(load, loadEnd) != 0 &&
			RELEX::XbyakJump<FromAnchorPatch>(store, storeEnd) != 0;
	}
}

#pragma once

#include "Core/AdLogControl.h"
#include <array>
#include <cstdint>

namespace Addictol
{
	inline constexpr std::array kMenuLogLevels{
		LogControl::Level::kTrace,
		LogControl::Level::kDebug,
		LogControl::Level::kInfo,
		LogControl::Level::kWarn,
		LogControl::Level::kError,
		LogControl::Level::kCritical,
		LogControl::Level::kOff
	};
	static_assert(
		kMenuLogLevels.size() ==
		static_cast<size_t>(LogControl::Level::kOff) + 1);

	inline constexpr uint32_t kMenuMinRefreshMs{ 100 };
	inline constexpr uint32_t kMenuMaxRefreshMs{ 2000 };

	[[nodiscard]] constexpr uint32_t ClampMenuRefreshMs(uint32_t a_refreshMs) noexcept
	{
		if (a_refreshMs < kMenuMinRefreshMs)
			return kMenuMinRefreshMs;
		if (a_refreshMs > kMenuMaxRefreshMs)
			return kMenuMaxRefreshMs;
		return a_refreshMs;
	}

	[[nodiscard]] constexpr bool ShouldRefreshPanel(
		bool a_hasData,
		uint64_t a_nowQpc,
		uint64_t a_refreshedAtQpc,
		uint64_t a_qpcFrequency,
		uint32_t a_refreshMs) noexcept
	{
		if (!a_hasData || !a_qpcFrequency)
			return true;
		if (a_nowQpc <= a_refreshedAtQpc)
			return false;

		const auto elapsedMs =
			((a_nowQpc - a_refreshedAtQpc) * 1000ull) / a_qpcFrequency;
		return elapsedMs >= ClampMenuRefreshMs(a_refreshMs);
	}
}

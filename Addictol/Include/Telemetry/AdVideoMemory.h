#pragma once

#include <cstdint>

namespace Addictol::Telemetry
{
	// Only the telemetry worker calls this; false until the game has a device.
	[[nodiscard]] bool ReadVideoMemory(uint64_t& a_used, uint64_t& a_budget) noexcept;
}

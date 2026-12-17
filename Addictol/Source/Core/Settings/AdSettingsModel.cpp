#include <Core/Settings/AdSettingsModel.h>
#include <Memory/AdAllocator.h>
#include <Zlib/AdZlibBackend.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <type_traits>

namespace Addictol
{
	namespace
	{
		inline constexpr auto kAllocatorOptions = [] {
			std::array<std::string_view, HEAP_NAMES.size()> options{};
			for (size_t index = 0; index < options.size(); ++index)
				options[index] = HEAP_NAMES[index].name;
			return options;
		}();
		inline constexpr auto kZlibOptions = [] {
			std::array<std::string_view, ZLIB_BACKEND_NAMES.size()> options{};
			for (size_t index = 0; index < options.size(); ++index)
				options[index] = ZLIB_BACKEND_NAMES[index].name;
			return options;
		}();
		inline constexpr std::array<std::string_view, 7> kLogLevelOptions{
			"trace",
			"debug",
			"info",
			"warn",
			"error",
			"critical",
			"off"
		};
		[[nodiscard]] bool IsSettingKey(
			const SettingEntry& a_setting,
			std::string_view a_key) noexcept
		{
			return a_setting.Section() == "Additional" &&
				a_setting.Key() == a_key;
		}
	}

	std::string_view SettingDisplayCategoryName(
		SettingDisplayCategory a_category) noexcept
	{
		switch (a_category)
		{
		case SettingDisplayCategory::kStability:
			return "Stability";
		case SettingDisplayCategory::kPerformance:
			return "Performance";
		case SettingDisplayCategory::kVisuals:
			return "Visuals";
		case SettingDisplayCategory::kAudio:
			return "Audio";
		case SettingDisplayCategory::kGameplay:
			return "Gameplay";
		case SettingDisplayCategory::kInterface:
			return "Interface";
		case SettingDisplayCategory::kDiagnostics:
			return "Diagnostics";
		default:
			return {};
		}
	}

	std::span<const std::string_view> SettingStringOptions(
		const SettingEntry& a_setting) noexcept
	{
		if (IsSettingKey(a_setting, "sAllocator"))
			return kAllocatorOptions;
		if (IsSettingKey(a_setting, "sZlibBackend"))
			return kZlibOptions;
		if (IsSettingKey(a_setting, "sLogLevel") ||
			IsSettingKey(a_setting, "sLogFlushLevel"))
			return kLogLevelOptions;
		return {};
	}

	SettingValue NormalizeSettingValue(
		const SettingEntry& a_setting,
		SettingValue a_value)
	{
		const auto range = a_setting.NumericRange();
		std::visit(
			[&](auto& a_typedValue) {
				using T = std::remove_cvref_t<decltype(a_typedValue)>;
				if constexpr (
					std::is_same_v<T, double> ||
					std::is_same_v<T, int64_t> ||
					std::is_same_v<T, uint64_t>)
				{
					auto number = static_cast<double>(a_typedValue);
					if constexpr (std::is_same_v<T, double>)
					{
						if (!std::isfinite(number))
							number = std::get<double>(a_setting.DefaultValue());
						number = std::clamp(
							number,
							-static_cast<double>(
								(std::numeric_limits<float>::max)()),
							static_cast<double>(
								(std::numeric_limits<float>::max)()));
					}
					else if constexpr (std::is_same_v<T, int64_t>)
					{
						number = std::clamp(
							number,
							static_cast<double>(
								(std::numeric_limits<int32_t>::min)()),
							static_cast<double>(
								(std::numeric_limits<int32_t>::max)()));
					}
					else
					{
						number = (std::min)(
							number,
							static_cast<double>(
								(std::numeric_limits<uint32_t>::max)()));
					}
					if (range && range->minimum)
						number = (std::max)(number, *range->minimum);
					if (range && range->maximum)
						number = (std::min)(number, *range->maximum);
					a_typedValue = static_cast<T>(number);
				}
			},
			a_value);
		return a_value;
	}

}

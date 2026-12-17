#pragma once

#include <REX/REX.h>

#include <atomic>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include <DearModdingUI/Localization.h>

namespace Addictol
{
	enum class SettingValueType : uint8_t
	{
		kBoolean,
		kFloat32,
		kInt32,
		kUInt32,
		kString
	};

	enum class SettingApplyTiming : uint8_t
	{
		kImmediate,
		kNextLaunch
	};

	enum class SettingDisplayCategory : uint8_t
	{
		kStability,
		kPerformance,
		kVisuals,
		kAudio,
		kGameplay,
		kInterface,
		kDiagnostics,
		kCount
	};

	struct SettingNumericRange
	{
		std::optional<double> minimum;
		std::optional<double> maximum;
	};

	using SettingValue = std::variant<bool, double, int64_t, uint64_t, std::string>;

	class SettingEntry
	{
		friend class SettingRegistry;

	public:
		[[nodiscard]] std::string_view Section() const noexcept { return m_section; }
		[[nodiscard]] std::string_view Key() const noexcept { return m_key; }
		[[nodiscard]] std::string_view DisplayName() const noexcept { return m_displayName; }
		[[nodiscard]] SettingDisplayCategory DisplayCategory() const noexcept
		{
			return m_displayCategory;
		}
		[[nodiscard]] SettingValueType Type() const noexcept { return m_type; }
		[[nodiscard]] const SettingValue& DefaultValue() const noexcept { return m_default; }
		[[nodiscard]] SettingValue BaseValue() const { return m_readBase(m_setting); }
		[[nodiscard]] SettingValue Value() const;
		[[nodiscard]] bool SetValue(const SettingValue& a_value) const;
		[[nodiscard]] std::string Description() const noexcept { return m_description ? m_description->GetValue() : "<LOOKUP LOCSTRING>"; }
		[[nodiscard]] SettingApplyTiming ApplyTiming() const noexcept { return m_applyTiming; }
		[[nodiscard]] const std::optional<SettingNumericRange>& NumericRange() const noexcept
		{
			return m_numericRange;
		}

	private:
		template <class>
		friend class TomlSetting;

		using ReadFunction = SettingValue (*)(const void*);
		using WriteFunction = bool (*)(void*, const SettingValue&);

		SettingEntry(
			std::string_view a_section,
			std::string_view a_key,
			SettingDisplayCategory a_displayCategory,
			SettingValueType a_type,
			dmui::localize::LocalizeString* a_description,
			SettingApplyTiming a_applyTiming,
			std::optional<SettingNumericRange> a_numericRange,
			void* a_setting,
			ReadFunction a_readBase,
			ReadFunction a_read,
			WriteFunction a_write);

		std::string m_section;
		std::string m_key;
		std::string m_displayName;
		SettingDisplayCategory m_displayCategory;
		SettingValueType m_type;
		dmui::localize::LocalizeString* m_description;
		SettingApplyTiming m_applyTiming;
		std::optional<SettingNumericRange> m_numericRange;
		void* m_setting;
		SettingValue m_default;
		ReadFunction m_readBase;
		ReadFunction m_read;
		WriteFunction m_write;
	};

	class SettingRegistry
	{
	public:
		[[nodiscard]] static SettingRegistry& GetSingleton() noexcept;

		[[nodiscard]] std::span<const SettingEntry* const> Settings() const noexcept;
		[[nodiscard]] const SettingEntry* Find(
			std::string_view a_section,
			std::string_view a_key) const noexcept;
		[[nodiscard]] const SettingEntry* Find(
			const REX::TOML::Bool<>* a_setting) const noexcept;
		[[nodiscard]] bool ContainsSection(std::string_view a_section) const noexcept;

	private:
		template <class>
		friend class TomlSetting;

		void Register(SettingEntry a_entry);

		std::vector<std::unique_ptr<SettingEntry>> m_storage;
		std::vector<const SettingEntry*> m_settings;
		mutable std::atomic_bool m_enumerated{ false };
	};

	template <class T>
	class TomlSetting final :
		public REX::TTomlSetting<T>
	{
		using Base = REX::TTomlSetting<T>;

		static constexpr SettingValueType ValueType() noexcept
		{
			if constexpr (std::is_same_v<T, bool>)
				return SettingValueType::kBoolean;
			else if constexpr (std::is_same_v<T, float>)
				return SettingValueType::kFloat32;
			else if constexpr (std::is_same_v<T, int32_t>)
				return SettingValueType::kInt32;
			else if constexpr (std::is_same_v<T, uint32_t>)
				return SettingValueType::kUInt32;
			else
			{
				static_assert(std::is_same_v<T, std::string>);
				return SettingValueType::kString;
			}
		}

		[[nodiscard]] static SettingValue Encode(T a_value)
		{
			if constexpr (std::is_same_v<T, bool>)
				return a_value;
			else if constexpr (std::is_same_v<T, float>)
				return static_cast<double>(a_value);
			else if constexpr (std::is_same_v<T, int32_t>)
				return static_cast<int64_t>(a_value);
			else if constexpr (std::is_same_v<T, uint32_t>)
				return static_cast<uint64_t>(a_value);
			else
				return a_value;
		}

		[[nodiscard]] static SettingValue ReadBase(const void* a_setting)
		{
			return Encode(static_cast<const Base*>(a_setting)->GetValueDefault());
		}

		[[nodiscard]] static SettingValue Read(const void* a_setting)
		{
			return Encode(static_cast<const Base*>(a_setting)->GetValue());
		}

		[[nodiscard]] static bool Write(void* a_setting, const SettingValue& a_value)
		{
			auto* setting = static_cast<Base*>(a_setting);
			if constexpr (std::is_same_v<T, bool>)
			{
				const auto* value = std::get_if<bool>(&a_value);
				if (!value)
					return false;
				setting->SetValue(*value);
			}
			else if constexpr (std::is_same_v<T, float>)
			{
				const auto* value = std::get_if<double>(&a_value);
				if (!value)
					return false;
				setting->SetValue(static_cast<float>(*value));
			}
			else if constexpr (std::is_same_v<T, int32_t>)
			{
				const auto* value = std::get_if<int64_t>(&a_value);
				if (!value ||
					*value < (std::numeric_limits<int32_t>::min)() ||
					*value > (std::numeric_limits<int32_t>::max)())
					return false;
				setting->SetValue(static_cast<int32_t>(*value));
			}
			else if constexpr (std::is_same_v<T, uint32_t>)
			{
				const auto* value = std::get_if<uint64_t>(&a_value);
				if (!value || *value > (std::numeric_limits<uint32_t>::max)())
					return false;
				setting->SetValue(static_cast<uint32_t>(*value));
			}
			else
			{
				const auto* value = std::get_if<std::string>(&a_value);
				if (!value)
					return false;
				setting->SetValue(*value);
			}
			return true;
		}

	public:
		TomlSetting(
			std::string_view a_section,
			std::string_view a_key,
			SettingDisplayCategory a_displayCategory,
			T a_default,
			dmui::localize::LocalizeString* a_description,
			SettingApplyTiming a_applyTiming,
			std::optional<SettingNumericRange> a_numericRange = std::nullopt) :
			Base(a_section, a_key, std::move(a_default))
		{
			SettingRegistry::GetSingleton().Register({
				a_section,
				a_key,
				a_displayCategory,
				ValueType(),
				a_description,
				a_applyTiming,
				std::move(a_numericRange),
				static_cast<Base*>(this),
				&ReadBase,
				&Read,
				&Write
			});
		}
	};

	using BoolSetting = TomlSetting<bool>;
	using F32Setting = TomlSetting<float>;
	using I32Setting = TomlSetting<int32_t>;
	using U32Setting = TomlSetting<uint32_t>;
	using StrSetting = TomlSetting<std::string>;
}

#pragma once

#include <Zlib/AdZlibBackend.h>
#include <concepts>

namespace Addictol
{
	inline constexpr int32_t INFLATE_OK = 0;
	inline constexpr int32_t INFLATE_END = 1;
	inline constexpr int32_t INFLATE_NEED_DICT = 2;
	inline constexpr int32_t INFLATE_STREAM_ERROR = -2;
	inline constexpr int32_t INFLATE_DATA_ERROR = -3;
	inline constexpr int32_t INFLATE_MEM_ERROR = -4;
	inline constexpr int32_t INFLATE_BUF_ERROR = -5;
	inline constexpr int32_t INFLATE_VERSION_ERROR = -6;

	struct InflateHeader
	{
		int32_t text{};
		uint32_t time{};
		int32_t xflags{}, os{};
		uint8_t* extra{};
		uint32_t extra_len{}, extra_max{};
		uint8_t* name{};
		uint32_t name_max{};
		uint8_t* comment{};
		uint32_t comm_max{};
		int32_t hcrc{}, done{};
	};

	template<class T>
	concept WholeInflateDecoder = requires(std::span<const uint8_t> a_input, std::span<uint8_t> a_output)
	{
		{ T::Decode(a_input, a_output) } noexcept -> std::same_as<ZlibDecodeResult>;
	};

	template<class T>
	concept StreamingInflateDecoder = requires(typename T::State& a_state, const typename T::State& a_const, ZlibInflate::Stream& a_stream,
		std::span<const uint8_t> a_dictionary, InflateHeader& a_header)
	{
		{ T::Init(a_state, 15) } noexcept -> std::same_as<int32_t>;
		{ T::Inflate(a_state, a_stream, 0) } noexcept -> std::same_as<int32_t>;
		{ T::Reset(a_state) } noexcept -> std::same_as<int32_t>;
		{ T::Reset2(a_state, 15) } noexcept -> std::same_as<int32_t>;
		{ T::End(a_state) } noexcept -> std::same_as<int32_t>;
		{ T::HasPendingOutput(a_state) } noexcept -> std::same_as<bool>;
		{ T::Copy(a_state, a_const) } noexcept -> std::same_as<int32_t>;
		{ T::SetDictionary(a_state, a_dictionary) } noexcept -> std::same_as<int32_t>;
		{ T::Sync(a_state, a_stream) } noexcept -> std::same_as<int32_t>;
		{ T::Prime(a_state, 0, 0) } noexcept -> std::same_as<int32_t>;
		{ T::Mark(a_const) } noexcept -> std::same_as<int32_t>;
		{ T::GetHeader(a_state, a_header) } noexcept -> std::same_as<int32_t>;
		{ T::Undermine(a_state, 0) } noexcept -> std::same_as<int32_t>;
		{ T::ResetKeep(a_state) } noexcept -> std::same_as<int32_t>;
		{ T::SyncPoint(a_const) } noexcept -> std::same_as<int32_t>;
	};

	struct NoWholeInflateDecoder {};
}

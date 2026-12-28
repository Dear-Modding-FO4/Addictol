#include <Modules/AdModuleFixedLooseStreamRecreateBuffer.h>
#include <Core/AdUtils.h>

namespace Addictol
{
	namespace CheckPerf
	{
		struct ReadStats
		{
			std::uint64_t calls			= 0;	// всего вызовов с старта
			std::uint64_t batchCalls	= 0;	// вызовов в текущем окне
			double        accumMs		= .0;	// сумма elapsed за окно (мс)
			double        maxMs			= .0;	// максимум за окно
		};

		static ReadStats s_stats;

		static std::int32_t LooseFileStream__DoRead(void* a_stream, void* a_buffer,
			std::uint64_t a_bufferSize, std::uint64_t a_unk, std::uint64_t& a_readCount);

		decltype(&LooseFileStream__DoRead) LooseFileStream__DoRead_Orig = nullptr;

		static std::int32_t LooseFileStream__DoRead(void* a_stream, void* a_buffer,
			std::uint64_t a_bufferSize, std::uint64_t a_unk, std::uint64_t& a_readCount)
		{
			const double t1			= globalQpcTimer.Now();
			auto result				= LooseFileStream__DoRead_Orig(a_stream, a_buffer,
																	a_bufferSize, a_unk, a_readCount);
			const double elapsedMs	= globalQpcTimer.Now() - t1;

			++s_stats.calls;
			++s_stats.batchCalls;
			s_stats.accumMs += elapsedMs;
			if (elapsedMs > s_stats.maxMs)
				s_stats.maxMs = elapsedMs;

			constexpr std::uint64_t kBatch = 100'000;
			if (s_stats.batchCalls >= kBatch) {
				REX::INFO("LooseFileStream::DoRead avg over {} calls: {:.0f} ns (max {:.0f} ns), total {}",
					kBatch,
					(s_stats.accumMs / static_cast<double>(s_stats.batchCalls)) * 1'000'000.0,
					s_stats.maxMs * 1'000'000.0,
					s_stats.calls);

				s_stats.batchCalls	= 0;
				s_stats.accumMs		= .0;
				s_stats.maxMs		= .0;
			}

			return result;
		}
	}

	ModuleFixedLooseStreamRecreateBuffer::ModuleFixedLooseStreamRecreateBuffer() :
		Module("Fixed LooseStream Recreate Buffer", &bFixesLooseStreamRecreateBuffer)
	{}

	bool ModuleFixedLooseStreamRecreateBuffer::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		// CreateBuffer was placed inside the if (streamerID == -1) branch in DoOpen, 
		// the engine never allocates StreamBuffer<LooseFileSBTraits> when BSSystemFileStreamer is active,
		// forcing small sequential reads (such as NIF/DDS header parsing) through the heavyweight global 
		// page-cache path every single time.

		auto target = RE::ID::BSResource::LooseFileStream::DoOpen;
		const auto skipBuffer = REL::Relocation(target, REL::Offset{ 0x8C, 0x9B, 0x9D }).address();
		const auto afterStreamer = REL::Relocation(target, REL::Offset{ 0xA0, 0xB3, 0xB5 }).address();

		const bool matches = RELEX::IsRuntimeOG() ?
			RELEX::ValidateAll({
				{ skipBuffer, { 0x74, 0x22 } },
				{ afterStreamer, { 0xEB, 0x0E, 0xF6, 0x46, 0x0C, 0x02 } } }) :
			RELEX::ValidateAll({
				{ skipBuffer, { 0x0F, 0x84, 0x3D, 0x01, 0x00, 0x00 } },
				{ afterStreamer, { 0xE9, 0x26, 0x01, 0x00, 0x00 } } });
		if (!matches)
			return SkipMismatch("the loose file open"sv);

		if (RELEX::IsRuntimeOG())
		{
			REL::Relocation(target, REL::Offset{ 0x8D }).write({ 0x14 });
			REL::Relocation(target, REL::Offset{ 0xA0 }).write_fill(REL::NOP, 2);
		}
		else
		{
			REL::Relocation(target, REL::Offset{ 0x9B, 0x9B, 0x9D }).write({ 0x74, 0x1B, 0x90, 0x90, 0x90, 0x90 });
			REL::Relocation(target, REL::Offset{ 0xB3, 0xB3, 0xB5 }).write_fill(REL::NOP, 5);

			//CheckPerf::LooseFileStream__DoRead_Orig = (decltype(&CheckPerf::LooseFileStream__DoRead))
			//	RELEX::DetourJump(REL::ID{ /*2269640*/2269641 }.address(),
			//		(std::uintptr_t)std::addressof(CheckPerf::LooseFileStream__DoRead));
		}

		return true;
	}
}
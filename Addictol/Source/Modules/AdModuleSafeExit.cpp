#include <Modules/AdModuleSafeExit.h>
#include <Telemetry/AdTelemetryHub.h>
#include <Core/AdUtils.h>

#include <RE/S/Setting.h>

#if AD_TRACER
#	include <AdMemoryTracer.h>
#endif

namespace Addictol
{
	inline static void Shutdown() noexcept
	{
#if AD_TRACER
		MemoryTracer::GetSingleton()->Dump();
#endif
		REX::INFO("Shutting Down Game..."sv);
		// The skipped Main::Shutdown also saved Fallout4Prefs.ini.
		if (auto prefs = RE::INIPrefSettingCollection::GetSingleton(); prefs && prefs->Open(true))
		{
			prefs->WriteSettings();
			prefs->Close();
		}
		if (Telemetry::ActiveRelaxed())
			Telemetry::Hub().Stop();
		REX::W32::TerminateProcess(REX::W32::GetCurrentProcess(), EXIT_SUCCESS);
	}

	ModuleSafeExit::ModuleSafeExit() :
		Module("Safe Exit", &bFixesSafeExit)
	{}

	bool ModuleSafeExit::DoInstall(F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		auto& trampoline = REL::GetTrampoline();
		const auto site = REL::Relocation{ RE::ID::WinMain, REL::Offset{ 0x20, 0x20B, 0x20 } }.get();
		// The kGameDataReady pass replaces any call, to win over other plugins.
		if (a_msg ? !RELEX::Validate(site, { 0xE8 }) : !RELEX::IsCallTo(site, RE::ID::Main::Shutdown.address()))
			return SkipMismatch("the exit path"sv);

		trampoline.write_call<5>(site, Shutdown);

		return true;
	}
}

#include <Modules/AdModuleIOCacher.h>
#include <Core/AdUtils.h>

namespace Addictol
{
	ModuleIOCacher::ModuleIOCacher() :
		Module("IO Cacher", &bFixesIOChacher)
	{}

	bool ModuleIOCacher::DoQuery() const noexcept
	{
		if (IsModDLLPresent("libdiskCacheEnabler.dll"))
		{
			Skip("standalone 'libdiskCacheEnabler.dll' is installed"sv);
			return false;
		}

		return true;
	}

	bool ModuleIOCacher::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		auto id = RE::ID::BSSystemFile::DoOpen;

		// Patches the top byte of three CreateFile flag constants.
		const auto flags = REL::Relocation{ id, REL::Offset{ 0x80, 0x84 } }.get();
		const bool matches = RELEX::Validate(flags,
			{ 0xBE, 0x00, 0x00, 0x00, 0x08, 0x85, 0xC0, 0x79, 0x07, 0xBE, 0x00, 0x00, 0x00, 0x68, 0xEB, 0x0C,
				0x0F, 0xBA, 0xE0, 0x1E, 0xB8, 0x00, 0x00, 0x00, 0x28 },
			{ 0xBF, 0x00, 0x00, 0x00, 0x08, 0x85, 0xC0, 0x79, 0x07, 0xBF, 0x00, 0x00, 0x00, 0x68, 0xEB, 0x0C,
				0x0F, 0xBA, 0xE0, 0x1E, 0xB8, 0x00, 0x00, 0x00, 0x28 });
		if (!matches)
			return SkipMismatch("the file open flags"sv);

		RELEX::WriteSafe(REL::Relocation{ id, REL::Offset{ 0x84, 0x88 } }.get(), { 0x10 });
		RELEX::WriteSafe(REL::Relocation{ id, REL::Offset{ 0x8D, 0x91 } }.get(), { 0x50 });
		RELEX::WriteSafe(REL::Relocation{ id, REL::Offset{ 0x98, 0x9C } }.get(), { 0x10 });

		return true;
	}
}
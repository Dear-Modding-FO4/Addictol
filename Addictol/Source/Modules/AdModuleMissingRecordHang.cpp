// Thanks to uniwars for finding this bug in Skyrim: https://www.nexusmods.com/skyrimspecialedition/mods/204915
#include <Modules/AdModuleMissingRecordHang.h>
#include <Core/AdUtils.h>

namespace Addictol
{
	ModuleMissingRecordHang::ModuleMissingRecordHang() :
		Module("Missing Record Hang", &bFixesMissingRecordHang)
	{}

	bool ModuleMissingRecordHang::DoInstall([[maybe_unused]] F4SE::MessagingInterface::Message* a_msg) noexcept
	{
		const auto packages = REL::Relocation<uintptr_t>{ RE::ID::PackageList::InitItem, REL::Offset{ 0xE3 } }.address();
		const auto grasses = REL::Relocation<uintptr_t>{ RE::ID::TESLandTexture::InitItemImpl, REL::Offset{ 0xC9, 0xC3, 0xC3 } }.address();

		if (!RELEX::ValidateAll({
				{ packages, { 0x8B, 0x44, 0x24, 0x70, 0x48, 0x85, 0xC0, 0x0F, 0x84 } },     // mov eax, [rsp+70h]; test rax, rax; je
				{ grasses, { 0x8B, 0x44, 0x24, 0x50, 0x48, 0x85, 0xC0, 0x0F, 0x84 } } }))  // mov eax, [rsp+50h]; test rax, rax; je
			return SkipMismatch("the package and grass list walks"sv);

		// List nodes keep the file-local ID, so the load-order ID never matches.
		RELEX::WriteSafe(packages, { 0x48, 0x8B, 0x03, 0x90 });  // mov rax, [rbx]; nop
		RELEX::WriteSafe(grasses, { 0x48, 0x8B, 0x07, 0x90 });   // mov rax, [rdi]; nop
		return true;
	}
}

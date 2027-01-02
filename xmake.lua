-- include subprojects
includes("Depends/commonlibf4")

-- set project constants
local plugin_name = "Addictol"

-- mod manager folder for xmake install, joined onto FO4_DEV_MODS
local dev_mod_folder = "Addictol - Dev"

-- output paths follow the project, not the working directory: a build invoked with a
-- project root elsewhere must not write generated headers into this tree
local function project_dir(relative)
    return path.join(os.projectdir(), relative)
end

local xmake_library_dir = project_dir(".Lib/xmake")
local xmake_compile_pdb = path.join(os.projectdir(), ".LinkConf", "xmake", "Addictol", "Addictol.pdb")
local xmake_ltcg_output = path.join(os.projectdir(), ".LinkConf", "xmake", "Addictol", "Addictol.iobj")
local xmake_plugin_pdb = path.join(os.projectdir(), ".Build", "F4SE", "Plugins", "Addictol.pdb")
local dependency_interface = {
    inherit = false
}

-- set project settings
set_project(plugin_name)
set_license("GPL-3.0")
set_allowedplats("windows")
set_allowedarchs("x64")
set_allowedmodes("release", "releasedbg")
set_defaultmode("release")
set_arch("x64")
set_languages("c++23")
set_toolchains("msvc")
set_warnings("all")
set_runtimes("MT")

-- keep generated output out of the repo root, alongside the other intermediates
set_config("builddir", ".LinkConf/xmake")

-- set policies
set_policy("build.fence", true)
set_policy("build.ccache", true)
set_policy("build.ccache.global_storage", true)

add_rules("mode.releasedbg")

-- add options
option("msvc_package_toolchain", function()
    set_showmenu(false)

    on_check(function(option)
        os.setenv("CC", "cl")
        os.setenv("CXX", "cl")
        option:enable(true)
    end)
end)

set_config("commonlib_ini", true)
set_config("commonlib_toml", true)
set_config("commonlib_xbyak", true)

-- add requires
add_requires("libdeflate v1.25", { configs = { shared = false } })
add_requires("zlib-ng 2.3.3", { configs = { shared = false, runtimes = "MT", zlib_compat = false } })
add_requires("unordered_dense v4.8.1")

-- define targets
includes("Depends/compression.lua")
includes("Depends/allocators.lua")

target("msdetours-vendored", function()
    set_kind("static")
    set_languages("c++14")
    set_basename("msdetours")
    set_runtimes("MT")
    set_targetdir(xmake_library_dir)
    add_defines("WIN32_LEAN_AND_MEAN")
    for _, source in ipairs({"detours", "modules", "disasm", "image", "creatwth", "disolx86", "disolx64", "disolia64", "disolarm", "disolarm64"}) do
        add_files("Depends/ms-detours/src/" .. source .. ".cpp")
    end
end)

target("spdlog-vendored", function()
    set_kind("static")
    set_basename("spdlog")
    set_arch("x64")
    set_languages("c++latest")
    set_optimize("fastest")
    set_runtimes("MT")
    set_symbols("debug")
    set_exceptions("cxx")
    set_targetdir(xmake_library_dir)
    set_objectdir(".LinkConf/xmake/spdlog")
    set_dependir(".LinkConf/xmake/spdlog/deps")

    -- add source files
    add_files(
        "Depends/spdlog/src/async.cpp",
        "Depends/spdlog/src/bundled_fmtlib_format.cpp",
        "Depends/spdlog/src/cfg.cpp",
        "Depends/spdlog/src/color_sinks.cpp",
        "Depends/spdlog/src/file_sinks.cpp",
        "Depends/spdlog/src/spdlog.cpp",
        "Depends/spdlog/src/stdout_sinks.cpp"
    )

    -- add include directories
    add_includedirs("Depends/spdlog/include", { public = true })

    -- add defines
    add_defines(
        "SPDLOG_COMPILED_LIB",
        "SPDLOG_USE_STD_FORMAT",
        "SPDLOG_WCHAR_TO_UTF8_SUPPORT",
        "WIN32",
        "NDEBUG",
        "_LIB",
        "FMT_UNICODE=0",
        "_MBCS"
    )

    -- add compiler flags
    add_cxxflags(
        "/Oi",
        "/Ot",
        "/GS",
        "/Gy",
        "/fp:precise",
        "/Zc:wchar_t",
        "/Zc:forScope",
        "/Zc:inline",
        "/Gd",
        "/MP",
        { force = true }
    )
end)

target("commonlib-shared", function()
    set_languages("c++latest")
    set_optimize("fastest")
    set_runtimes("MT")
    set_symbols("debug")
    set_targetdir(xmake_library_dir)
    set_objectdir(".LinkConf/xmake/commonlib-shared")
    set_dependir(".LinkConf/xmake/commonlib-shared/deps")

    -- preserve the MSBuild spdlog build
    add_deps("spdlog-vendored", dependency_interface)
    add_includedirs("Depends/spdlog/include", { public = true })

    -- preserve the MSBuild header ABI and Xbyak codegen
    add_includedirs("Depends/toml11/single_include", "Depends/INI", "Depends")
    add_defines(
        "NDEBUG",
        "_LIB",
        "FMT_UNICODE=0",
        "NORASTEROPS",
        "NOGDI",
        "NOMINMAX",
        "XBYAK_NO_OP_NAMES",
        "COMMONLIB_RUNTIMECOUNT=3"
    )
end)

target("commonlibf4", function()
    set_languages("c++latest")
    set_optimize("fastest")
    set_runtimes("MT")
    set_symbols("debug")
    set_targetdir(xmake_library_dir)
    set_objectdir(".LinkConf/xmake/commonlibf4")
    set_dependir(".LinkConf/xmake/commonlibf4/deps")
    add_defines("NDEBUG")
end)

target("detours", function()
    set_kind("static")
    set_arch("x64")
    set_languages("c++latest")
    set_optimize("fastest")
    set_runtimes("MT")
    set_symbols("debug")
    set_exceptions("cxx")
    set_targetdir(xmake_library_dir)
    set_objectdir(".LinkConf/xmake/detours")
    set_dependir(".LinkConf/xmake/detours/deps")

    -- add source files
    add_files(
        "Depends/detours/detours/Detours.cpp",
        "Depends/detours/detours/Detours32.cpp",
        "Depends/detours/detours/Detours64.cpp",
        "Depends/detours/detours/stdafx.cpp",
        "Depends/detours/detours/HideStaticLibSymbols.c"
    )

    -- add include directories
    add_includedirs("Depends/detours", { public = true })
    add_includedirs(
        "Depends/detours/detours",
        "Depends/detours/detours/zydis/msvc",
        "Depends/detours/detours/zydis/src",
        "Depends/detours/detours/zydis/dependencies/zycore/include",
        "Depends/detours/detours/zydis/include"
    )

    -- add defines
    add_defines("ZYDIS_STATIC_DEFINE", "WIN32", "NDEBUG", "_LIB")

    -- set precompiled header
    set_pcxxheader("Depends/detours/detours/stdafx.h")
end)

target("vmm", function()
    set_kind("static")
    set_basename("VoltekLib.MemoryManager")
    set_arch("x64")
    set_languages("c++latest")
    set_optimize("fastest")
    set_runtimes("MT")
    set_symbols("debug")
    set_exceptions("cxx")
    set_targetdir(xmake_library_dir)
    set_objectdir(".LinkConf/xmake/vmm")
    set_dependir(".LinkConf/xmake/vmm/deps")

    -- add source files
    add_files(
        "Depends/vmm/dllmain.cpp",
        "Depends/vmm/iw/iw.cpp",
        "Depends/vmm/source/valloc.cpp",
        "Depends/vmm/source/vassert.cpp",
        "Depends/vmm/source/vbase.cpp",
        "Depends/vmm/source/vbits.cpp",
        "Depends/vmm/source/vio.cpp",
        "Depends/vmm/source/vmm.cpp",
        "Depends/vmm/source/vmmmain.cpp",
        "Depends/vmm/source/vmapper.cpp",
        "Depends/vmm/source/vsimplelock.cpp"
    )

    -- add include directories
    add_includedirs("Depends/vmm/include", { public = true })
    add_includedirs("Depends/vmm/iw", "Depends/vmm/source")

    -- add defines
    add_defines("VOLTEK_LIB_BUILD", { public = true })
    add_defines("NDEBUG", "NOMINMAX", "WIN32_LEAN_AND_MEAN", "_CRT_SECURE_NO_WARNINGS", "_WINDOWS")

    -- add compiler flags
    add_cxxflags(
        "/Ob2",
        "/Oi",
        "/Ot",
        "/GL",
        "/Gy",
        "/fp:fast",
        "/permissive-",
        "/sdl",
        { force = true }
    )
end)

target("vmm-tests", function()
    set_kind("binary")
    set_arch("x64")
    set_languages("c++23")
    set_optimize("fastest")
    set_runtimes("MT")
    set_targetdir(project_dir(".Build/Tests"))
    set_objectdir(".LinkConf/xmake/vmm-tests")
    set_dependir(".LinkConf/xmake/vmm-tests/deps")

    -- add dependencies
    add_deps("vmm", "mimalloc", "rpmalloc", "spdlog-vendored", "zlib-prefixed", "isa-l")
    add_deps("commonlib-shared", dependency_interface)

    -- add packages
    add_packages("libdeflate", { links = {}, sysincludedirs = {}, defines = {} })
    add_packages("zlib-ng")

    -- add source files
    add_files("Tests/**.cpp")
    add_files("Addictol/Source/Core/AdClock.cpp")
    add_files("Addictol/Source/Core/AdConfigValidation.cpp")
    add_files("Addictol/Source/Core/Settings/**.cpp")
    add_files("Addictol/Source/Memory/AdAllocator.cpp")
    add_files("Addictol/Source/Memory/Heaps/**.cpp")
    add_files("Addictol/Source/Memory/AdProfiledHeap.cpp")
    add_files("Addictol/Source/Telemetry/AdOperationProfile.cpp")
    add_files("Addictol/Source/Telemetry/AdTelemetryHub.cpp")
    add_files("Addictol/Source/Zlib/AdZlibBackend.cpp")
    add_files("Addictol/Source/Zlib/AdOwnedInflate.cpp")
    add_files("Addictol/Source/Zlib/AdZlibInstallation.cpp")
    add_files("Addictol/Source/Zlib/Decoders/**.cpp")
    add_files("Addictol/Source/Zlib/AdZlibOperationProfile.cpp")

    -- add include directories
    add_includedirs(
        "Tests",
        "Addictol/Include",
        "Depends",
        "Depends/commonlibf4/include",
        "Depends/commonlibf4/lib/commonlib-shared/include",
        "Depends/spdlog/include",
        "Depends/vmm/source"
    )

    -- add defines
    add_defines(
        "NDEBUG",
        "NOMINMAX",
        "WIN32_LEAN_AND_MEAN",
        "SPDLOG_COMPILED_LIB",
        "SPDLOG_USE_STD_FORMAT",
        "COMMONLIB_OPTION_TOML",
        "XBYAK_NO_OP_NAMES"
    )

    -- add libraries
    add_linkdirs(xmake_library_dir)
    add_links("deflatestatic", "commonlib-shared", "Psapi")
    add_syslinks(
        "Advapi32",
        "Bcrypt",
        "d3d11",
        "d3dcompiler",
        "Dbghelp",
        "dxgi",
        "Ole32",
        "Shell32",
        "User32",
        "version",
        "ws2_32"
    )
    add_ldflags("/LTCG", { force = true })
end)

-- shared by the plugin and its menu preview
local plugin_includes = {
    "Depends/commonlibf4/include",
    "Depends",
    "Depends/spdlog/include",
    "Depends/detours",
    "Depends/commonlibf4/lib/commonlib-shared/include",
    "Depends/commonlibf4/lib/dearmoddingui-api/include",
    "Version",
    "Addictol/Include",
    "Depends/vmm/include",
    "Depends/vmm/source"
}

-- shared by the plugin and its menu preview
local plugin_defines = {
    "NDEBUG",
    "_WINDOWS",
    "_USRDLL",
    "XBYAK_NO_OP_NAMES",
    "COMMONLIB_OPTION_XBYAK",
    "COMMONLIB_OPTION_INI",
    "COMMONLIB_OPTION_TOML",
    "SPDLOG_COMPILED_LIB",
    "SPDLOG_USE_STD_FORMAT",
    "SPDLOG_WCHAR_TO_UTF8_SUPPORT",
    "FMT_UNICODE=0",
    "WIN32_LEAN_AND_MEAN",
    "_CRT_SECURE_NO_WARNINGS",
    "NOMINMAX",
    "SUPPORT_NG",
    "SUPPORT_OG",
    "COMMONLIB_RUNTIMECOUNT=3",
    "VOLTEK_LIB_BUILD",
    "AD_TRACER=0",
    "AD_TRAMPOLINE_SIZE=4096"
}

-- The resource rule does not track RCDATA payload files.
local function refresh_changelog_resource(target)
    local changelog = project_dir("CHANGELOG.md")
    local resource_object = target:objectfile("Version/resource_version.rc")

    if os.isfile(resource_object) and os.mtime(changelog) > os.mtime(resource_object) then
        os.rm(resource_object)
    end
end

target(plugin_name, function()
    set_kind("shared")
    set_arch("x64")
    set_languages("c++latest")
    set_runtimes("MT")
    set_warnings("all")
    set_targetdir(project_dir(".Build/F4SE/Plugins"))
    set_objectdir(".LinkConf/xmake/Addictol")
    set_dependir(".LinkConf/xmake/Addictol/deps")

    add_installfiles("data/F4SE/Plugins/(**)", { prefixdir = "F4SE/Plugins" })
    add_installfiles("data/Scripts/(**)", { prefixdir = "Scripts" })

    on_config(function(target)
        target:add("installfiles", target:targetfile(), { prefixdir = "F4SE/Plugins" })
        target:add("installfiles", target:symbolfile(), { prefixdir = "F4SE/Plugins" })

        local mods_root = os.getenv("FO4_DEV_MODS")

        if mods_root then
            target:set("installdir", path.join(mods_root, dev_mod_folder))
        end
    end)

    before_build(refresh_changelog_resource)

    -- this target carries no commonlib plugin rule, so the mod payload is the whole install
    on_install(function(target)
        import("target.action.install")(target, {
            binaries = false,
            headers = false,
            libraries = false,
            packages = false
        })
    end)

    -- add dependencies
    add_deps("detours", dependency_interface)
    add_deps("msdetours-vendored", dependency_interface)
    add_deps("commonlib-shared", dependency_interface)
    add_deps("commonlibf4", dependency_interface)
    add_deps("vmm", dependency_interface)
    add_deps("zlib-prefixed", "isa-l", "mimalloc", "rpmalloc")

    -- add packages
    add_packages("libdeflate", { links = {}, sysincludedirs = {}, defines = {} })
    add_packages("unordered_dense", { sysincludedirs = {}, defines = {} })
    add_packages("zlib-ng")

    -- add libraries
    add_linkdirs(xmake_library_dir)
    add_links(
        "detours",
        "msdetours",
        "deflatestatic",
        "commonlibf4",
        "commonlib-shared",
        "spdlog",
        "Advapi32",
        "Bcrypt",
        "dxgi",
        "d3d11",
        "d3dcompiler",
        "Ole32",
        "ws2_32",
        "version",
        "Dbghelp",
        "shlwapi",
        "winhttp",
        "Shell32",
        "VoltekLib.MemoryManager"
    )

    -- add source files
    add_rules("win.sdk.resource")
    add_files("Addictol/Source/**.cpp")
    add_files("Version/resource_version.rc")
    add_headerfiles("Addictol/Include/**.h")

    -- add include directories
    add_includedirs(plugin_includes)

    -- add defines
    add_defines("ADDICTOL_EXPORTS")
    add_defines(plugin_defines)

    -- add compiler flags
    add_cxxflags(
        "/O2",
        "/Ob2",
        "/Oi",
        "/Ot",
        "/GL",
        "/Gy",
        "/Gr",
        "/GS",
        "/arch:AVX",
        "/fp:fast",
        "/EHsc",
        "/permissive-",
        "/sdl",
        "/Zc:forScope",
        "/Zc:inline",
        "/Zc:wchar_t",
        "/MP",
        "/Zi",
        "/FS",
        "/wd4200",
        "/wd4996",
        "/wd26444",
        "/wd26495",
        "/wd4806",
        "/Fd" .. xmake_compile_pdb,
        { force = true }
    )

    -- set precompiled header
    set_pcxxheader("Addictol/Include/Core/AdPCH.h")

    -- add linker flags
    add_shflags(
        "/SUBSYSTEM:WINDOWS",
        "/DEBUG",
        "/DYNAMICBASE",
        "/NXCOMPAT",
        "/OPT:REF",
        "/OPT:ICF",
        "/LTCG:incremental",
        "/MANIFEST",
        "/manifest:embed",
        "/MANIFESTUAC:NO",
        "/LTCGOUT:" .. xmake_ltcg_output,
        "/PDB:" .. xmake_plugin_pdb,
        { force = true }
    )

    after_build(function()
        for _, file in ipairs(os.files(project_dir("data/**"))) do
            local destination = project_dir(path.join(".Build", path.relative(file, project_dir("data"))))
            os.mkdir(path.directory(destination))
            os.cp(file, destination)
        end
    end)
end)

-- the menu without the game, for dmui-preview
target("menu-preview", function()
    set_kind("shared")
    set_default(false)
    set_basename("AddictolMenuPreview")
    set_arch("x64")
    set_languages("c++latest")
    set_runtimes("MT")
    set_warnings("all")
    set_targetdir(project_dir(".Build/Preview"))
    set_objectdir(".LinkConf/xmake/menu-preview")
    set_dependir(".LinkConf/xmake/menu-preview/deps")

    before_build(refresh_changelog_resource)

    -- add dependencies
    add_deps("detours", "msdetours-vendored", "commonlib-shared", "commonlibf4", dependency_interface)

    -- add libraries
    add_linkdirs(xmake_library_dir)
    add_links("detours", "msdetours", "commonlibf4", "commonlib-shared", "spdlog")
    add_syslinks("Advapi32", "Bcrypt", "d3d11", "d3dcompiler", "Dbghelp", "dxgi", "Ole32", "Psapi", "Shell32", "shlwapi", "User32", "version", "winhttp", "ws2_32")

    -- add source files
    add_rules("win.sdk.resource")
    add_files(
        "Tools/AdMenuPreview.cpp",
        "Version/resource_version.rc",
        "Addictol/Source/Menu/**.cpp",
        "Addictol/Source/Core/Settings/**.cpp",
        "Addictol/Source/Core/AdAssert.cpp",
        "Addictol/Source/Core/AdClock.cpp",
        "Addictol/Source/Core/AdConfigValidation.cpp",
        "Addictol/Source/Core/AdIAT.cpp",
        "Addictol/Source/Core/AdLogControl.cpp",
        "Addictol/Source/Core/AdModule.cpp",
        "Addictol/Source/Core/AdModuleDefender.cpp",
        "Addictol/Source/Core/AdModuleManager.cpp",
        "Addictol/Source/Core/AdUtils.cpp",
        "Addictol/Source/Telemetry/AdOperationProfile.cpp",
        "Addictol/Source/Telemetry/AdTelemetryHub.cpp",
        "Addictol/Source/Telemetry/AdTelemetryRuntime.cpp"
    )

    -- add include directories
    add_includedirs(plugin_includes)

    -- add defines
    add_defines(plugin_defines)

    -- add compiler flags
    add_cxxflags("/arch:AVX", "/EHsc", "/permissive-", "/MP", "/wd4200", "/wd4996", { force = true })

    -- set precompiled header
    set_pcxxheader("Addictol/Include/Core/AdPCH.h")
end)

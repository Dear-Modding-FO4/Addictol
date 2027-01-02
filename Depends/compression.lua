local function static_library(name)
    set_kind("static")
    set_languages("c11")
    set_optimize("fastest")
    set_runtimes("MT")
    set_symbols("debug")
    set_targetdir(path.join(os.projectdir(), ".Lib/xmake"))
    set_objectdir(".LinkConf/xmake/" .. name)
    set_dependir(".LinkConf/xmake/" .. name .. "/deps")
    add_defines("NDEBUG")
end

target("zlib-prefixed", function()
    static_library("zlib-prefixed")
    add_includedirs(".", {public = true})
    add_defines("Z_PREFIX", "_CRT_SECURE_NO_DEPRECATE", "_CRT_NONSTDC_NO_DEPRECATE")
    add_files(
        "zlib/adler32.c",
        "zlib/compress.c",
        "zlib/crc32.c",
        "zlib/deflate.c",
        "zlib/gzclose.c",
        "zlib/gzlib.c",
        "zlib/gzread.c",
        "zlib/gzwrite.c",
        "zlib/infback.c",
        "zlib/inffast.c",
        "zlib/inflate.c",
        "zlib/inftrees.c",
        "zlib/trees.c",
        "zlib/uncompr.c",
        "zlib/zutil.c"
    )
end)

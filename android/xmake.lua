add_rules("mode.debug", "mode.release")

add_requires("fmt 11.2.0")

target("dynamic-player-heads-android")
    set_kind("shared")
    set_languages("c++20")
    set_symbols("debug")
    set_basename("dynamic_player_heads")
    add_packages("fmt")
    add_defines("FMT_HEADER_ONLY")
    add_files("../src/android/AndroidMod.cpp")
    add_headerfiles("../src/shared/**.hpp")
    add_includedirs("../src")
    add_includedirs("../third_party/preloader/include")
    add_linkdirs("../third_party/preloader/lib/ARM64")
    add_links("preloader")
    if is_plat("android") then
        set_runtimes("c++_shared")
        add_cxflags("-fPIC", "-O2", "-ffunction-sections", "-fdata-sections", "-fexceptions")
        add_cxxflags("-fno-rtti")
        add_shflags(
            "-Wl,--no-undefined",
            "-Wl,--no-as-needed",
            "-Wl,--gc-sections",
            "-Wl,--hash-style=gnu",
            "-Wl,-z,max-page-size=16384"
        )
        add_links("android", "log", "dl", "m", "c++_shared")
    end

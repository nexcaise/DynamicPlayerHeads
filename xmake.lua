add_rules("mode.release", "mode.debug")

set_xmakever("2.8.5")

local is_android = is_plat("android")
local is_windows = is_plat("windows")

-- Pinned Preloader Android API commit (headers only: the loader provides the implementation).
local preloader_commit = "cc08b40a31471d3e2dedb267f5f17b28da2b0604"
local preloader_version = "0.0.0-" .. preloader_commit:sub(1, 7)

-- Android: Preloader headers, built into a native mod for LeviLauncher.
package("preloader-android")
    set_homepage("https://github.com/LiteLDev/preloader-android")
    set_description("LeviLauncher Android native mod preloader (API headers)")
    set_kind("library", {headeronly = true})
    add_urls("https://github.com/LiteLDev/preloader-android.git")
    add_versions(preloader_version, preloader_commit)
    on_install(function (package)
        os.cp("include/pl", package:installdir("include"))
    end)
package_end()

-- Dependencies.
if is_android then
    add_requires("preloader-android " .. preloader_version)
    add_requires("fmt 11.2.0", {configs = {header_only = true}})
end

if is_windows then
    add_repositories("levimc-repo " .. (get_config("levimc_repo") or "https://github.com/LiteLDev/xmake-repo.git"))
    add_requires("levilamina 26.60.14", {configs = {target_type = "client"}})
    add_requires("levibuildscript")
    set_toolchains("clang-cl")
end

if has_config("tests") then
    add_requires("gtest", {configs = {main = true}})
end

-- Options.
option("levimc_repo")
    set_default("https://github.com/LiteLDev/xmake-repo.git")
    set_showmenu(true)
    set_description("Set the levimc-repo path or url")
option_end()

option("publish")
    set_showmenu(true)
    set_description("Mark as a published release (omits the git hash from the version)")
option_end()

option("tests")
    set_showmenu(true)
    set_description("Build the GTest suites (any platform except android)")
option_end()

-- levilamina client builds are x64 only.
if is_windows then
    set_defaultarchs("windows|x64")
    set_allowedarchs("windows|x64")
    if not has_config("vs_runtime") then
        set_runtimes("MD")
    end
end

-- Windows: LeviLamina 26.60.14 client mod.
if is_windows then
    target("dynamic-player-heads")
        add_rules("@levibuildscript/linkrule")
        set_kind("shared")
        set_languages("c++20")
        set_symbols("debug")
        add_packages("levilamina")
        add_headerfiles("src/(dph/**.h)", "src-windows/(dph/**.h)")
        add_includedirs("src", "src-windows")
        add_files("src-windows/**.cpp")
        add_defines("NOMINMAX", "UNICODE", "_HAS_CXX23=1")
        set_exceptions("none")
        add_cxflags("/EHa", "/utf-8", "/W4", "/w44265", "/w44289", "/w44296", "/w45263", "/w44738", "/w45204")
        add_cxflags(
            "/EHs",
            "-Wno-microsoft-cast",
            "-Wno-invalid-offsetof",
            "-Wno-c++2b-extensions",
            "-Wno-microsoft-include",
            "-Wno-overloaded-virtual",
            "-Wno-ignored-qualifiers",
            "-Wno-missing-field-initializers",
            "-Wno-potentially-evaluated-expression",
            "-Wno-pragma-system-header-outside-header",
            {tools = {"clang_cl"}}
        )
        on_load(function (target)
            -- Version comes from lip.toml; development builds append the git hash.
            local version = ("\n" .. io.readfile("lip.toml")):match("\nversion%s*=%s*\"([^\"]+)\"") or "0.0.0"
            if not has_config("publish") then
                local hash = try { function () return os.iorun("git rev-parse --short HEAD") end }
                if hash then
                    version = version .. "+" .. hash:gsub("%s", "")
                end
            end
            target:add("rules", "@levibuildscript/modpacker", {modVersion = version})
        end)
end

-- Android: Bedrock 1.26.70 ARM64 (Preloader native mod).
--   xmake f -p android -a arm64-v8a -m release --ndk=$ANDROID_NDK_HOME --ndk_sdkver=26 -y
--   xmake package -y -o dist
if is_android then
    target("dynamic-player-heads-android")
        set_kind("shared")
        set_languages("c++20")
        set_basename("dynamic_player_heads")
        add_packages("preloader-android", "fmt")
        add_headerfiles("src/(dph/**.h)", "src-android/(dph/**.h)")
        add_includedirs("src", "src-android")
        add_files("src-android/**.cpp")

        -- Fail loudly instead of silently dropping flags the toolchain rejects.
        set_policy("check.auto_ignore_flags", false)

        if is_mode("release") then
            set_optimize("faster")
            set_symbols("hidden")
            set_strip("all")
            set_policy("build.optimization.lto", true)
        else
            set_optimize("none")
            set_symbols("debug", "hidden")
        end

        set_runtimes("c++_shared") -- the same libc++ instance as libminecraftpe.so
        add_cxflags("-fPIC", "-ffunction-sections", "-fdata-sections", {force = true})
        add_cxxflags("-fno-rtti", "-fvisibility-inlines-hidden", {force = true})
        add_shflags(
            "-Wl,--gc-sections",
            "-Wl,--icf=safe",
            "-Wl,--hash-style=gnu",
            "-Wl,-z,max-page-size=16384", -- 16 KiB page-size devices
            -- Preloader API symbols are resolved by the loader at load time.
            "-Wl,--unresolved-symbols=ignore-all",
            {force = true}
        )
        add_syslinks("log")

        -- Packages the library and manifest.android.json into .mcmod / .levipack.
        on_package(function (target)
            import("core.base.json")
            import("core.base.option")
            import("utils.archive")

            local manifest = path.join(os.projectdir(), "manifest.android.json")
            local info = json.loadfile(manifest)
            local library = path.filename(target:targetfile())
            assert(info.entry == library, "manifest entry '%s' does not match built library '%s'", tostring(info.entry), library)

            local name = "DynamicPlayerHeads"
            local outdir = path.absolute(option.get("outputdir") or "dist")
            local stage = path.join(target:autogendir(), "package", name)
            os.tryrm(stage)
            os.mkdir(stage)
            os.cp(target:targetfile(), path.join(stage, library))
            os.cp(manifest, path.join(stage, "manifest.json"))

            os.mkdir(outdir)
            local base = name .. "-Android-1.26.70"
            local mcmod = path.join(outdir, base .. ".mcmod")
            local zipfile = path.join(outdir, base .. ".zip") -- the archiver picks the format by extension
            os.tryrm(zipfile)
            os.tryrm(mcmod)
            archive.archive(path.absolute(zipfile), {library, "manifest.json"}, {curdir = stage})
            os.mv(zipfile, mcmod)
            os.cp(mcmod, path.join(outdir, base .. ".levipack"))
            cprint("${color.success}packaged: %s (+ .levipack)", mcmod)
        end)
end

-- Platform-independent core tests: xmake f --tests=y && xmake build && xmake run dph-tests
if has_config("tests") and not is_android then
    target("dph-tests")
        set_kind("binary")
        set_languages("c++20")
        add_packages("gtest")
        add_includedirs("src", "src-test/common")
        add_files("src-test/common/**.cpp")
        add_tests("all")
        if is_windows then
            add_cxflags("/W4", "/permissive-", {tools = {"cl", "clang_cl"}})
        else
            add_cxflags("-Wall", "-Wextra", "-Wpedantic", "-Wconversion")
        end
end

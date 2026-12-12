add_rules("mode.release", "mode.debug")

set_xmakever("2.8.5")

local is_windows = is_plat("windows")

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
    set_description("Build the GTest suites")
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

-- Platform-independent core tests: xmake f --tests=y && xmake build && xmake run dph-tests
if has_config("tests") then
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

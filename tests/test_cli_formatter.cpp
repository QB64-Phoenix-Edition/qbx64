#include "catch2/catch_amalgamated.hpp"
#include "test_utils.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace {

    std::filesystem::path MakeCliWorkDir(const std::string &name) {
        auto &cfg = QBC::Test::GetConfig();
        std::filesystem::path dir = cfg.resultsDir / "cli_formatter" / name;
        std::filesystem::create_directories(dir);
        return dir;
    }

} // namespace

TEST_CASE("cli/quiet_warnings", "[cli]") {
    auto &cfg = QBC::Test::GetConfig();
    std::filesystem::path dir = MakeCliWorkDir("quiet_warnings");
    std::filesystem::path basPath = dir / "warn_prog.bas";
    std::filesystem::path exePath = dir / (cfg.isWindows ? "warn_prog.exe" : "warn_prog");

    REQUIRE(QBC::Test::WriteAllText(basPath,
                                    "$CONSOLE:ONLY\n"
                                    "$PRINT 'progress_note'\n"
                                    "$WARNING 'explicit_warn'\n"
                                    "SUB TakeRef (x AS INTEGER)\n"
                                    "    x = x + 1\n"
                                    "END SUB\n"
                                    "TakeRef 42\n"
                                    "_ECHO \"ok\"\n"
                                    "SYSTEM\n"));

    SECTION("-q suppresses notes and progress while preserving -w and $WARNING diagnostics") {
        auto res = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-w", "-m", basPath.string(), "-o", exePath.string()}, dir);
        INFO(res.output);
        REQUIRE(res.exitCode == 0);
        CHECK(res.output.find("progress_note") == std::string::npos);
        CHECK(res.output.find("compiled:") == std::string::npos);
        CHECK(res.output.find("warning: explicit_warn") != std::string::npos);
        CHECK(res.output.find("warning: literal passed to BYREF parameter 'x'") != std::string::npos);
    }

    SECTION("non-quiet -w emits notes, warnings, and compiled status") {
        auto res = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-w", "-m", basPath.string(), "-o", exePath.string()}, dir);
        INFO(res.output);
        REQUIRE(res.exitCode == 0);
        CHECK(res.output.find("note: progress_note") != std::string::npos);
        CHECK(res.output.find("warning: explicit_warn") != std::string::npos);
        CHECK(res.output.find("warning: literal passed to BYREF parameter 'x'") != std::string::npos);
        CHECK(res.output.find("compiled:") != std::string::npos);
    }
}

TEST_CASE("cli/optimizer_precedence", "[cli]") {
    auto &cfg = QBC::Test::GetConfig();
    std::filesystem::path dir = MakeCliWorkDir("optimizer_precedence");
    std::filesystem::path basPath = dir / "opt.bas";
    REQUIRE(QBC::Test::WriteAllText(basPath, "$CONSOLE:ONLY\n_ECHO \"ok\"\nSYSTEM\n"));

    auto runWithFlags = [&](const std::vector<std::string> &flags, const std::string &outName) {
        std::filesystem::path outPath = dir / outName;
        std::vector<std::string> args = {cfg.qbcPath.string(), "-q", "-m", "-f:ExtraCppFlags=-###"};
        args.insert(args.end(), flags.begin(), flags.end());
        args.push_back(basPath.string());
        args.push_back("-o");
        args.push_back(outPath.string());
        return QBC::Test::RunProcessAndCapture(args, dir);
    };

    SECTION("OptimizeCppProgram=false clears earlier OptimizationLevel=3") {
        auto res = runWithFlags({"-f:OptimizationLevel=3", "-f:OptimizeCppProgram=false"}, cfg.isWindows ? "o1.exe" : "o1");
        INFO(res.output);
        CHECK(res.output.find("\"-O3\"") == std::string::npos);
        CHECK(res.output.find("\"-O2\"") == std::string::npos);
    }

    SECTION("OptimizeCppProgram=true overrides earlier OptimizationLevel=0") {
        auto res = runWithFlags({"-f:OptimizationLevel=0", "-f:OptimizeCppProgram=true"}, cfg.isWindows ? "o2.exe" : "o2");
        INFO(res.output);
        CHECK(res.output.find("\"-O2\"") != std::string::npos);
    }

    SECTION("OptimizationLevel=3 overrides earlier OptimizeCppProgram=true") {
        auto res = runWithFlags({"-f:OptimizeCppProgram=true", "-f:OptimizationLevel=3"}, cfg.isWindows ? "o3.exe" : "o3");
        INFO(res.output);
        CHECK(res.output.find("\"-O3\"") != std::string::npos);
    }

    SECTION("OptimizationLevel=none clears earlier OptimizationLevel=3") {
        auto res = runWithFlags({"-f:OptimizationLevel=3", "-f:OptimizationLevel=none"}, cfg.isWindows ? "o4.exe" : "o4");
        INFO(res.output);
        CHECK(res.output.find("\"-O3\"") == std::string::npos);
        CHECK(res.output.find("\"-O2\"") == std::string::npos);
    }
}

TEST_CASE("cli/flag_splitting_and_validation", "[cli]") {
    auto &cfg = QBC::Test::GetConfig();
    std::filesystem::path dir = MakeCliWorkDir("flag_splitting");
    std::filesystem::path incDir = dir / "dir with space";
    std::filesystem::create_directories(incDir);
    REQUIRE(QBC::Test::WriteAllText(incDir / "hdr.h", "#define QBC_SPLIT_VAL 42\n"));

    std::filesystem::path cPath = dir / "helper.c";
    std::filesystem::path objPath = dir / "helper.o";
    REQUIRE(QBC::Test::WriteAllText(cPath, "#include \"hdr.h\"\nint check_fn(void) { return QBC_SPLIT_VAL + QBC_EXTRA_DEFINE; }\n"));

    std::filesystem::path basPath = dir / "simple.bas";
    REQUIRE(QBC::Test::WriteAllText(basPath, "_ECHO \"ok\"\nSYSTEM\n"));

    SECTION("ExtraCppFlags handles multiple flags and quoted paths with spaces") {
        std::string extra = "-I\"" + incDir.string() + "\" -DQBC_EXTRA_DEFINE=1";
        auto res = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-c", "-m", "-f:ExtraCppFlags=" + extra, cPath.string(), "-o", objPath.string()}, dir);
        INFO(res.output);
        REQUIRE(res.exitCode == 0);
        REQUIRE(std::filesystem::exists(objPath));
    }

    SECTION("Malformed empty ExtraCppFlags= warns cleanly and unterminated quote errors") {
        auto emptyRes = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", "-f:ExtraCppFlags=", "-k", basPath.string()}, dir);
        INFO(emptyRes.output);
        CHECK(emptyRes.exitCode == 0);
        CHECK(emptyRes.output.find("warning: malformed compiler setting '-f:ExtraCppFlags=' ignored") != std::string::npos);

        auto unclosedRes = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", "-f:ExtraCppFlags=\"unclosed", "-k", basPath.string()}, dir);
        INFO(unclosedRes.output);
        CHECK(unclosedRes.exitCode != 0);
        CHECK(unclosedRes.output.find("error: unterminated quote in -f:ExtraCppFlags") != std::string::npos);
    }

    SECTION("Invalid layout flag values fail cleanly") {
        const std::vector<std::pair<std::string, std::string>> badFlags = {
            {"-f:AutoIndent=maybe", "invalid value for -f:AutoIndent"},
            {"-f:IndentSubs=maybe", "invalid value for -f:IndentSubs"},
            {"-f:AutoLayout=maybe", "invalid value for -f:AutoLayout"},
            {"-f:KeywordCapitals=maybe", "invalid value for -f:KeywordCapitals"},
            {"-f:KeywordLowercase=maybe", "invalid value for -f:KeywordLowercase"},
            {"-f:AutoIndentSize=-1", "invalid value for -f:AutoIndentSize"},
            {"-f:AutoIndentSize=17", "invalid value for -f:AutoIndentSize"},
            {"-f:AutoIndentSize=abc", "invalid value for -f:AutoIndentSize"},
            {"-f:MainModule=maybe", "invalid value for -f:MainModule"},
            {"-f:AbsoluteDebugPaths=maybe", "invalid value for -f:AbsoluteDebugPaths"},
            {"-f:KeepCpp=maybe", "invalid value for -f:KeepCpp"},
            {"-f:OptimizationLevel=4", "invalid value for -f:OptimizationLevel"},
        };

        for (const auto &[flag, errSub] : badFlags) {
            auto res = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", flag, "-k", basPath.string()}, dir);
            INFO("Flag: " << flag << "\nOutput: " << res.output);
            CHECK(res.exitCode != 0);
            CHECK(res.output.find(errSub) != std::string::npos);
        }
    }

    SECTION("Redirected stderr and NO_COLOR emit no ANSI escape codes") {
        auto pipeRes = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-k", (dir / "missing_file.bas").string()}, dir);
        CHECK(pipeRes.exitCode != 0);
        CHECK(pipeRes.output.find("\x1b[") == std::string::npos);

        auto noColRes = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-k", (dir / "missing_file.bas").string()}, dir, {{"NO_COLOR", "1"}});
        CHECK(noColRes.exitCode != 0);
        CHECK(noColRes.output.find("\x1b[") == std::string::npos);
    }
}

TEST_CASE("cli/absolute_debug_paths_and_main_module_auto", "[cli]") {
    auto &cfg = QBC::Test::GetConfig();
    std::filesystem::path dir = MakeCliWorkDir("debug_paths");
    std::filesystem::path srcSub = dir / "sub";
    std::filesystem::path outSub = dir / "out";
    std::filesystem::create_directories(srcSub);
    std::filesystem::create_directories(outSub);

    std::filesystem::path incPath = dir / "helper.bi";
    std::filesystem::path mainPath = srcSub / "prog.bas";
    std::filesystem::path libPath = dir / "modonly.bas";
    REQUIRE(QBC::Test::WriteAllText(incPath, "DIM x AS INTEGER\nx = 1\n"));
    REQUIRE(QBC::Test::WriteAllText(mainPath, "$CONSOLE:ONLY\n$INCLUDE:'../helper.bi'\n_ECHO \"ok\"\nSYSTEM\n"));
    REQUIRE(QBC::Test::WriteAllText(libPath, "SUB HelperSub\n_ECHO \"helper\"\nEND SUB\n"));

    std::filesystem::path cppPath = outSub / "prog.bas.cpp";

    SECTION("Default AbsoluteDebugPaths=false emits #line paths relative to main source file") {
        std::filesystem::path exePath = outSub / (cfg.isWindows ? "prog.exe" : "prog");
        auto res = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-z", "-q", "-m", mainPath.string(), "-o", exePath.string()}, dir);
        INFO(res.output);
        REQUIRE(res.exitCode == 0);
        std::string cppText = QBC::Test::ReadAllText(cppPath);
        CHECK(cppText.find("#line 3 \"prog.bas\"") != std::string::npos);
        CHECK(cppText.find("#line 2 \"../helper.bi\"") != std::string::npos);
    }

    SECTION("AbsoluteDebugPaths=true emits canonical absolute #line paths") {
        std::filesystem::path exePath = outSub / (cfg.isWindows ? "prog_abs.exe" : "prog_abs");
        auto res = QBC::Test::RunProcessAndCapture(
            {cfg.qbcPath.string(), "-z", "-q", "-m", "-f:AbsoluteDebugPaths=true", mainPath.string(), "-o", exePath.string()}, dir);
        INFO(res.output);
        REQUIRE(res.exitCode == 0);
        std::string cppText = QBC::Test::ReadAllText(cppPath);
        std::string absMainFwd = std::filesystem::weakly_canonical(mainPath).generic_string();
        std::string absIncFwd = std::filesystem::weakly_canonical(incPath).generic_string();
        CHECK(cppText.find("\"" + absMainFwd + "\"") != std::string::npos);
        CHECK(cppText.find("\"" + absIncFwd + "\"") != std::string::npos);
    }

    SECTION("MainModule=auto restores auto-detection after MainModule=true") {
        std::filesystem::path libObj = outSub / "mod.o";
        auto res = QBC::Test::RunProcessAndCapture(
            {cfg.qbcPath.string(), "-c", "-z", "-q", "-m", "-f:MainModule=true", "-f:MainModule=auto", libPath.string(), "-o", libObj.string()}, dir);
        INFO(res.output);
        REQUIRE(res.exitCode == 0);
        std::string cppText = QBC::Test::ReadAllText(outSub / "modonly.bas.cpp");
        CHECK(cppText.find("void qbx_main()") == std::string::npos);
    }
}

TEST_CASE("cli/keep_cpp_and_z", "[cli]") {
    auto &cfg = QBC::Test::GetConfig();
    std::filesystem::path dir = MakeCliWorkDir("keep_cpp_and_z");
    std::filesystem::path basPath = dir / "sample.bas";
    std::filesystem::path cppPath = dir / "sample.bas.cpp";
    std::filesystem::path exePath = dir / (cfg.isWindows ? "sample.exe" : "sample");
    std::filesystem::path objPath = dir / "sample.o";
    REQUIRE(QBC::Test::WriteAllText(basPath, "$CONSOLE:ONLY\n_ECHO \"ok\"\nSYSTEM\n"));

    auto cleanupOutputs = [&]() {
        std::error_code ec;
        std::filesystem::remove(cppPath, ec);
        std::filesystem::remove(exePath, ec);
        std::filesystem::remove(objPath, ec);
    };

    SECTION("Default KeepCpp=false removes generated C++ in -x and -c modes") {
        cleanupOutputs();
        auto exeRes = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", basPath.string(), "-o", exePath.string()}, dir);
        INFO(exeRes.output);
        REQUIRE(exeRes.exitCode == 0);
        CHECK(std::filesystem::exists(exePath));
        CHECK(!std::filesystem::exists(cppPath));

        cleanupOutputs();
        auto objRes = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-c", "-q", "-m", basPath.string(), "-o", objPath.string()}, dir);
        INFO(objRes.output);
        REQUIRE(objRes.exitCode == 0);
        CHECK(std::filesystem::exists(objPath));
        CHECK(!std::filesystem::exists(cppPath));
    }

    SECTION("-f:KeepCpp=true preserves generated C++ and -f:KeepCpp=false overrides earlier true") {
        cleanupOutputs();
        auto keepRes = QBC::Test::RunProcessAndCapture(
            {cfg.qbcPath.string(), "-q", "-m", "-f:KeepCpp=true", basPath.string(), "-o", exePath.string()}, dir);
        INFO(keepRes.output);
        REQUIRE(keepRes.exitCode == 0);
        CHECK(std::filesystem::exists(exePath));
        CHECK(std::filesystem::exists(cppPath));

        cleanupOutputs();
        auto objKeepRes = QBC::Test::RunProcessAndCapture(
            {cfg.qbcPath.string(), "-c", "-q", "-m", "-f:KeepCpp=true", basPath.string(), "-o", objPath.string()}, dir);
        INFO(objKeepRes.output);
        REQUIRE(objKeepRes.exitCode == 0);
        CHECK(std::filesystem::exists(objPath));
        CHECK(std::filesystem::exists(cppPath));

        cleanupOutputs();
        auto overrideRes = QBC::Test::RunProcessAndCapture(
            {cfg.qbcPath.string(), "-q", "-m", "-f:KeepCpp=true", "-f:KeepCpp=false", basPath.string(), "-o", exePath.string()}, dir);
        INFO(overrideRes.output);
        REQUIRE(overrideRes.exitCode == 0);
        CHECK(std::filesystem::exists(exePath));
        CHECK(!std::filesystem::exists(cppPath));
    }

    SECTION("-z with explicit -f:KeepCpp=false warns and still preserves generated C++") {
        cleanupOutputs();
        auto zRes = QBC::Test::RunProcessAndCapture(
            {cfg.qbcPath.string(), "-z", "-q", "-m", "-f:KeepCpp=false", basPath.string(), "-o", exePath.string()}, dir);
        INFO(zRes.output);
        REQUIRE(zRes.exitCode == 0);
        CHECK(zRes.output.find("warning: '-f:KeepCpp=false' ignored with '-z' (C++ generation mode)") != std::string::npos);
        CHECK(std::filesystem::exists(cppPath));
        CHECK(!std::filesystem::exists(exePath));
    }

    SECTION("Removed legacy flags -z0 and -z1 emit unknown option warnings") {
        auto z0Res = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-z0", "-k", "-q", "-m", basPath.string()}, dir);
        CHECK(z0Res.output.find("warning: unknown option '-z0' ignored") != std::string::npos);

        auto z1Res = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-z1", "-k", "-q", "-m", basPath.string()}, dir);
        CHECK(z1Res.output.find("warning: unknown option '-z1' ignored") != std::string::npos);
    }
}

TEST_CASE("formatter/options_and_idempotency", "[formatter]") {
    auto &cfg = QBC::Test::GetConfig();
    std::filesystem::path dir = MakeCliWorkDir("fmt");
    std::filesystem::path inPath = dir / "raw.bas";
    std::filesystem::path outPath = dir / "formatted.bas";
    std::filesystem::path outPath2 = dir / "formatted2.bas";

    const std::string rawSource =
        "'$COLOR:32\n"
        "$includeonce\n"
        "$If WIN Then\n"
        "type Foo\n"
        "nextVal as long\n"
        "end type\n"
        "$End If\n"
        "\n"
        "$FORMAT:OFF\n"
        "   keep_raw = 1+2  ' untouched\n"
        "$FORMAT:ON\n"
        "\n"
        "sub Demo(x as integer,y as long)\n"
        "? \"val=\";x\n"
        "if x>0 then\n"
        "_printstring (10,20),\"hi\"+str$(x) 'note\n"
        "else if x=0 then _echo \"zero\"\n"
        "end if\n"
        "for i=1 to 2\n"
        "for j=1 to 2\n"
        "a = -x + obj.next - (y * -2)\n"
        "next j, i\n"
        "end sub\n";
    REQUIRE(QBC::Test::WriteAllText(inPath, rawSource));

    auto runFmt = [&](const std::vector<std::string> &flags) -> std::string {
        std::vector<std::string> args1 = {cfg.qbcPath.string(), "-y", "-q", "-m"};
        args1.insert(args1.end(), flags.begin(), flags.end());
        args1.push_back(inPath.string());
        args1.push_back("-o");
        args1.push_back(outPath.string());
        auto r1 = QBC::Test::RunProcessAndCapture(args1, dir);
        INFO(r1.output);
        REQUIRE(r1.exitCode == 0);
        std::string first = QBC::Test::NormalizeLineEndings(QBC::Test::ReadAllText(outPath));

        std::vector<std::string> args2 = {cfg.qbcPath.string(), "-y", "-q", "-m"};
        args2.insert(args2.end(), flags.begin(), flags.end());
        args2.push_back(outPath.string());
        args2.push_back("-o");
        args2.push_back(outPath2.string());
        auto r2 = QBC::Test::RunProcessAndCapture(args2, dir);
        INFO(r2.output);
        REQUIRE(r2.exitCode == 0);
        std::string second = QBC::Test::NormalizeLineEndings(QBC::Test::ReadAllText(outPath2));

        CHECK(first == second);
        return first;
    };

    SECTION("Default formatting: capitals, indentSubs=true, indentSize=4, autoLayout=true") {
        std::string formatted = runFmt({});
        CHECK(formatted.find("$INCLUDEONCE\n") != std::string::npos);
        CHECK(formatted.find("    TYPE Foo\n        nextVal AS LONG\n    END TYPE\n") != std::string::npos);
        CHECK(formatted.find("   keep_raw = 1+2  ' untouched\n") != std::string::npos);
        CHECK(formatted.find("SUB Demo (x AS INTEGER, y AS LONG)\n") != std::string::npos);
        CHECK(formatted.find("    PRINT \"val=\"; x\n") != std::string::npos);
        CHECK(formatted.find("        _PRINTSTRING (10, 20), \"hi\" + STR$(x) 'note\n") != std::string::npos);
        CHECK(formatted.find("    ELSE IF x = 0 THEN _ECHO \"zero\"\n") != std::string::npos);
        CHECK(formatted.find("            a = -x + obj.next - (y * -2)\n") != std::string::npos);
        CHECK(formatted.find("    NEXT j, i\n") != std::string::npos);
    }

    SECTION("CamelCase via equal keyword flags + IndentSubs=false + AutoIndentSize=2") {
        std::string formatted = runFmt({"-f:IndentSubs=false", "-f:KeywordCapitals=false", "-f:KeywordLowercase=false", "-f:AutoIndentSize=2"});
        CHECK(formatted.find("$IncludeOnce\n") != std::string::npos);
        CHECK(formatted.find("Sub Demo (x As Integer, y As Long)\nPrint \"val=\"; x\nIf x > 0 Then\n  _PrintString (10, 20), \"hi\" + Str$(x) 'note\n") !=
              std::string::npos);

        std::string sameTrue = runFmt({"-f:KeywordCapitals=true", "-f:KeywordLowercase=true"});
        CHECK(sameTrue.find("$IncludeOnce\n") != std::string::npos);
        CHECK(sameTrue.find("Sub Demo (x As Integer, y As Long)\n") != std::string::npos);
    }

    SECTION("Single KeywordLowercase=true switches to lowercase") {
        std::string formatted = runFmt({"-f:KeywordLowercase=true"});
        CHECK(formatted.find("$includeonce\n") != std::string::npos);
        CHECK(formatted.find("sub Demo (x as integer, y as long)\n") != std::string::npos);
    }

    SECTION("AutoIndent=false ignores IndentSubs and AutoIndentSize") {
        std::string formatted = runFmt({"-f:AutoIndent=false", "-f:IndentSubs=false", "-f:AutoIndentSize=8"});
        CHECK(formatted.find("\nIF x > 0 THEN\n_PRINTSTRING (10, 20), \"hi\" + STR$(x) 'note\n") != std::string::npos);
    }

    SECTION("AutoLayout=false preserves ? shorthand and operator spacing") {
        std::string formatted = runFmt({"-f:AutoLayout=false"});
        CHECK(formatted.find("    ? \"val=\";x\n") != std::string::npos);
        CHECK(formatted.find("        _PRINTSTRING (10,20),\"hi\"+STR$(x) 'note\n") != std::string::npos);
    }

    SECTION("Repository inc/*.bi headers format cleanly and idempotently") {
        for (const auto &entry : std::filesystem::directory_iterator(cfg.rootDir / "inc")) {
            if (!entry.is_regular_file() || entry.path().extension() != ".bi") {
                continue;
            }
            auto r1 = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-y", "-q", "-m", entry.path().string(), "-o", outPath.string()}, dir);
            auto r2 = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-y", "-q", "-m", outPath.string(), "-o", outPath2.string()}, dir);
            INFO(entry.path().filename().string() << ": " << r1.output);
            REQUIRE(r1.exitCode == 0);
            REQUIRE(r2.exitCode == 0);
            CHECK(QBC::Test::NormalizeLineEndings(QBC::Test::ReadAllText(outPath)) == QBC::Test::NormalizeLineEndings(QBC::Test::ReadAllText(outPath2)));
        }
    }
}

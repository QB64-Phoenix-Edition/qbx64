#include "catch2/catch_amalgamated.hpp"
#include "test_utils.hpp"

#include <algorithm>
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

    REQUIRE(QBC::Test::WriteAllText(basPath, "$CONSOLE:ONLY\n"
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

TEST_CASE("cli/sub_name_as_label_warning", "[cli]") {
    const auto &cfg = QBC::Test::GetConfig();
    const auto dir = cfg.compileTestsDir / "procedures";
    const std::string source = "sub_name_as_label.bas";

    SECTION("Warnings use the normal -w switch") {
        const auto result = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", "-k", source}, dir);
        INFO(result.output);
        REQUIRE(result.exitCode == 0);
        CHECK(result.output.empty());
    }

    SECTION("A label matching a SUB callable without arguments suggests CALL") {
        const auto result = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", "-k", "-w", source}, dir);
        INFO(result.output);
        REQUIRE(result.exitCode == 0);
        CHECK(QBC::Test::NormalizeLineEndings(result.output) ==
              "sub_name_as_label.bas:7:1: warning: Label 'mainlabel' matches a SUB callable without arguments (use 'CALL mainlabel' to invoke it)\n"
              "sub_name_as_label.bas:14:5: warning: Label 'LocalLabel' matches a SUB callable without arguments (use 'CALL LocalLabel' to invoke it)\n"
              "sub_name_as_label.bas:15:5: warning: Label 'OptionalTask' matches a SUB callable without arguments (use 'CALL OptionalTask' to invoke it)");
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
        auto res =
            QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-c", "-m", "-f:ExtraCppFlags=" + extra, cPath.string(), "-o", objPath.string()}, dir);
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
        auto keepRes = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", "-f:KeepCpp=true", basPath.string(), "-o", exePath.string()}, dir);
        INFO(keepRes.output);
        REQUIRE(keepRes.exitCode == 0);
        CHECK(std::filesystem::exists(exePath));
        CHECK(std::filesystem::exists(cppPath));

        cleanupOutputs();
        auto objKeepRes =
            QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-c", "-q", "-m", "-f:KeepCpp=true", basPath.string(), "-o", objPath.string()}, dir);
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
        auto zRes =
            QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-z", "-q", "-m", "-f:KeepCpp=false", basPath.string(), "-o", exePath.string()}, dir);
        INFO(zRes.output);
        REQUIRE(zRes.exitCode == 0);
        CHECK(zRes.output.find("warning: '-f:KeepCpp=false' ignored with '-z' (C++ generation mode)") != std::string::npos);
        CHECK(std::filesystem::exists(cppPath));
        CHECK(!std::filesystem::exists(exePath));
    }

    SECTION("An unset resize mode reads as zero and only explicit OFF emits a resize setting") {
        const std::string source = "$CONSOLE:ONLY\n"
                                   "$IF _RESIZE_MODE_ <> 0 OR _RESIZE_ <> FALSE THEN\n"
                                   "    $ERROR Expected resize to be off\n"
                                   "$END IF\n"
                                   "SYSTEM\n";
        const auto generate = [&](const std::string &program) {
            cleanupOutputs();
            REQUIRE(QBC::Test::WriteAllText(basPath, program));
            auto res = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-z", "-q", "-m", basPath.string(), "-o", exePath.string()}, dir);
            INFO(res.output);
            REQUIRE(res.exitCode == 0);
            return QBC::Test::ReadAllText(cppPath);
        };
        CHECK(generate(source).find("QBX::Graphics::SetResizeMode(") == std::string::npos);
        CHECK(generate("$RESIZE:OFF\n" + source).find("QBX::Graphics::SetResizeMode(0);") != std::string::npos);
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

    const std::string rawSource = "'$COLOR:32\n"
                                  "$includeonce\n"
                                  "$If WIN Then\n"
                                  "type Foo\n"
                                  "nextVal as long\n"
                                  "end type\n"
                                  "$End If\n"
                                  "\n"
                                  "_aligned type AlignedHeader\n"
                                  "tag as long\n"
                                  "end type\n"
                                  "_packed type PackedHeader\n"
                                  "tag as long\n"
                                  "end type\n"
                                  "type PostfixHeader _packed\n"
                                  "tag as long\n"
                                  "end type\n"
                                  "\n"
                                  "' $FORMAT:OFF\n"
                                  "   keep_raw = 1+2  ' untouched\n"
                                  "REM $FORMAT:ON\n"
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
                                  "a=&100010+&100010&+&O100010\n"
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
        CHECK(formatted.find("_ALIGNED TYPE AlignedHeader\n    tag AS LONG\nEND TYPE\n") != std::string::npos);
        CHECK(formatted.find("_PACKED TYPE PackedHeader\n    tag AS LONG\nEND TYPE\n") != std::string::npos);
        CHECK(formatted.find("TYPE PostfixHeader _PACKED\n    tag AS LONG\nEND TYPE\n") != std::string::npos);
        CHECK(formatted.find("   keep_raw = 1+2  ' untouched\n") != std::string::npos);
        CHECK(formatted.find("SUB Demo (x AS INTEGER, y AS LONG)\n") != std::string::npos);
        CHECK(formatted.find("    PRINT \"val=\"; x\n") != std::string::npos);
        CHECK(formatted.find("        _PRINTSTRING (10, 20), \"hi\" + STR$(x) 'note\n") != std::string::npos);
        CHECK(formatted.find("    ELSE IF x = 0 THEN _ECHO \"zero\"\n") != std::string::npos);
        CHECK(formatted.find("            a = -x + obj.next - (y * -2)\n") != std::string::npos);
        CHECK(formatted.find("            a = &100010 + &100010& + &O100010\n") != std::string::npos);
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

TEST_CASE("formatter/opengl_constants_extensions_and_user_identifiers", "[formatter]") {
    auto &cfg = QBC::Test::GetConfig();
    std::filesystem::path dir = MakeCliWorkDir("fmt_gl_const_ident");
    std::filesystem::path inPath = dir / "raw_gl.bas";
    std::filesystem::path outPath = dir / "fmt_gl.bas";
    std::filesystem::path outPath2 = dir / "fmt_gl2.bas";

    const std::string rawSource = "$let myFlag = 1\n"
                                  "$if defined(MYFLAG) and not undefined(win) and 64bit and version >= 4.7.0 and true and not _arrays_dynamic_ then\n"
                                  "$end if\n"
                                  "\n"
                                  "' $FORMAT:OFF\n"
                                  "DIM ignoredIdent AS INTEGER\n"
                                  "REM $FORMAT:ON\n"
                                  "dim IgnoredIdent as integer\n"
                                  "\n"
                                  "const AliceBlue~& = 4293982463\n"
                                  "type RectBox\n"
                                  "leftX as integer\n"
                                  "end type\n"
                                  "_enum PaletteEnum\n"
                                  "ColorRed = 1\n"
                                  "end _enum\n"
                                  "\n"
                                  "dim fooBAR as long\n"
                                  "foobar = _true\n"
                                  "FOOBAR = _false + _gl_one - 1 + _e - 1\n"
                                  "dim piVal#: piVal# = _pi + _pi(2)\n"
                                  "dim eVal##: eVal## = _e##\n"
                                  "dim bMax%%: bMax%% = _byte_max%%\n"
                                  "dim keyEsc%: keyEsc% = _key_esc\n"
                                  "dim errOk%: errOk% = _err_none\n"
                                  "dim ascSp%: ascSp% = _asc_space\n"
                                  "dim box as RectBox\n"
                                  "box.LEFTX = paletteenum.colorred\n"
                                  "declare sub myProc(n as long)\n"
                                  "fooStr$ = \"foobar aliceBlue\"\n"
                                  "FooStr% = 7\n"
                                  "def fnCalc(v as long) = _cast(_byte, _iif(v > 0, _shl(v, 1), v _shl -1))\n"
                                  "_echo aliceblue~&; fooStr$; FooStr%; FNCALC(2); MYPROC(1)\n"
                                  "BackLabel:\n"
                                  "if fooBAR then goto BACKLABEL\n"
                                  "if _false then goto ForwardLabel\n"
                                  "forwardlabel:\n"
                                  "\n"
                                  "sub myProc(n as long)\n"
                                  "_glrender _behind\n"
                                  "end sub\n"
                                  "\n"
                                  "sub _gl\n"
                                  "dim glErr&: glErr& = _glgeterror\n"
                                  "dim glVer$: glVer$ = _glgetstring$(_gl_vendor)\n"
                                  "dim qPtr~%&: qPtr~%& = _glunewquadric\n"
                                  "dim projOk&: projOk& = _gluproject(0, 0, 0, 0, 0, 0, 0, 0, 0)\n"
                                  "_glenable _gl_depth_test\n"
                                  "_gluperspective 45, 1.33, 0.1, 100\n"
                                  "_glbegin _gl_triangles\n"
                                  "_glvertex3f 0, 1, 0\n"
                                  "_glend\n"
                                  "_gludeletequadric qPtr~%&\n"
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

    SECTION("CamelCase (ProperCase) formats OpenGL/GLU, _PI, constants uppercase, and first-seen identifiers") {
        std::string out = runFmt({"-f:KeywordCapitals=false", "-f:KeywordLowercase=false"});
        CHECK(out.find("$If Defined(myFlag) And Not Undefined(WIN) And 64BIT And VERSION >= 4.7.0 And TRUE And Not _ARRAYS_DYNAMIC_ Then\n") !=
              std::string::npos);
        CHECK(out.find("Dim IgnoredIdent As Integer\n") != std::string::npos);
        CHECK(out.find("fooBAR = _TRUE\n") != std::string::npos);
        CHECK(out.find("FOOBAR = ") == std::string::npos);
        CHECK(out.find("fooBAR = _FALSE + _GL_ONE - 1 + _E - 1\n") != std::string::npos);
        CHECK(out.find("piVal# = _Pi + _Pi(2)\n") != std::string::npos);
        CHECK(out.find("eVal## = _E##\n") != std::string::npos);
        CHECK(out.find("bMax%% = _BYTE_MAX%%\n") != std::string::npos);
        CHECK(out.find("keyEsc% = _KEY_ESC\n") != std::string::npos);
        CHECK(out.find("errOk% = _ERR_NONE\n") != std::string::npos);
        CHECK(out.find("ascSp% = _ASC_SPACE\n") != std::string::npos);
        CHECK(out.find("box.leftX = PaletteEnum.ColorRed\n") != std::string::npos);
        CHECK(out.find("_Cast(_Byte, _IIF(v > 0, _ShL(v, 1), v _ShL -1))\n") != std::string::npos);
        CHECK(out.find("_Echo AliceBlue~&; fooStr$; FooStr%; fnCalc(2); myProc(1)\n") != std::string::npos);
        CHECK(out.find("If fooBAR Then GoTo BackLabel\n") != std::string::npos);
        CHECK(out.find("If _FALSE Then GoTo ForwardLabel\n") != std::string::npos);
        CHECK(out.find("ForwardLabel:\n") != std::string::npos);
        CHECK(out.find("Sub myProc (n As Long)\n") != std::string::npos);
        CHECK(out.find("_GLRender _Behind\n") != std::string::npos);
        CHECK(out.find("Sub _GL\n") != std::string::npos);
        CHECK(out.find("    Dim glErr&: glErr& = _glGetError\n") != std::string::npos);
        CHECK(out.find("    Dim glVer$: glVer$ = _glGetString$(_GL_VENDOR)\n") != std::string::npos);
        CHECK(out.find("    Dim qPtr~%&: qPtr~%& = _gluNewQuadric\n") != std::string::npos);
        CHECK(out.find("    Dim projOk&: projOk& = _gluProject(0, 0, 0, 0, 0, 0, 0, 0, 0)\n") != std::string::npos);
        CHECK(out.find("    _glEnable _GL_DEPTH_TEST\n") != std::string::npos);
        CHECK(out.find("    _gluPerspective 45, 1.33, 0.1, 100\n") != std::string::npos);
        CHECK(out.find("    _glBegin _GL_TRIANGLES\n") != std::string::npos);
        CHECK(out.find("    _glVertex3f 0, 1, 0\n") != std::string::npos);
        CHECK(out.find("    _glEnd\n") != std::string::npos);
        CHECK(out.find("    _gluDeleteQuadric qPtr~%&\n") != std::string::npos);
    }

    SECTION("Lowercase formats keywords/OpenGL lowercase while constants remain UPPERCASE and SUB _gl lowercases") {
        std::string out = runFmt({"-f:KeywordLowercase=true"});
        CHECK(out.find("$if defined(myFlag) and not undefined(WIN) and 64BIT and VERSION >= 4.7.0 and TRUE and not _ARRAYS_DYNAMIC_ then\n") !=
              std::string::npos);
        CHECK(out.find("piVal# = _pi + _pi(2)\n") != std::string::npos);
        CHECK(out.find("fooBAR = _TRUE\n") != std::string::npos);
        CHECK(out.find("eVal## = _E##\n") != std::string::npos);
        CHECK(out.find("sub _gl\n") != std::string::npos);
        CHECK(out.find("    glErr& = _glgeterror\n") == std::string::npos);
        CHECK(out.find("    dim glErr&: glErr& = _glgeterror\n") != std::string::npos);
        CHECK(out.find("    dim glVer$: glVer$ = _glgetstring$(_GL_VENDOR)\n") != std::string::npos);
        CHECK(out.find("    dim qPtr~%&: qPtr~%& = _glunewquadric\n") != std::string::npos);
        CHECK(out.find("    _glbegin _GL_TRIANGLES\n") != std::string::npos);
        CHECK(out.find("    _gluperspective 45, 1.33, 0.1, 100\n") != std::string::npos);
    }

    SECTION("Uppercase formats keywords, OpenGL, SUB _GL, and constants UPPERCASE while preserving first-seen user identifiers") {
        std::string out = runFmt({});
        CHECK(out.find("$IF DEFINED(myFlag) AND NOT UNDEFINED(WIN) AND 64BIT AND VERSION >= 4.7.0 AND TRUE AND NOT _ARRAYS_DYNAMIC_ THEN\n") !=
              std::string::npos);
        CHECK(out.find("piVal# = _PI + _PI(2)\n") != std::string::npos);
        CHECK(out.find("fooBAR = _TRUE\n") != std::string::npos);
        CHECK(out.find("SUB _GL\n") != std::string::npos);
        CHECK(out.find("    DIM glVer$: glVer$ = _GLGETSTRING$(_GL_VENDOR)\n") != std::string::npos);
        CHECK(out.find("    DIM qPtr~%&: qPtr~%& = _GLUNEWQUADRIC\n") != std::string::npos);
        CHECK(out.find("    _GLBEGIN _GL_TRIANGLES\n") != std::string::npos);
        CHECK(out.find("    _GLUPERSPECTIVE 45, 1.33, 0.1, 100\n") != std::string::npos);
    }

    SECTION("Metacommand casing covers $PRINT, $ALIGN, and $WARNING") {
        std::filesystem::path dir = MakeCliWorkDir("meta_classify");
        std::filesystem::path basPath = dir / "meta.bas";
        std::filesystem::path outLowerPath = dir / "meta_lower.bas";
        std::filesystem::path outUpperPath = dir / "meta_upper.bas";
        REQUIRE(QBC::Test::WriteAllText(basPath, "$print 'hi'\n"
                                                 "$align:off\n"
                                                 "$warning 'careful'\n"
                                                 "$CONSOLE:ONLY\n"
                                                 "SYSTEM\n"));
        auto resLower =
            QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-y", "-f:KeywordLowercase=true", basPath.string(), "-o", outLowerPath.string()}, dir);
        INFO(resLower.output);
        REQUIRE(resLower.exitCode == 0);
        std::string outLower = QBC::Test::ReadAllText(outLowerPath);
        CHECK(outLower.find("$print 'hi'\n") != std::string::npos);
        CHECK(outLower.find("$align:off\n") != std::string::npos);
        CHECK(outLower.find("$warning 'careful'\n") != std::string::npos);

        auto resUpper = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-y", basPath.string(), "-o", outUpperPath.string()}, dir);
        INFO(resUpper.output);
        REQUIRE(resUpper.exitCode == 0);
        std::string outUpper = QBC::Test::ReadAllText(outUpperPath);
        CHECK(outUpper.find("$PRINT 'hi'\n") != std::string::npos);
        CHECK(outUpper.find("$ALIGN:off\n") != std::string::npos);
        CHECK(outUpper.find("$WARNING 'careful'\n") != std::string::npos);
    }
}

TEST_CASE("formatter/format_toggle_requires_comment", "[formatter]") {
    auto &cfg = QBC::Test::GetConfig();
    std::filesystem::path dir = MakeCliWorkDir("fmt_format_comment");
    std::filesystem::path inPath = dir / "raw.bas";
    std::filesystem::path outPath = dir / "formatted.bas";

    const std::string rawSource = "$FORMAT:OFF\n"
                                  "print 1+2\n"
                                  "$FORMAT:ON\n";
    REQUIRE(QBC::Test::WriteAllText(inPath, rawSource));

    auto result = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-y", "-q", "-m", inPath.string(), "-o", outPath.string()}, dir);
    INFO(result.output);
    REQUIRE(result.exitCode == 0);

    const std::string formatted = QBC::Test::NormalizeLineEndings(QBC::Test::ReadAllText(outPath));
    CHECK(formatted.find("PRINT 1 + 2\n") != std::string::npos);
}

TEST_CASE("formatter/spaced_relational_operators", "[formatter]") {
    const auto &cfg = QBC::Test::GetConfig();
    const auto fixtures = cfg.compileTestsDir / "preprocessor";
    const auto dir = MakeCliWorkDir("spaced_relational_operators");
    const auto source = fixtures / "spaced_relational_operators.bas";
    const auto formatted = dir / "formatted.bas";
    const auto formattedAgain = dir / "formatted_again.bas";
    const auto exe = dir / (cfg.isWindows ? "formatted.exe" : "formatted");

    SECTION("Canonicalize comparisons while preserving DATA, strings and comments") {
        const auto result = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", "-y", source.string(), "-o", formatted.string()}, dir);
        INFO(result.output);
        REQUIRE(result.exitCode == 0);
        const auto text = QBC::Test::NormalizeLineEndings(QBC::Test::ReadAllText(formatted));
        CHECK(text.find("$LET DISTINCT = 'a < = b' <> 'a <= b'") != std::string::npos);
        CHECK(text.find("CASE IS >= 1") != std::string::npos);
        CHECK(text.find("DATA < \t=, _\n    ><, \"a < = b\": IF a <= 3") != std::string::npos);
        CHECK(text.find("DATA value _ ' underscore belongs to the DATA item\nIF a >= 1 THEN READ rawUnderscore$") != std::string::npos);
        CHECK(text.find("' < = and = >") != std::string::npos);
        CHECK(text.find("REM Keep < = and = > in this comment") != std::string::npos);

        const auto again = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", "-y", formatted.string(), "-o", formattedAgain.string()}, dir);
        INFO(again.output);
        REQUIRE(again.exitCode == 0);
        CHECK(QBC::Test::NormalizeLineEndings(QBC::Test::ReadAllText(formattedAgain)) == text);

        const auto compile = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", "-x", formatted.string(), "-o", exe.string()}, dir);
        INFO(compile.output);
        REQUIRE(compile.exitCode == 0);
        const auto run = QBC::Test::RunProcessAndCapture({exe.string()}, dir);
        CHECK(run.exitCode == 0);
        CHECK(QBC::Test::NormalizeLineEndings(run.output) ==
              QBC::Test::NormalizeLineEndings(QBC::Test::ReadAllText(fixtures / "spaced_relational_operators.output")));
    }

    SECTION("AutoLayout=false preserves comparison spelling") {
        const auto result =
            QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", "-y", "-f:AutoLayout=false", source.string(), "-o", formatted.string()}, dir);
        INFO(result.output);
        REQUIRE(result.exitCode == 0);
        const auto text = QBC::Test::NormalizeLineEndings(QBC::Test::ReadAllText(formatted));
        CHECK(text.find("$LET AT_LEAST = 2 >\t= 3") != std::string::npos);
        CHECK(text.find("IF a =< 3") != std::string::npos);
    }
}

TEST_CASE("cli/relational_operator_boundaries", "[cli]") {
    const auto &cfg = QBC::Test::GetConfig();
    const auto dir = MakeCliWorkDir("relational_operator_boundaries");
    const auto source = dir / "invalid_comparison.bas";

    for (const char *op : {"= =", "< <", "> >", "< = >", "<\f=", "<\v=", "<\n=", "< _\n=", "< ' comment\n=", "< : ="}) {
        CAPTURE(op);
        const std::string condition = std::string("1 ") + op + " 1 THEN\n_ECHO \"unexpected\"\n";
        REQUIRE(QBC::Test::WriteAllText(source, "IF " + condition + "END IF\nSYSTEM\n"));
        const auto basic = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", "-k", source.string()}, dir);
        INFO(basic.output);
        CHECK(basic.exitCode != 0);

        REQUIRE(QBC::Test::WriteAllText(source, "$IF " + condition + "$END IF\nSYSTEM\n"));
        const auto preprocessor = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", "-k", source.string()}, dir);
        INFO(preprocessor.output);
        CHECK(preprocessor.exitCode != 0);
    }
}

TEST_CASE("cli/iif_as_any_temporary", "[cli][iif]") {
    const auto &cfg = QBC::Test::GetConfig();
    const auto dir = MakeCliWorkDir("iif_as_any_temporary");
    const auto source = dir / "source.bas";
    const auto cpp = dir / "source.bas.cpp";
    REQUIRE(QBC::Test::WriteAllText(source, "$CONSOLE:ONLY\n"
                                            "DECLARE LIBRARY\n"
                                            "    SUB InspectValue (item AS ANY)\n"
                                            "END DECLARE\n"
                                            "InspectValue _IIF(-1, 1.5#, 2)\n"
                                            "SYSTEM\n"));

    const auto result = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", "-w", "-z", source.string()}, dir);
    INFO(result.output);
    REQUIRE(result.exitCode == 0);
    CHECK(result.output.find("warning: conditional expression passed to BYREF parameter 'item'") != std::string::npos);
    const auto generated = QBC::Test::ReadAllText(cpp);
    CHECK(generated.find("double __qbc_any_tmp_") != std::string::npos);
}

TEST_CASE("cli/multifile_metadata_merge", "[cli]") {
    auto &cfg = QBC::Test::GetConfig();
    std::filesystem::path dir = MakeCliWorkDir("multifile_metadata_merge");
    std::filesystem::path mainBas = dir / "mod_main.bas";
    std::filesystem::path modBas = dir / "mod_info.bas";
    std::filesystem::path exePath = dir / (cfg.isWindows ? "multi_meta.exe" : "multi_meta");

    REQUIRE(QBC::Test::WriteAllText(mainBas, "$CONSOLE:ONLY\n"
                                             "DECLARE SUB HelperSub ()\n"
                                             "HelperSub\n"
                                             "_ECHO \"ok\"\n"
                                             "SYSTEM\n"));
    REQUIRE(QBC::Test::WriteAllText(modBas, "$VERSIONINFO:FileDescription='Merged Mod'\n"
                                            "SUB HelperSub\n"
                                            "END SUB\n"));

    auto res =
        QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", "-f:KeepCpp=true", mainBas.string(), modBas.string(), "-o", exePath.string()}, dir);
    INFO(res.output);
    REQUIRE(res.exitCode == 0);

    std::string generatedMainCpp = QBC::Test::ReadAllText(dir / "mod_main.bas.cpp");
    CHECK(generatedMainCpp.find("QBC_MAIN_INIT(2,") != std::string::npos);
}

TEST_CASE("cli/large_translation_unit", "[.large_program]") {
    const auto &cfg = QBC::Test::GetConfig();
    const auto dir = MakeCliWorkDir("large_translation_unit");
    const auto source = dir / "many_statements.bas";
    const auto exe = dir / (cfg.isWindows ? "many_statements.exe" : "many_statements");
    constexpr int assignmentCount = 190'000;
    constexpr int stressCompileTimeoutSeconds = 300;
    std::string sourceText = "$CONSOLE:ONLY\n";
    for (int assignment = 0; assignment < assignmentCount; ++assignment) {
        sourceText += "x = x + 1\n";
    }
    sourceText += "_ECHO STR$(x)\nSYSTEM\n";
    REQUIRE(QBC::Test::WriteAllText(source, sourceText));

    const auto compile = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", "-x", source.string(), "-o", exe.string()}, dir, {},
                                                         std::max(cfg.defaultTimeoutSeconds, stressCompileTimeoutSeconds));
    INFO(compile.output);
    REQUIRE(compile.exitCode == 0);
    const auto run = QBC::Test::RunProcessAndCapture({exe.string()}, dir, {}, cfg.defaultTimeoutSeconds);
    INFO(run.output);
    CHECK(run.exitCode == 0);
    CHECK(QBC::Test::NormalizeLineEndings(run.output) == " " + std::to_string(assignmentCount));
}

TEST_CASE("cli/common_shared_object_link", "[cli]") {
    auto &cfg = QBC::Test::GetConfig();
    const auto fixtures = cfg.compileTestsDir / "legacy";
    const auto dir = MakeCliWorkDir("common_shared_object_link");
    const auto mainObj = dir / "common_main.o";
    const auto helperObj = dir / "common_helper.o";
    const auto exe = dir / (cfg.isWindows ? "common_linked.exe" : "common_linked");

    auto compileObject = [&](const std::filesystem::path &source, const std::filesystem::path &object) {
        const auto result = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-c", "-q", "-m", source.string(), "-o", object.string()}, dir);
        INFO(result.output);
        REQUIRE(result.exitCode == 0);
    };
    std::string fixture = "common_shared_linked";
    std::string helper = "common_shared_secondary.bm";
    bool useArchive = false;
    SECTION("Existing procedure scope") {}
    SECTION("Positional layout") {
        fixture = "common_positional_linked";
        helper = "common_positional_secondary.bm";
    }
    SECTION("Positional layout in an archive") {
        fixture = "common_positional_linked";
        helper = "common_positional_secondary.bm";
        useArchive = true;
    }

    compileObject(fixtures / (fixture + ".bas"), mainObj);
    compileObject(fixtures / helper, helperObj);

    std::filesystem::path helperInput = helperObj;
    if (useArchive) {
        helperInput = dir / "libcommon.a";
#if defined(__APPLE__)
        const char *archiver = "ar";
#else
        const char *archiver = "llvm-ar";
#endif
        const auto archive = QBC::Test::RunProcessAndCapture({archiver, "rcs", helperInput.string(), helperObj.string()}, dir);
        INFO(archive.output);
        REQUIRE(archive.exitCode == 0);
    }

    const auto link = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", mainObj.string(), helperInput.string(), "-o", exe.string()}, dir);
    INFO(link.output);
    REQUIRE(link.exitCode == 0);

    const auto run = QBC::Test::RunProcessAndCapture({exe.string()}, dir);
    INFO(run.output);
    CHECK(run.exitCode == 0);
    CHECK(QBC::Test::NormalizeLineEndings(run.output) == QBC::Test::NormalizeLineEndings(QBC::Test::ReadAllText(fixtures / (fixture + ".output"))));
}

TEST_CASE("cli/common_layout_mismatch", "[cli]") {
    auto &cfg = QBC::Test::GetConfig();
    const auto dir = MakeCliWorkDir("common_layout_mismatch");
    const auto main = dir / "common_main.bas";
    const auto helper = dir / "common_helper.bm";
    const auto mainObj = dir / "common_main.o";
    const auto helperObj = dir / "common_helper.o";
    const auto exe = dir / (cfg.isWindows ? "common_mismatch.exe" : "common_mismatch");
    REQUIRE(QBC::Test::WriteAllText(main, "$CONSOLE:ONLY\nCOMMON /State/ counter AS LONG\n_ECHO \"UNREACHABLE\"\nSYSTEM\n"));
    REQUIRE(QBC::Test::WriteAllText(helper, "COMMON /state/ amount AS SINGLE\n"));

    auto checkMismatch = [](const auto &result) {
        INFO(result.output);
        CHECK(result.exitCode != 0);
        CHECK(result.output.find("COMMON /STATE/ slot 1") != std::string::npos);
        CHECK(result.output.find("'LONG'") != std::string::npos);
        CHECK(result.output.find("'SINGLE'") != std::string::npos);
        CHECK(result.output.find("common_main.bas:2:") != std::string::npos);
        CHECK(result.output.find("common_helper.bm:1:") != std::string::npos);
        CHECK(result.output.find("UNREACHABLE") == std::string::npos);
    };

    SECTION("Source link") {
        checkMismatch(QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", main.string(), helper.string(), "-o", exe.string()}, dir));
    }
    SECTION("Separate object link") {
        auto compileObject = [&](const std::filesystem::path &source, const std::filesystem::path &object) {
            const auto result = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-c", "-q", "-m", source.string(), "-o", object.string()}, dir);
            INFO(result.output);
            REQUIRE(result.exitCode == 0);
        };
        compileObject(main, mainObj);
        compileObject(helper, helperObj);
        const auto link = QBC::Test::RunProcessAndCapture({cfg.qbcPath.string(), "-q", "-m", mainObj.string(), helperObj.string(), "-o", exe.string()}, dir);
        INFO(link.output);
        REQUIRE(link.exitCode == 0);
        checkMismatch(QBC::Test::RunProcessAndCapture({exe.string()}, dir));
    }
}

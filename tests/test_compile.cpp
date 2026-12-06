#include "catch2/catch_amalgamated.hpp"
#include "test_utils.hpp"

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

namespace QBC::Test {

    static void RunSingleCompileTest(const std::string &category, const std::string &testName, const std::filesystem::path &basPath) {
        auto &cfg = GetConfig();
        std::filesystem::path testDir = basPath.parent_path();

        bool isErrorTest = std::filesystem::exists(testDir / (testName + ".err"));

        std::filesystem::path exePath = cfg.compileResultsDir / (category + "-" + testName + "-output" + (cfg.isWindows ? ".exe" : ""));
        if (std::filesystem::exists(exePath)) {
            std::error_code ec;
            std::filesystem::remove(exePath, ec);
        }

        std::vector<std::string> extraFlags;
        std::filesystem::path flagsFile = testDir / (testName + ".flags");
        if (std::filesystem::exists(flagsFile)) {
            extraFlags = ReadWordsFromFile(flagsFile);
        }

        std::vector<std::string> extraModules;
        std::filesystem::path modulesFile = testDir / (testName + ".modules");
        if (std::filesystem::exists(modulesFile)) {
            extraModules = ReadWordsFromFile(modulesFile);
        }

        bool compileFromBase = std::filesystem::exists(testDir / (testName + ".compile-from-base"));

        std::vector<std::string> compileArgs;
        compileArgs.push_back(cfg.qbcPath.string());
        compileArgs.push_back("-f:OptimizeCppProgram=true");
        compileArgs.push_back("-f:StripDebugSymbols=false");
        compileArgs.push_back("-q");
        compileArgs.push_back("-m");
        compileArgs.push_back("-x");
        compileArgs.push_back("-f:KeepCpp=true");

        if (compileFromBase) {
            compileArgs.push_back(basPath.string());
        } else {
            compileArgs.push_back(basPath.filename().string());
        }

        for (const auto &mod : extraModules) {
            compileArgs.push_back(mod);
        }

        for (const auto &flag : extraFlags) {
            compileArgs.push_back(flag);
        }

        compileArgs.push_back("-o");
        compileArgs.push_back(exePath.string());

        std::filesystem::path workDir = compileFromBase ? cfg.rootDir : testDir;
        ProcessResult compileRes = RunProcessAndCapture(compileArgs, workDir, {}, cfg.defaultTimeoutSeconds);

        WriteAllText(cfg.compileResultsDir / (category + "-" + testName + "-compile_result.txt"), compileRes.output);

        if (!isErrorTest) {
            INFO("Compilation command: " << compileArgs[0] << " ... (" << basPath.filename().string() << ")");
            INFO("Compiler output:\n" << compileRes.output);
            REQUIRE(compileRes.exitCode == 0);
            REQUIRE(std::filesystem::exists(exePath));

            std::filesystem::path outputFile = testDir / (testName + ".output");
            if (!std::filesystem::exists(outputFile)) {
                std::filesystem::path compileOnlyFile = testDir / (testName + ".compile-only");
                INFO("Missing expected output/error file (" << outputFile.filename().string() << " or " << (testName + ".err") << ") and no "
                                                            << compileOnlyFile.filename().string() << " opt-in marker");
                REQUIRE(std::filesystem::exists(compileOnlyFile));
                return;
            }

            std::string expectedOutput = NormalizeLineEndings(ReadAllText(outputFile));

            std::vector<std::string> runArgs;
            if (!cfg.xvfbPrefix.empty()) {
                runArgs.push_back(cfg.xvfbPrefix);
                runArgs.push_back("-a");
            }
            runArgs.push_back(exePath.string());
            runArgs.push_back(cfg.compileResultsDir.string());
            runArgs.push_back(category + "-" + testName);

            std::filesystem::path printOutPath = cfg.compileResultsDir / (category + "-" + testName + "-print.txt");
            {
                std::error_code ec;
                std::filesystem::remove(printOutPath, ec);
            }

            std::vector<std::pair<std::string, std::string>> runEnv = {
                {"QB64PE_LOG_HANDLERS", "file"},
                {"QB64PE_LOG_SCOPES", "qb64,libqb,libqb-image,libqb-audio"},
                {"QB64PE_LOG_FILE_PATH", (cfg.compileResultsDir / (category + "-" + testName + "-log.txt")).string()},
                {"QBX64_PRINT_OUTPUT", printOutPath.string()}};

            ProcessResult runRes = RunProcessAndCapture(runArgs, testDir, runEnv, cfg.defaultTimeoutSeconds);

            std::string actualOutput = NormalizeLineEndings(runRes.output);
            WriteAllText(cfg.compileResultsDir / (category + "-" + testName + "-run-output.txt"), runRes.output);

            INFO("Run output:\n" << runRes.output);
            CHECK(runRes.exitCode == 0);
            CHECK(actualOutput == expectedOutput);
        } else {
            // Expected compilation error test
            INFO("Expected compilation failure, but output was:\n" << compileRes.output);
            CHECK(compileRes.exitCode != 0);
            CHECK(!std::filesystem::exists(exePath));

            std::filesystem::path errFile = testDir / (testName + ".err");
            std::string expectedErr = NormalizeLineEndings(ReadAllText(errFile));
            std::string actualErr = NormalizeLineEndings(compileRes.output);

            CHECK(actualErr == expectedErr);
        }
    }

    class CompileCategoryInvoker final : public Catch::ITestInvoker {
        std::string m_category;
        std::filesystem::path m_categoryPath;

      public:
        CompileCategoryInvoker(std::string cat, std::filesystem::path catPath) : m_category(std::move(cat)), m_categoryPath(std::move(catPath)) {}

        void invoke() const override {
            std::vector<std::filesystem::path> basFiles;
            std::error_code ec;
            for (const auto &entry : std::filesystem::directory_iterator(m_categoryPath, ec)) {
                if (entry.is_regular_file() && entry.path().extension() == ".bas") {
                    basFiles.push_back(entry.path());
                }
            }

            std::sort(basFiles.begin(), basFiles.end());

            for (const auto &basPath : basFiles) {
                std::string testName = basPath.stem().string();
                DYNAMIC_SECTION(testName) {
                    RunSingleCompileTest(m_category, testName, basPath);
                }
            }
        }
    };

    struct AutoRegisterCompileCategories {
        AutoRegisterCompileCategories() {
            InitConfig();
            auto &cfg = GetConfig();

            std::error_code ec;
            if (!std::filesystem::exists(cfg.compileTestsDir, ec))
                return;

            std::vector<std::pair<std::string, std::filesystem::path>> categories;
            for (const auto &entry : std::filesystem::directory_iterator(cfg.compileTestsDir, ec)) {
                if (entry.is_directory()) {
                    bool hasBas = false;
                    for (const auto &sub : std::filesystem::directory_iterator(entry.path(), ec)) {
                        if (sub.is_regular_file() && sub.path().extension() == ".bas") {
                            hasBas = true;
                            break;
                        }
                    }
                    if (hasBas) {
                        categories.emplace_back(entry.path().filename().string(), entry.path());
                    }
                }
            }

            std::sort(categories.begin(), categories.end());

            for (const auto &[catName, catPath] : categories) {
                std::string testCaseName = "compile/" + catName;
                std::string tagStr = "[compile][" + catName + "]";
                Catch::AutoReg(Catch::Detail::make_unique<CompileCategoryInvoker>(catName, catPath), CATCH_INTERNAL_LINEINFO, Catch::StringRef(),
                               Catch::NameAndTags{testCaseName.c_str(), tagStr.c_str()});
            }
        }
    };

    static AutoRegisterCompileCategories s_autoRegisterCompile;

} // namespace QBC::Test

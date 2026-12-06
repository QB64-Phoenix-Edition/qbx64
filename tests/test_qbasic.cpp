#include "catch2/catch_amalgamated.hpp"
#include "test_utils.hpp"

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

namespace QBC::Test {

    static void RunSingleQBasicTest([[maybe_unused]] const std::string &suite, const std::string &testName, const std::filesystem::path &basPath) {
        auto &cfg = GetConfig();

        std::filesystem::path exePath = cfg.qbasicResultsDir / (testName + "-output" + (cfg.isWindows ? ".exe" : ""));
        if (std::filesystem::exists(exePath)) {
            std::error_code ec;
            std::filesystem::remove(exePath, ec);
        }

        std::vector<std::string> compileArgs;
        compileArgs.push_back(cfg.qbcPath.string());
        compileArgs.push_back("-x");
        compileArgs.push_back("-f:KeepCpp=true");
        compileArgs.push_back(basPath.string());
        compileArgs.push_back("-o");
        compileArgs.push_back(exePath.string());

        ProcessResult compileRes = RunProcessAndCapture(compileArgs, basPath.parent_path(), {}, cfg.defaultTimeoutSeconds);

        WriteAllText(cfg.qbasicResultsDir / (testName + "-compile_result.txt"), compileRes.output);

        INFO("Compilation command: " << compileArgs[0] << " ... (" << basPath.filename().string() << ")");
        INFO("Compiler output:\n" << compileRes.output);
        CHECK(compileRes.exitCode == 0);
    }

    class QBasicSuiteInvoker final : public Catch::ITestInvoker {
        std::string m_suite;
        std::filesystem::path m_suitePath;

      public:
        QBasicSuiteInvoker(std::string suite, std::filesystem::path suitePath) : m_suite(std::move(suite)), m_suitePath(std::move(suitePath)) {}

        void invoke() const override {
            std::vector<std::filesystem::path> basFiles;
            std::error_code ec;
            for (const auto &entry : std::filesystem::recursive_directory_iterator(m_suitePath, ec)) {
                if (entry.is_regular_file() && entry.path().extension() == ".bas") {
                    basFiles.push_back(entry.path());
                }
            }

            std::sort(basFiles.begin(), basFiles.end());

            for (const auto &basPath : basFiles) {
                std::string testName = basPath.stem().string();
                DYNAMIC_SECTION(testName) {
                    RunSingleQBasicTest(m_suite, testName, basPath);
                }
            }
        }
    };

    struct AutoRegisterQBasicSuites {
        AutoRegisterQBasicSuites() {
            InitConfig();
            auto &cfg = GetConfig();

            std::error_code ec;
            if (!std::filesystem::exists(cfg.qbasicTestsDir, ec))
                return;

            std::vector<std::pair<std::string, std::filesystem::path>> suites;
            for (const auto &entry : std::filesystem::directory_iterator(cfg.qbasicTestsDir, ec)) {
                if (entry.is_directory()) {
                    suites.emplace_back(entry.path().filename().string(), entry.path());
                }
            }

            std::sort(suites.begin(), suites.end());

            for (const auto &[suiteName, suitePath] : suites) {
                std::string testCaseName = "qbasic/" + suiteName;
                const bool runByDefault = (suiteName == "encoded" || suiteName == "open_gl");
                std::string tagStr = (runByDefault ? std::string("[qbasic][") : std::string("[.qbasic][qbasic][")) + suiteName + "]";
                Catch::AutoReg(Catch::Detail::make_unique<QBasicSuiteInvoker>(suiteName, suitePath), CATCH_INTERNAL_LINEINFO, Catch::StringRef(),
                               Catch::NameAndTags{testCaseName.c_str(), tagStr.c_str()});
            }
        }
    };

    static AutoRegisterQBasicSuites s_autoRegisterQBasic;

} // namespace QBC::Test

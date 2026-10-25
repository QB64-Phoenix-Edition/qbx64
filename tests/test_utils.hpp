#pragma once

#include <chrono>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace QBC::Test {

    struct ProcessResult {
        int exitCode = -1;
        std::string output;
        bool timedOut = false;
    };

    struct TestConfig {
        std::filesystem::path qbcPath;
        std::filesystem::path rootDir;
        std::filesystem::path compileTestsDir;
        std::filesystem::path qbasicTestsDir;
        std::filesystem::path resultsDir;
        std::filesystem::path compileResultsDir;
        std::filesystem::path qbasicResultsDir;
        int defaultTimeoutSeconds = 30;
        bool isLinux = false;
        bool isWindows = false;
        bool isMacOS = false;
        std::string xvfbPrefix;
    };

    TestConfig &GetConfig();

    void InitConfig(const std::filesystem::path &customQbcPath = "");

    std::string NormalizeLineEndings(std::string_view text);

    std::vector<std::string> ReadWordsFromFile(const std::filesystem::path &path);

    std::string ReadAllText(const std::filesystem::path &path);

    bool WriteAllText(const std::filesystem::path &path, std::string_view text);

    ProcessResult RunProcessAndCapture(const std::vector<std::string> &args, const std::filesystem::path &workingDir = "",
                                       const std::vector<std::pair<std::string, std::string>> &env = {}, int timeoutSeconds = 30);

} // namespace QBC::Test

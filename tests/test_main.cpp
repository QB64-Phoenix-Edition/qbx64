#include "catch2/catch_amalgamated.hpp"
#include "test_utils.hpp"

#include <iostream>
#include <string>

int main(int argc, char *argv[]) {
    Catch::Session session;

    std::string customQbc;
    int customTimeout = 0;

    auto cli = session.cli()
        | Catch::Clara::Opt(customQbc, "path")
            ["--compiler"]["--qbc"]
            ("Path to qbc compiler binary")
        | Catch::Clara::Opt(customTimeout, "seconds")
            ["--timeout"]
            ("Per-test execution timeout in seconds (default: 30)");

    session.cli(cli);

    int returnCode = session.applyCommandLine(argc, argv);
    if (returnCode != 0) {
        return returnCode;
    }

    QBC::Test::InitConfig(customQbc);
    if (customTimeout > 0) {
        QBC::Test::GetConfig().defaultTimeoutSeconds = customTimeout;
    }

    return session.run();
}

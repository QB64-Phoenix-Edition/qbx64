/**
 * environ_statement.cc - QB_Environ statement
 */

#include "libqb.h"

#ifdef _WIN32
#include <stdlib.h>
#else
#include <cstdlib>
#endif

/* QB_Environ - Set environment variable */
void QB_Environ(const std::string &env_string) {
    // Parse the environment string
    // Format: "VAR=value" or "VAR value"
    size_t equal_pos = env_string.find('=');
    size_t space_pos = env_string.find(' ');
    
    size_t split_pos;
    if (equal_pos != std::string::npos && (space_pos == std::string::npos || equal_pos < space_pos)) {
        split_pos = equal_pos;
    } else if (space_pos != std::string::npos) {
        split_pos = space_pos;
    } else {
        // No separator, treat as variable name with empty value
        split_pos = env_string.length();
    }
    
    std::string var_name = env_string.substr(0, split_pos);
    std::string var_value;
    
    if (split_pos < env_string.length()) {
        var_value = env_string.substr(split_pos + 1);
    }
    
    // Set the environment variable
    if (var_value.empty() || var_value == ";") {
        // Remove the variable
#ifdef _WIN32
        _putenv_s(var_name.c_str(), "");
#else
        unsetenv(var_name.c_str());
#endif
    } else {
        // Set the variable
#ifdef _WIN32
        _putenv_s(var_name.c_str(), var_value.c_str());
#else
        setenv(var_name.c_str(), var_value.c_str(), 1);
#endif
    }
}

/**
 * hash_variable_name.cc - Simple hash function for variable names (djb2 algorithm)
 */

#include "libqb.h"

#define VARIABLE_HASH_TABLE_SIZE 256

/* Simple hash function for variable names (djb2 algorithm) */
unsigned int hash_variable_name(const std::string &name) {
    unsigned long hash = 5381;
    for (char c : name) {
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    }
    return hash % VARIABLE_HASH_TABLE_SIZE;
}

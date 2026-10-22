#include "libqb.h"
#include <vector>

// GOSUB stack for storing return addresses as numeric IDs
static std::vector<int> gosub_stack;

void QB_GosubPush(int return_id) {
    gosub_stack.push_back(return_id);
}

int QB_GosubPop() {
    if (gosub_stack.empty()) {
        return -1;
    }
    int return_id = gosub_stack.back();
    gosub_stack.pop_back();
    return return_id;
}

int QB_GosubDepth() {
    return static_cast<int>(gosub_stack.size());
}

void QB_GosubClear() {
    gosub_stack.clear();
}

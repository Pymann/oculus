#include <mutex>

namespace {
int calls = 0;
std::mutex guard;
const int limits[3] = {1, 2, 3};
int defaults = 7;
}

int count_call() {
    std::lock_guard<std::mutex> hold(guard);
    calls += 1;
    return calls;
}

int limit_at(int idx) {
    return limits[idx] + defaults;
}

namespace {
int scratch[4];
}

int fill_scratch() {
    int sum = 0;
    for (int idx = 0; idx < 4; idx++) {
        scratch[idx] = idx;
        sum += scratch[idx];
    }
    return sum;
}

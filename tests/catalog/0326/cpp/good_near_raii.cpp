#include <mutex>

static std::mutex guard_mutex;
static int shared_total = 0;

void raii_add(int input)
{
    std::lock_guard<std::mutex> lock(guard_mutex);   // never read, but its destructor unlocks
    shared_total += input;
}

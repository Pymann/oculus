#include <mutex>

static std::mutex table_mutex;
static int table_size = 0;

int raii_grow()
{
    std::lock_guard<std::mutex> lock(table_mutex);   // not a trivial type
    table_size += 1;
    return table_size;
}

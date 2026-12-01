#include <threads.h>

int is_main(thrd_t main_thread)
{
    return thrd_equal(thrd_current(), main_thread) != 0;
}

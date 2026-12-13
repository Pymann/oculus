#include <threads.h>

mtx_t xfile_lock;

int xfile_valid(int value)
{
    return value >= 0 && value < 100;
}

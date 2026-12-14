#define _POSIX_C_SOURCE 200809L
#include <unistd.h>

void elem_redirect(int target)
{
    int saved[2];
    saved[0] = dup(1);
    saved[1] = dup(2);
    (void)dup2(target, 1);
    (void)dup2(target, 2);
    (void)write(1, "x\n", 2U);
    (void)dup2(saved[0], 1);
    (void)dup2(saved[1], 2);
    (void)close(saved[0]);
    (void)close(saved[1]);
}

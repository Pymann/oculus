#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>

static char global_exe[256];

FILE *global_open_self(void)
{
    if (readlink("/proc/self/exe", global_exe, sizeof global_exe - 1U) == -1) {
        return NULL;
    }
    return fopen(global_exe, "rb");
}

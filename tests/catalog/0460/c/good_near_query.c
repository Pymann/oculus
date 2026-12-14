#define _GNU_SOURCE
#include <stdio.h>
#include <unistd.h>

static void query_print(void)
{
    (void)getuid();
    (void)printf("%d\n", (int)geteuid());
}

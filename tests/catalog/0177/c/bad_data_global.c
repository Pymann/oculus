#include <stdio.h>

FILE *global_trace;

void global_trace_end(void)
{
    (void)fclose(global_trace);
    (void)fputs("trace closed\n", global_trace);
}

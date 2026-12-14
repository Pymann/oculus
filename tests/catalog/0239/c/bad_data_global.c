#include <stdio.h>

static FILE *trace_file;

void global_trace_start(const char *name)
{
    trace_file = fopen(name, "w");
    (void)fputs("trace started\n", trace_file);
}

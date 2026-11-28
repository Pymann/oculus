#include <stdlib.h>

void flush_logs(void);

static void on_exit_handler(void)
{
    flush_logs();
}

int main(void)
{
    (void)atexit(&on_exit_handler);
    return 0;
}

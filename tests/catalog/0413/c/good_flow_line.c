#include <threads.h>

static int line_limit;

static int line_work(void *argument)
{
    (void)argument;
    return line_limit * 2;   /* only read while threads run */
}

int line_run(int limit)
{
    thrd_t first;
    thrd_t second;
    int result;
    line_limit = limit;   /* before the threads exist */
    (void)thrd_create(&first, line_work, NULL);
    (void)thrd_create(&second, line_work, NULL);
    (void)thrd_join(first, &result);
    (void)thrd_join(second, NULL);
    line_limit = 0;       /* after both are joined */
    return result;
}

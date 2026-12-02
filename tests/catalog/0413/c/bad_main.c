#include <stdio.h>
#include <threads.h>

extern int total;
int work(void *argument);

int main(void)
{
    thrd_t worker;
    total = 0;                       /* before the thread exists */
    (void)thrd_create(&worker, work, NULL);
    total = 5;                     /* while it runs */
    (void)thrd_join(worker, NULL);
    printf("%d\n", total);           /* after the join */
    return 0;
}

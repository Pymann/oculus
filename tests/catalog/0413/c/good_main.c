#include <stdio.h>
#include <threads.h>

extern int total;
extern mtx_t lock;
void run_workers(void);

int main(void)
{
    (void)mtx_init(&lock, mtx_plain);
    total = 0;               /* before any thread */
    run_workers();           /* starts and joins them */
    printf("%d\n", total);   /* after both are joined */
    mtx_destroy(&lock);
    return 0;
}

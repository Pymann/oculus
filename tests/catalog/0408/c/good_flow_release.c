#include <threads.h>

static mtx_t release_queue;
static mtx_t release_stats;
static int release_length;

void release_count(void)
{
    (void)mtx_lock(&release_queue);
    (void)mtx_lock(&release_stats);
    (void)mtx_unlock(&release_stats);
    (void)mtx_unlock(&release_queue);
}

int release_report(void)
{
    int length;
    (void)mtx_lock(&release_stats);
    (void)mtx_unlock(&release_stats);   /* released before the queue lock */
    (void)mtx_lock(&release_queue);
    length = release_length;
    (void)mtx_unlock(&release_queue);
    return length;
}

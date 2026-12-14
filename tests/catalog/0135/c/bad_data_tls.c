static _Thread_local int tls_counter;
static int *tls_shared_counter;

void tls_publish(void)
{
    tls_counter = 1;
    tls_shared_counter = &tls_counter;
}

static int global_first;
static int global_second;

int global_order(void)
{
    const int *a = &global_first;
    const int *b = &global_second;
    return a >= b;
}

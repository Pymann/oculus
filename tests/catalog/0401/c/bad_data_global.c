static int global_counter;

void global_reset(void)
{
    int *slot = &global_counter;
    slot[1] = 0;
}
